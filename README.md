# C++ Monte Carlo Path Tracer & Interactive Viewer

A physically based Monte Carlo path tracer written from scratch in modern C++17, inspired by the *Ray Tracing in One Weekend* book series by Peter Shirley, Trevor David Black, and Steve Hollasch (<https://raytracing.github.io/>).

Beyond the book series' standard offline command-line rendering, this implementation outputs PNG images directly via `stb_image_write.h` and features a real-time interactive Windows (Win32) viewport that lets you fly through 3D scenes using keyboard controls before committing to high-resolution renders.

---

## Interactive Camera Controls (What Sets This Apart)

Traditional CPU path tracers operate purely offline—you hardcode camera coordinates, run the executable, wait for a file to write to disk, and repeat if the framing is slightly off.

This project bridges offline path tracing with real-time navigation by embedding a lightweight **Win32 GDI framebuffer window** directly into the renderer:

* **Instant Interactive Preview:** Pressing movement or look keys triggers a fast, low-sample preview pass (`320x180`, 4 samples per pixel) backed by a Bounding Volume Hierarchy (BVH), updating the window in real time.
* **One-Key Production Export:** Once you find the exact composition you want, pressing `Enter` seamlessly switches the camera to high-resolution mode (`800x450`, 100 samples per pixel, 30 ray bounces) and exports the final render to `image.png`.

### Keybindings

| Key | Action |
| :--- | :--- |
| **`W` / `S`** | Move forward / backward along the view direction |
| **`A` / `D`** | Strafe left / right perpendicular to the view direction |
| **`E` / `Space`** | Move vertically up |
| **`Q` / `Shift`** | Move vertically down |
| **`Up` / `Down` Arrows** | Pitch camera view up / down |
| **`Left` / `Right` Arrows** | Yaw camera view left / right |
| **`Enter`** | Render high-resolution frame and save to `image.png` |
| **`Esc`** | Close the viewer and exit |

---

## Project Architecture & File Guide

Every component in the renderer is organized into modular C++17 headers:

### Core Math & Ray Infrastructure

* **`CMakeLists.txt`**: CMake build configuration targeting C++17 (`inOneWeekend` executable).
* **`rtweekend.h`**: Central utility header providing mathematical constants ($\pi$, $\infty$), degree-to-radian conversions, and Mersenne Twister (`std::mt19937`) random number generators.
* **`vec3.h`**: 3D vector and point math (`point3`, `color`), dot/cross products, unit vector normalization, unit-sphere/unit-disk sampling, and specular reflection/refraction formulas.
* **`ray.h`**: Represents a 3D ray $\mathbf{P}(t) = \mathbf{A} + t\mathbf{b}$ with a shutter timestamp `tm` for motion blur.
* **`interval.h`**: Manages closed/open numerical intervals $[min, max]$ for ray intersection bounds, clamping, and bounding box padding.
* **`color.h`**: Accumulates multi-sample RGB light values, filters out `NaN` samples, applies linear-to-gamma ($\gamma = 2.0$) correction, and writes 8-bit RGB bytes to the framebuffer.

### Geometry, Acceleration & Transforms

* **`aabb.h`**: Axis-Aligned Bounding Boxes (AABB) with slab-based ray intersection tests and automatic minimum thickness padding for flat geometry.
* **`bvh.h`**: Bounding Volume Hierarchy (`bvh_node`) that recursively partitions scene primitives along their longest axis into a binary tree, reducing ray-scene intersection from $O(N)$ to $O(\log N)$.
* **`hittable.h`**: Defines `hit_record` (hit point, surface normal, material pointer, UV coordinates, front/back face orientation), the abstract `hittable` interface, and coordinate-space decorators (`translate` and `rotate_y`).
* **`hittable_list.h`**: Container storing a collection of `hittable` objects and maintaining their combined bounding box.
* **`sphere.h`**: Analytic ray-sphere intersection supporting both stationary spheres and linearly moving spheres, plus spherical $(u, v)$ texture mapping.
* **`quad.h`**: Planar parallelogram primitive (`quad`) using $(\alpha, \beta)$ barycentric interior checks, alongside a `box()` helper that constructs 6-sided 3D boxes.
* **`constant_medium.h`**: Participating media wrapper simulating volumetric fog, smoke, and subsurface scattering via probabilistic free-path sampling.

### Materials & Procedural Textures

* **`material.h`**: Abstract `material` interface and physically based surface shaders:
  * `lambertian`: Matte diffuse scattering driven by textures or solid colors.
  * `metal`: Specular reflection with configurable surface roughness (`fuzz`).
  * `dielectric`: Transparent glass/water refraction using Snell's Law, total internal reflection, and Schlick's Fresnel approximation.
  * `diffuse_light`: Emissive area lights that illuminate surrounding geometry.
  * `isotropic`: Uniform volumetric scattering phase function for fog and smoke.
* **`texture.h`**: Procedural and image-based surface patterns (`solid_color`, 3D spatial `checker_texture`, Perlin `noise_texture`, and UV-mapped `image_texture`).
* **`perlin.h`**: 3D lattice gradient Perlin noise generator with Hermite cubic smoothing and multi-octave turbulence.

### Camera, Rendering & Image I/O

* **`camera.h`**: Thin-lens perspective camera supporting configurable field of view (`vfov`), camera positioning (`lookfrom`, `lookat`, `vup`), aperture depth-of-field (`defocus_angle`, `focus_dist`), multi-sample anti-aliasing, recursive path tracing, and dual rendering to either an in-memory buffer or PNG disk output.
* **`main.cc`**: Scene assembly, Win32 window creation, GDI framebuffer blitting (`StretchDIBits`), and keyboard input handling.
* **`stb_image_write.h` & `rtw_stb_image.h`**: Public-domain image encoding/decoding wrappers for exporting PNG renders and loading external texture maps (such as `earthmap.jpg`).

---

## Setup & Build Guide

### Prerequisites

* **OS:** Windows 10/11 (uses native Win32 API for the interactive viewer)
* **Compiler:** MSVC (Visual Studio 2019/2022 Build Tools with C++17 support)
* **Build System:** CMake 3.10 or newer

### Building and Running

1. **Clone or open the project directory:**

   ```powershell
   cd path\to\RayTracer
   ```
2. **Generate the build files with CMake:**

   ```powershell
   cmake -B build
   ```
3. **Compile in Release mode** (strongly recommended—Release optimizations make ray tracing 10x–20x faster than Debug builds):

   ```powershell
   cmake --build build --config Release
   ```
4. **Run the interactive ray tracer:**

   ```powershell
   .\build\Release\inOneWeekend.exe
   ```

*(Optional)* To render textured globes in the Earth or Final scenes, place `stb_image.h` and `earthmap.jpg` in the project root directory.

---

## Development Timeline & Chapter Progression

This project was built incrementally over the past several months following the *Ray Tracing in One Weekend* curriculum (<https://raytracing.github.io/>):

* **Aug and Sept 2026 — Foundations & Core Ray Casting (*Ray Tracing in One Weekend*, Chapters 1–6)**
  * Set up the CMake C++17 build pipeline and replaced PPM text output with `stb_image_write.h` for direct PNG export.
  * Implemented `vec3.h`, `color.h`, and `ray.h` to generate a viewport camera and cast rays into a blue-to-white sky gradient.
  * Added analytic ray-sphere intersection, surface-normal visualization, front/back face tracking, `interval.h`, and `hittable_list.h` for multi-object scenes.
* **Oct 2026 — Materials, Path Tracing & Camera Optics (*Ray Tracing in One Weekend*, Chapters 7–14)**
  * Refactored rendering into `camera.h` and implemented jittered multi-sample anti-aliasing.
  * Built the recursive Monte Carlo path tracer with Lambertian diffuse scattering, shadow-acne filtering, and gamma-2 color correction.
  * Added `material.h` with fuzzy `metal` reflections and `dielectric` glass refraction (Snell's Law + Schlick's approximation), followed by a movable thin-lens camera (`vfov`, `lookfrom`, `lookat`, and `defocus_angle` depth of field) to complete the Book 1 cover scene.
* **Nov 2026 — Acceleration, Textures, Lights & Volumes (*Ray Tracing: The Next Week*, Chapters 1–10)**
  * Added ray timestamps for motion blur and implemented `aabb.h` + `bvh.h` Bounding Volume Hierarchies to accelerate complex scenes.
  * Built procedural 3D checker textures, Perlin noise turbulence (`perlin.h`), and image texture mapping (`rtw_stb_image.h`).
  * Implemented `quad.h` parallelograms, 6-sided boxes, emissive `diffuse_light` materials, `translate` / `rotate_y` instance wrappers, and `constant_medium.h` volumetric fog/smoke for Cornell Box and final scenes.
* **Dec 2026 — Interactive Win32 Viewport & Real-Time Camera Controls**
  * Extended `camera.h` with `render_to_buffer()` and built a native Win32 window loop in `main.cc` using `StretchDIBits`.
  * Added `WASD` + `QE` spatial movement, arrow-key camera rotation, and `Enter`-key high-resolution PNG export.

---

## Future Goals & Camera Roadmap

* **Full Camera Orientation & Roll Controls:** Expand the camera controller beyond yaw and pitch to support camera **roll** (tilting around the forward `w` axis), dynamic **field-of-view (`vfov`) zooming** via the mouse scroll wheel, and live **focus distance (`focus_dist`) / aperture (`defocus_angle`)** hotkeys for interactive depth-of-field adjustments.
* **Mouse-Look & Orbit Modes:** Capture cursor deltas in `WM_MOUSEMOVE` for smooth free-look rotation, plus a toggleable **Arcball / Orbit mode** that rotates the camera around `lookat` at a fixed radius.
* **Progressive Accumulation Rendering:** Instead of rendering a single fixed low-sample preview frame when stationary, progressively accumulate additional samples per pixel while the camera is idle so the image smoothly refines from noisy to noise-free in real time.
* **Multi-Threaded CPU Rendering (OpenMP):** Parallelize the outer scanline loop in `camera.h` across all available CPU cores with thread-local RNG state to boost interactive frame rates and cut high-resolution render times.
* **Cross-Platform Windowing:** Abstract the Win32 window layer behind SDL2 or GLFW so the interactive viewer compiles natively on Windows, Linux, and macOS.
