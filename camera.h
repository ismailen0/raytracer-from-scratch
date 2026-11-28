#ifndef CAMERA_H
#define CAMERA_H

#include "hittable.h"
#include "material.h"
class camera {
  public:
    double vfov = 90;
    int    i_height;  
    int max_depth = 10;
    double aspect_ratio = 1.0; 
    int    i_width  = 100;
    int    samples_per_pixel = 10;  // antialiasing samples per pixel
    point3 lookfrom = point3(0,0,0);   
    point3 lookat   = point3(0,0,-1);  
    vec3   vup      = vec3(0,1,0);    

    ray pick_ray(int i, int j) const { return get_ray(i, j); }

    color get_pixel(int i, int j, const hittable& world) {
            color pixel_color(0,0,0);
            for (int sample = 0; sample < samples_per_pixel; sample++) {
                    ray r = get_ray(i, j);
                    pixel_color += ray_color(r, world, max_depth);
            }
            return pixel_samples_scale * pixel_color;
    }

    void render(const hittable& world) {
        initialize();

        std::cout << "P3" << std::endl << i_width << " " << i_height << std::endl << 255 << std::endl;
        for(int j = 0; j < i_height; j++){
            for(int i = 0; i < i_width; i++){
                color pixel_color(0,0,0);
                for (int sample = 0; sample < samples_per_pixel; sample++) {
                    ray r = get_ray(i, j);
                    pixel_color += ray_color(r, world, max_depth);
                }
                write_color(std::cout, pixel_samples_scale * pixel_color);
            }
        } 
    }

        void initialize() {
    pixel_samples_scale = 1.0 / samples_per_pixel;
    // Since width and height should be integer we cannot get the real exact value of aspect ratiot
    // this is too imporant while we are dealing with viewport we'll use width/height
    i_height = static_cast<int>(i_width / aspect_ratio);
    i_height = (i_height < 1) ? 1 : i_height;

    auto focal_lenght = (lookfrom - lookat).length();
    auto theta = degrees_to_radians(vfov);
    auto h = std::tan(theta/2);
    auto viewport_height = 2 * h * focal_lenght;
    auto viewport_width = viewport_height * (static_cast<double>(i_width)/i_height);
    camera_center = this->lookfrom;

    w = unit_vector(lookfrom - lookat);
    u = unit_vector(cross(vup, w));
    v = cross(w, u);

    vec3 viewport_u = viewport_width * u;    
    vec3 viewport_v = viewport_height * -v;

    // delta_u and delta_v is an step that we need to go in loop
    pixel_delta_u = viewport_u / i_width;
    pixel_delta_v = viewport_v / i_height;

    auto viewport_upper_left = camera_center - (focal_lenght * w) - viewport_u/2 - viewport_v/2;

    // now our starting point will be center of first square
    pixel00_loc = viewport_upper_left + 0.5*(pixel_delta_u + pixel_delta_v);

    }

  private:
    vec3   u, v, w;             
    point3 camera_center;        
    point3 pixel00_loc;   
    vec3   pixel_delta_u; 
    vec3   pixel_delta_v;
    double pixel_samples_scale; 

    ray get_ray(int i, int j) const {
        auto offset = sample_square();
        auto pixel_sample = pixel00_loc
                          + ((i + offset.x()) * pixel_delta_u)
                          + ((j + offset.y()) * pixel_delta_v);

        auto ray_origin = camera_center;
        auto ray_direction = pixel_sample - ray_origin;

        return ray(ray_origin, ray_direction);
    }
    vec3 sample_square() const {
        return vec3(random_double() - 0.5, random_double() - 0.5, 0);
    }
    color ray_color(const ray& r, const hittable& world, int depth) {
        if (depth <= 0) {
            return color(0,0,0);
        }
        if (auto rec = world.hit(r, interval(0.001, infinity))) {
            ray scattered;
            color attenuation;
            if(rec->mat_ptr->scatter(r, *rec, attenuation, scattered)) {
                return attenuation * ray_color(scattered, world, depth-1);
            }
            return color(0,0,0);
        }

        vec3 unit_direction = unit_vector(r.direction());
        auto a = 0.5*(unit_direction.y() + 1.0);
        return (1.0-a)*color(1.0, 1.0, 1.0) + a*color(0.5, 0.7, 1.0);
    }

};

#endif