#include "hittable.h"
#include "hittable_list.h"
#include "sphere.h"
#include "common.h"
#include "camera.h"
#include "material.h"
#include <string>
#include <SDL3/SDL.h>
#include <vector>

#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"

int main(){

    hittable_list world;

    auto mat_ground = make_shared<metal>(color(0.45, 0.45, 0.48), 0.2);
    world.add(make_shared<sphere>(point3(0, -1000, 0), 1000, mat_ground));

    auto mat_clay  = make_shared<lambertian>(color(0.80, 0.30, 0.20));
    auto mat_glass = make_shared<dielectric>(1.50);
    auto mat_air   = make_shared<dielectric>(1.00 / 1.50);
    auto mat_gold  = make_shared<metal>(color(0.90, 0.70, 0.35), 0.02);
    world.add(make_shared<sphere>(point3(-2.2, 1.0, 0.0), 1.0, mat_clay));
    world.add(make_shared<sphere>(point3( 0.0, 1.0, 0.0), 1.0, mat_glass));
    world.add(make_shared<sphere>(point3( 0.0, 1.0, 0.0), 0.92, mat_air));   
    world.add(make_shared<sphere>(point3( 2.2, 1.0, 0.0), 1.0, mat_gold));

    world.add(make_shared<sphere>(point3(-2.6, 0.30, 2.0), 0.30, make_shared<lambertian>(color(0.15, 0.45, 0.85))));
    world.add(make_shared<sphere>(point3(-1.6, 0.25, 2.5), 0.25, make_shared<metal>(color(0.85, 0.85, 0.90), 0.0)));
    world.add(make_shared<sphere>(point3(-0.6, 0.30, 2.8), 0.30, make_shared<lambertian>(color(0.95, 0.75, 0.15))));
    world.add(make_shared<sphere>(point3( 0.6, 0.30, 2.8), 0.30, make_shared<dielectric>(1.50)));
    world.add(make_shared<sphere>(point3( 1.6, 0.25, 2.5), 0.25, make_shared<lambertian>(color(0.20, 0.70, 0.35))));
    world.add(make_shared<sphere>(point3( 2.6, 0.30, 2.0), 0.30, make_shared<metal>(color(0.80, 0.35, 0.60), 0.15)));

    world.add(make_shared<sphere>(point3(-1.15, 0.6, -2.0), 0.6, make_shared<metal>(color(0.30, 0.75, 0.75), 0.25)));
    world.add(make_shared<sphere>(point3( 1.15, 0.6, -2.0), 0.6, make_shared<lambertian>(color(0.90, 0.90, 0.90))));

    camera cam;
    cam.aspect_ratio = 16.0/9.0;
    cam.i_width = 400;
    cam.samples_per_pixel = 2;
    cam.max_depth = 50;

    cam.vfov     = 35;
    cam.lookfrom = point3(0, 1.8, 7.5);
    cam.lookat   = point3(0, 0.8, 0);
    cam.vup      = vec3(0,1,0);

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << SDL_GetError() << "\n";
        return 1;
    }

    cam.initialize();

    auto bufferSize = cam.i_width * cam.i_height;
    std::vector<uint32_t> buffer(bufferSize);

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer("RAY DEMO", 1280, 720, 0, &window, &renderer)) {
        std::cerr << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }

    ImGui::CreateContext();
    ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer3_Init(renderer);

    SDL_Texture* tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                                     SDL_TEXTUREACCESS_STREAMING,
                                     cam.i_width, cam.i_height);
    std::vector<color> accum(bufferSize, color(0,0,0));  
    int frame = 0;                                       
    bool isRunning = true;

    vec3 dir0 = unit_vector(cam.lookat - cam.lookfrom);
    double pitch = std::asin(dir0.y());
    double yaw   = std::atan2(dir0.x(), -dir0.z());
    
    const hittable* selected = nullptr;
    while(isRunning) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT) isRunning = false;
            if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE) isRunning = false;

            if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                event.button.button == SDL_BUTTON_LEFT &&
                !ImGui::GetIO().WantCaptureMouse) {         

                int win_w, win_h;
                SDL_GetWindowSize(window, &win_w, &win_h);

                int i = static_cast<int>(event.button.x * cam.i_width  / win_w);
                int j = static_cast<int>(event.button.y * cam.i_height / win_h);
                i = std::clamp(i, 0, cam.i_width  - 1);
                j = std::clamp(j, 0, cam.i_height - 1);

                auto rec = world.hit(cam.pick_ray(i, j), interval(0.001, infinity));
                selected = rec ? rec->object : nullptr;      
            }
        }
        const bool* keys = SDL_GetKeyboardState(nullptr);
        bool changed = false;

        double turn = 0.03;
        if (keys[SDL_SCANCODE_LEFT])  { yaw -= turn;   changed = true; }
        if (keys[SDL_SCANCODE_RIGHT]) { yaw += turn;   changed = true; }
        if (keys[SDL_SCANCODE_UP])    { pitch += turn; changed = true; }
        if (keys[SDL_SCANCODE_DOWN])  { pitch -= turn; changed = true; }
        pitch = std::clamp(pitch, -1.5, 1.5);

        vec3 forward(std::cos(pitch) * std::sin(yaw),
                    std::sin(pitch),
                    -std::cos(pitch) * std::cos(yaw));
        vec3 right = unit_vector(cross(forward, cam.vup));

        vec3 move(0, 0, 0);
        double speed = 0.05;
        if (keys[SDL_SCANCODE_W]) move += forward;
        if (keys[SDL_SCANCODE_S]) move = move -forward;
        if (keys[SDL_SCANCODE_A]) move = move - right;
        if (keys[SDL_SCANCODE_D]) move += right;
        if (move.length() > 0) { cam.lookfrom += speed * move; changed = true; }


        frame++;
        for (int j = 0; j < cam.i_height; j++) {
            for (int i = 0; i < cam.i_width; i++) {
                int idx = j * cam.i_width + i;
                accum[idx] += cam.get_pixel(i, j, world);    
                buffer[idx] = to_pixel(accum[idx] / frame);     
            }
        }

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowPos(ImVec2(960, 0));
        ImGui::SetNextWindowSize(ImVec2(320, 720));
        ImGui::Begin("Debug");
        ImGui::Text("ac. frame: %d", frame);
        if (ImGui::SliderInt("max depth(ray bounce)", &cam.max_depth, 1, 50)) changed = true;
        if (ImGui::SliderInt("width", &cam.i_width, 128, 1080)) {
            cam.initialize();                                 
            bufferSize = cam.i_width * cam.i_height;
            buffer.assign(bufferSize, 0);                     
            accum.assign(bufferSize, color(0,0,0));
            SDL_DestroyTexture(tex);                           
            tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                                    SDL_TEXTUREACCESS_STREAMING,
                                    cam.i_width, cam.i_height);
            changed = true;
        }

        double fov_min = 20.0, fov_max = 120.0;
        if (ImGui::SliderScalar("fov", ImGuiDataType_Double, &cam.vfov, &fov_min, &fov_max)) changed = true;
        ImGui::Separator();
        int selected_index = -1;
        for (int k = 0; k < (int)world.objects.size(); k++)
            if (world.objects[k].get() == selected) selected_index = k;

        if (selected_index >= 0){

            
            std::string label = "object " + std::to_string(selected_index);
            if(auto selected_sphere = std::dynamic_pointer_cast<sphere>(world.objects[selected_index])) {
                if (auto lambertian_material = std::dynamic_pointer_cast<lambertian>(selected_sphere->mat_ptr)) {
                    label += " (lambertian)";
                } else if (auto metal_material = std::dynamic_pointer_cast<metal>(selected_sphere->mat_ptr)) {
                    label += " (metal)";
                } else if (auto dielectric_material = std::dynamic_pointer_cast<dielectric>(selected_sphere->mat_ptr)) {
                    label += " (dielectric)";
                }else {
                    label += " (unknown material)";
                }
            }
            ImGui::Text("%s", label.c_str());
            ImGui::Text("selected: object %d", selected_index);
            auto selected_sphere = std::dynamic_pointer_cast<sphere>(world.objects[selected_index]);
            if (selected_sphere) {
                double radius = selected_sphere->radius;
                double rmin = 0.0, rmax = 5.0;
                if (ImGui::SliderScalar("radius", ImGuiDataType_Double, &radius, &rmin, &rmax)) {
                    selected_sphere->radius = std::fmax(0, radius);
                    changed = true;
                }
              
                double pos[3] = { selected_sphere->center.x(), selected_sphere->center.y(), selected_sphere->center.z() };
                if (ImGui::DragScalarN("position", ImGuiDataType_Double, pos, 3, 0.1f)) {
                    selected_sphere->center = point3(pos[0], pos[1], pos[2]);
                    changed = true;
                }

                // color prop
                auto selected_material = selected_sphere->mat_ptr;
                if (auto lambertian_material = std::dynamic_pointer_cast<lambertian>(selected_material)) {
                    float col[3] = { static_cast<float>(lambertian_material->albedo.x()),
                                     static_cast<float>(lambertian_material->albedo.y()),
                                     static_cast<float>(lambertian_material->albedo.z()) };
                    if (ImGui::ColorEdit3("albedo", col)) {
                        color new_color(col[0], col[1], col[2]);
                        lambertian_material->albedo = new_color;
                        changed = true;
                    }
                }
                if (auto metal_material = std::dynamic_pointer_cast<metal>(selected_material)) {
                    float col[3] = { static_cast<float>(metal_material->albedo.x()),
                                     static_cast<float>(metal_material->albedo.y()),
                                     static_cast<float>(metal_material->albedo.z()) };
                    if (ImGui::ColorEdit3("albedo", col)) {
                        color new_color(col[0], col[1], col[2]);
                        metal_material->albedo = new_color;
                        changed = true;
                    }
                    double fuzz = metal_material->fuzz;
                    double fmin = 0.0, fmax = 1.0;
                    if (ImGui::SliderScalar("fuzz", ImGuiDataType_Double, &fuzz, &fmin, &fmax)) {
                        metal_material->fuzz = std::clamp(fuzz, 0.0, 1.0);
                        changed = true;
                    }
                }
                if (auto dielectric_material = std::dynamic_pointer_cast<dielectric>(selected_material)) {
                    double ri = dielectric_material->refraction_index;
                    double rmin = 1.0, rmax = 2.5;
                    if (ImGui::SliderScalar("refraction index", ImGuiDataType_Double, &ri, &rmin, &rmax)) {
                        dielectric_material->refraction_index = std::clamp(ri, 1.0, 2.5);
                        changed = true;
                    }
                }
                
                if (ImGui::Button("Delete Object")) {
                    // ground cannot be deleted
                    if(selected_index!=0){
                        world.objects.erase(world.objects.begin() + selected_index);
                        selected = nullptr;
                        changed = true;
                    } 

                }

              
            }

        } 
        else                     ImGui::Text("selected: sky");

        
        if (ImGui::Button("Add Sphere")) {
                    auto new_material = make_shared<lambertian>(color(0.5, 0.5, 0.5));
                    auto new_sphere = make_shared<sphere>(point3(0.0, 0.0, -1.0), 0.5, new_material);
                    world.add(new_sphere);
                    selected = new_sphere.get();
                    changed = true;
        }


        ImGui::End();
        ImGui::Render();

        if (changed) {
            cam.lookat = cam.lookfrom + forward;
            cam.initialize();
            std::fill(accum.begin(), accum.end(), color(0,0,0));
            frame = 0;
        }
        SDL_RenderClear(renderer);
        SDL_UpdateTexture(tex, nullptr, buffer.data(), cam.i_width * 4); 
        SDL_RenderTexture(renderer, tex, nullptr, nullptr);  
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
        SDL_RenderPresent(renderer);

    }
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    ImGui_ImplSDLRenderer3_Shutdown(); 
    ImGui_ImplSDL3_Shutdown(); 
    ImGui::DestroyContext();

   // cam.render(world);





}
