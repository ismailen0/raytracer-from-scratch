# Raytracer from Scratch

A **real-time** interactive CPU raytracer written from scratch in C++.

It starts from the raytracer in *Ray Tracing in One Weekend* and adds a live SDL3 window, a free-flying camera, progressive accumulation and a Dear ImGui debug panel. You can click on objects in the scene to select them and edit their properties live.

![Demo scene](images/demo-scene.png)

<sub>Demo scene: 1280×720, 256 samples per pixel. Matte, hollow glass, mirror-like gold and a glossy metal floor.</sub>

---

## Features

- **Path tracing:** a ray is shot through every pixel and bounces off objects, picking up color along the way
- **3 materials:** matte (lambertian), metal (adjustable roughness) and glass (refraction + reflection)
- **Live window:** pixels are written straight into an SDL3 texture
- **Progressive accumulation:** the image gets cleaner every frame
- **Free camera:** walk with WASD, look around with the arrow keys (yaw / pitch)
- **Mouse picking:** a ray is cast from the clicked pixel and the object it hits gets selected
- **Debug panel (Dear ImGui):**
  - render settings: max ray bounces, resolution, field of view
  - selected object: position, radius, color, metal roughness, glass refraction index
  - add a sphere to the scene, delete the selected object

---

## Progressive Accumulation

To stay interactive, only **one ray per pixel** is traced each frame. A single ray is noisy, so every frame's result is added to a running sum and the **average** is shown. As long as the camera stays still, the image cleans up in front of your eyes:

| 1 frame | 16 frames | 256 frames |
|:---:|:---:|:---:|
| ![1 sample](images/accum-1.png) | ![16 samples](images/accum-16.png) | ![256 samples](images/accum-256.png) |

When the camera moves or a setting changes, the sum is reset. Otherwise the old image would blend with the new one and leave ghost trails.

---

## Controls

| Key | Action |
|---|---|
| `W` `A` `S` `D` | move forward / left / back / right |
| `←` `→` | look left / right (yaw) |
| `↑` `↓` | look up / down (pitch) |
| Left click | select object (clicking the sky clears the selection) |
| `ESC` | quit |

---

## How It Works

The whole project boils down to 5 ideas:

1. **Shoot a ray through every pixel.** Whatever it hits, it bounces according to the material. When it finally reaches the sky, the color it gathered becomes the pixel's color.
2. **Write the colors into a list, copy the list to the screen.** The screen is a flat `uint32_t` list of size `width × height`. Pixel `(i, j)` lives at index `j * width + i`. Each color is packed into a single `0xAARRGGBB` number, and the list is copied into an SDL texture every frame.
3. **Sum, then average.** Each frame's result is summed as a `color`. The average is taken right before display, and only then packed into a number.
4. **Reset on change.** If the camera or the scene changes, the accumulated values are no longer valid and get cleared.
5. **Clicking also shoots a ray.** A single ray is cast from the pixel under the mouse. Since `hit_record` stores which object the ray hit, the selected object is found directly.

### Files

| File | Contents |
|---|---|
| `main.cpp` | scene, SDL window, main loop, camera controls, ImGui panel |
| `camera.h` | viewport setup, ray generation, `ray_color` (the bounce loop) |
| `material.h` | `lambertian`, `metal`, `dielectric` |
| `sphere.h` | ray–sphere intersection |
| `hittable.h` / `hittable_list.h` | hittable interface and object list |
| `vec3.h` / `ray.h` / `color.h` | vector math, ray, color conversion (gamma + packing) |
| `interval.h` / `common.h` | utilities |

---

## Build & Run

Tested on macOS with Homebrew.

1. Install SDL3:
   ```bash
   brew install sdl3
   ```
2. Clone Dear ImGui into the project folder (not included in the repo):
   ```bash
   git clone https://github.com/ocornut/imgui.git
   ```
3. Build and run:
   ```bash
   ./run.sh
   ```

The first build can take 20–30 seconds because of ImGui.

---

## Acknowledgements

- [Ray Tracing in One Weekend](https://raytracing.github.io/books/RayTracingInOneWeekend.html) by Peter Shirley, Trevor David Black, Steve Hollasch
- [SDL3](https://github.com/libsdl-org/SDL): windowing and rendering
- [Dear ImGui](https://github.com/ocornut/imgui): debug panel

## License

[GPL-3.0](LICENSE)
