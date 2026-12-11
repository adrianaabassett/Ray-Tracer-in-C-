#define _CRT_SECURE_NO_WARNINGS
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#undef STB_IMAGE_WRITE_IMPLEMENTATION

#include "rtweekend.h"

#include "bvh.h"
#include "camera.h"
#include "constant_medium.h"
#include "hittable.h"
#include "hittable_list.h"
#include "material.h"
#include "quad.h"
#include "sphere.h"
#include "texture.h"

#include <cstdint>
#include <vector>

struct ViewerState {
    hittable_list world;
    camera cam;
    std::vector<unsigned char> rgb_buffer;
    std::vector<uint32_t> bgra_buffer;
    int preview_width   = 320;
    int preview_samples = 6;
    int preview_depth   = 12;
    double move_speed   = 25.0;
    int current_scene   = 9;
};

static ViewerState g_state;

vec3 rotate_around_axis(const vec3& v, const vec3& axis, double angle_rad) {
    vec3 k = unit_vector(axis);
    double cos_a = std::cos(angle_rad);
    double sin_a = std::sin(angle_rad);
    return v * cos_a + cross(k, v) * sin_a + k * dot(k, v) * (1.0 - cos_a);
}

void resize_window_to_aspect(HWND hwnd) {
    if (!hwnd) return;
    int target_h = 640;
    int target_w = static_cast<int>(target_h * g_state.cam.aspect_ratio);

    RECT rect = { 0, 0, target_w, target_h };
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
    SetWindowPos(
        hwnd, nullptr, 0, 0,
        rect.right - rect.left,
        rect.bottom - rect.top,
        SWP_NOMOVE | SWP_NOZORDER
    );
}

void build_book2_scene(int scene_id, HWND hwnd = nullptr) {
    g_state.current_scene = scene_id;
    g_state.world.clear();

    // Reset default camera settings
    g_state.cam.aspect_ratio  = 16.0 / 9.0;
    g_state.cam.background    = color(0.70, 0.80, 1.00);
    g_state.cam.vfov          = 20;
    g_state.cam.lookfrom      = point3(13, 2, 3);
    g_state.cam.lookat        = point3(0, 0, 0);
    g_state.cam.vup           = vec3(0, 1, 0);
    g_state.cam.defocus_angle = 0.0;
    g_state.cam.focus_dist    = 10.0;
    g_state.move_speed        = 0.5;

    switch (scene_id) {
        case 1: { // Chapter 2 & 3: Motion Blur + BVH + Checker Floor
            hittable_list objects;
            auto checker = make_shared<checker_texture>(0.32, color(0.2, 0.3, 0.1), color(0.9, 0.9, 0.9));
            objects.add(make_shared<sphere>(point3(0, -1000, 0), 1000, make_shared<lambertian>(checker)));

            for (int a = -11; a < 11; a++) {
                for (int b = -11; b < 11; b++) {
                    auto choose_mat = random_double();
                    point3 center(a + 0.9 * random_double(), 0.2, b + 0.9 * random_double());

                    if ((center - point3(4, 0.2, 0)).length() > 0.9) {
                        shared_ptr<material> sphere_material;

                        if (choose_mat < 0.8) {
                            auto albedo = color::random() * color::random();
                            sphere_material = make_shared<lambertian>(albedo);
                            auto center2 = center + vec3(0, random_double(0, 0.5), 0);
                            objects.add(make_shared<sphere>(center, center2, 0.2, sphere_material));
                        } else if (choose_mat < 0.95) {
                            auto albedo = color::random(0.5, 1);
                            auto fuzz = random_double(0, 0.5);
                            sphere_material = make_shared<metal>(albedo, fuzz);
                            objects.add(make_shared<sphere>(center, 0.2, sphere_material));
                        } else {
                            sphere_material = make_shared<dielectric>(1.5);
                            objects.add(make_shared<sphere>(center, 0.2, sphere_material));
                        }
                    }
                }
            }

            objects.add(make_shared<sphere>(point3( 0, 1, 0), 1.0, make_shared<dielectric>(1.5)));
            objects.add(make_shared<sphere>(point3(-4, 1, 0), 1.0, make_shared<lambertian>(color(0.4, 0.2, 0.1))));
            objects.add(make_shared<sphere>(point3( 4, 1, 0), 1.0, make_shared<metal>(color(0.7, 0.6, 0.5), 0.0)));

            g_state.world = hittable_list(make_shared<bvh_node>(objects));
            break;
        }

        case 2: { // Chapter 4: Checkered Spheres
            auto checker = make_shared<checker_texture>(0.32, color(0.2, 0.3, 0.1), color(0.9, 0.9, 0.9));
            g_state.world.add(make_shared<sphere>(point3(0, -10, 0), 10, make_shared<lambertian>(checker)));
            g_state.world.add(make_shared<sphere>(point3(0,  10, 0), 10, make_shared<lambertian>(checker)));
            break;
        }

        case 3: { // Chapter 4: Image Texture Mapping (Earth)
            auto earth_texture = make_shared<image_texture>("earthmap.jpg");
            auto earth_surface = make_shared<lambertian>(earth_texture);
            g_state.world.add(make_shared<sphere>(point3(0, 0, 0), 2, earth_surface));
            g_state.cam.lookfrom = point3(0, 0, 12);
            break;
        }

        case 4: { // Chapter 5: Perlin Noise Marble Spheres
            auto pertext = make_shared<noise_texture>(4);
            g_state.world.add(make_shared<sphere>(point3(0, -1000, 0), 1000, make_shared<lambertian>(pertext)));
            g_state.world.add(make_shared<sphere>(point3(0, 2, 0), 2, make_shared<lambertian>(pertext)));
            break;
        }

        case 5: { // Chapter 6: Quadrilaterals
            auto left_red     = make_shared<lambertian>(color(1.0, 0.2, 0.2));
            auto back_green   = make_shared<lambertian>(color(0.2, 1.0, 0.2));
            auto right_blue   = make_shared<lambertian>(color(0.2, 0.2, 1.0));
            auto upper_orange = make_shared<lambertian>(color(1.0, 0.5, 0.0));
            auto lower_teal   = make_shared<lambertian>(color(0.2, 0.8, 0.8));

            g_state.world.add(make_shared<quad>(point3(-3, -2, 5), vec3(0, 0, -4), vec3(0, 4,  0), left_red));
            g_state.world.add(make_shared<quad>(point3(-2, -2, 0), vec3(4, 0,  0), vec3(0, 4,  0), back_green));
            g_state.world.add(make_shared<quad>(point3( 3, -2, 1), vec3(0, 0,  4), vec3(0, 4,  0), right_blue));
            g_state.world.add(make_shared<quad>(point3(-2,  3, 1), vec3(4, 0,  0), vec3(0, 0,  4), upper_orange));
            g_state.world.add(make_shared<quad>(point3(-2, -3, 5), vec3(4, 0,  0), vec3(0, 0, -4), lower_teal));

            g_state.cam.aspect_ratio = 1.0;
            g_state.cam.vfov         = 80;
            g_state.cam.lookfrom     = point3(0, 0, 9);
            break;
        }

        case 6: { // Chapter 7: Emissive Diffuse Lights
            auto pertext = make_shared<noise_texture>(4);
            g_state.world.add(make_shared<sphere>(point3(0, -1000, 0), 1000, make_shared<lambertian>(pertext)));
            g_state.world.add(make_shared<sphere>(point3(0, 2, 0), 2, make_shared<lambertian>(pertext)));

            auto difflight = make_shared<diffuse_light>(color(4, 4, 4));
            g_state.world.add(make_shared<sphere>(point3(0, 7, 0), 2, difflight));
            g_state.world.add(make_shared<quad>(point3(3, 1, -2), vec3(2, 0, 0), vec3(0, 2, 0), difflight));

            g_state.cam.background = color(0, 0, 0);
            g_state.cam.lookfrom   = point3(26, 3, 6);
            g_state.cam.lookat     = point3(0, 2, 0);
            g_state.move_speed     = 1.0;
            break;
        }

        case 7: { // Chapter 7 & 8: Cornell Box with Translated & Rotated Boxes
            auto red   = make_shared<lambertian>(color(0.65, 0.05, 0.05));
            auto white = make_shared<lambertian>(color(0.73, 0.73, 0.73));
            auto green = make_shared<lambertian>(color(0.12, 0.45, 0.15));
            auto light = make_shared<diffuse_light>(color(15, 15, 15));

            g_state.world.add(make_shared<quad>(point3(555, 0, 0), vec3(0, 555, 0), vec3(0, 0, 555), green));
            g_state.world.add(make_shared<quad>(point3(0, 0, 0), vec3(0, 555, 0), vec3(0, 0, 555), red));
            g_state.world.add(make_shared<quad>(point3(343, 554, 332), vec3(-130, 0, 0), vec3(0, 0, -105), light));
            g_state.world.add(make_shared<quad>(point3(0, 0, 0), vec3(555, 0, 0), vec3(0, 0, 555), white));
            g_state.world.add(make_shared<quad>(point3(555, 555, 555), vec3(-555, 0, 0), vec3(0, 0, -555), white));
            g_state.world.add(make_shared<quad>(point3(0, 0, 555), vec3(555, 0, 0), vec3(0, 555, 0), white));

            shared_ptr<hittable> box1 = box(point3(0, 0, 0), point3(165, 330, 165), white);
            box1 = make_shared<rotate_y>(box1, 15);
            box1 = make_shared<translate>(box1, vec3(265, 0, 295));
            g_state.world.add(box1);

            shared_ptr<hittable> box2 = box(point3(0, 0, 0), point3(165, 165, 165), white);
            box2 = make_shared<rotate_y>(box2, -18);
            box2 = make_shared<translate>(box2, vec3(130, 0, 65));
            g_state.world.add(box2);

            g_state.cam.aspect_ratio = 1.0;
            g_state.cam.background   = color(0, 0, 0);
            g_state.cam.vfov         = 40;
            g_state.cam.lookfrom     = point3(278, 278, -800);
            g_state.cam.lookat       = point3(278, 278, 0);
            g_state.move_speed       = 25.0;
            break;
        }

        case 8: { // Chapter 9: Cornell Box with Smoke & Fog Volumes
            auto red   = make_shared<lambertian>(color(0.65, 0.05, 0.05));
            auto white = make_shared<lambertian>(color(0.73, 0.73, 0.73));
            auto green = make_shared<lambertian>(color(0.12, 0.45, 0.15));
            auto light = make_shared<diffuse_light>(color(7, 7, 7));

            g_state.world.add(make_shared<quad>(point3(555, 0, 0), vec3(0, 555, 0), vec3(0, 0, 555), green));
            g_state.world.add(make_shared<quad>(point3(0, 0, 0), vec3(0, 555, 0), vec3(0, 0, 555), red));
            g_state.world.add(make_shared<quad>(point3(113, 554, 127), vec3(330, 0, 0), vec3(0, 0, 305), light));
            g_state.world.add(make_shared<quad>(point3(0, 555, 0), vec3(555, 0, 0), vec3(0, 0, 555), white));
            g_state.world.add(make_shared<quad>(point3(0, 0, 0), vec3(555, 0, 0), vec3(0, 0, 555), white));
            g_state.world.add(make_shared<quad>(point3(0, 0, 555), vec3(555, 0, 0), vec3(0, 555, 0), white));

            shared_ptr<hittable> box1 = box(point3(0, 0, 0), point3(165, 330, 165), white);
            box1 = make_shared<rotate_y>(box1, 15);
            box1 = make_shared<translate>(box1, vec3(265, 0, 295));

            shared_ptr<hittable> box2 = box(point3(0, 0, 0), point3(165, 165, 165), white);
            box2 = make_shared<rotate_y>(box2, -18);
            box2 = make_shared<translate>(box2, vec3(130, 0, 65));

            g_state.world.add(make_shared<constant_medium>(box1, 0.01, color(0, 0, 0)));
            g_state.world.add(make_shared<constant_medium>(box2, 0.01, color(1, 1, 1)));

            g_state.cam.aspect_ratio = 1.0;
            g_state.cam.background   = color(0, 0, 0);
            g_state.cam.vfov         = 40;
            g_state.cam.lookfrom     = point3(278, 278, -800);
            g_state.cam.lookat       = point3(278, 278, 0);
            g_state.move_speed       = 25.0;
            break;
        }

        case 9:
        default: { // Chapter 10: Book 2 Final Scene (All Features Combined)
            hittable_list boxes1;
            auto ground = make_shared<lambertian>(color(0.48, 0.83, 0.53));

            int boxes_per_side = 20;
            for (int i = 0; i < boxes_per_side; i++) {
                for (int j = 0; j < boxes_per_side; j++) {
                    auto w  = 100.0;
                    auto x0 = -1000.0 + i * w;
                    auto z0 = -1000.0 + j * w;
                    auto y0 = 0.0;
                    auto x1 = x0 + w;
                    auto y1 = random_double(1, 101);
                    auto z1 = z0 + w;

                    boxes1.add(box(point3(x0, y0, z0), point3(x1, y1, z1), ground));
                }
            }

            g_state.world.add(make_shared<bvh_node>(boxes1));

            // Overhead area light
            auto light = make_shared<diffuse_light>(color(7, 7, 7));
            g_state.world.add(make_shared<quad>(point3(123, 554, 147), vec3(300, 0, 0), vec3(0, 0, 265), light));

            // Motion-blurred diffuse sphere
            auto center1 = point3(400, 400, 200);
            auto center2 = center1 + vec3(30, 0, 0);
            auto sphere_material = make_shared<lambertian>(color(0.7, 0.3, 0.1));
            g_state.world.add(make_shared<sphere>(center1, center2, 50, sphere_material));

            // Glass & brushed metal spheres
            g_state.world.add(make_shared<sphere>(point3(260, 150, 45), 50, make_shared<dielectric>(1.5)));
            g_state.world.add(make_shared<sphere>(
                point3(0, 150, 145), 50, make_shared<metal>(color(0.8, 0.8, 0.9), 1.0)
            ));

            // Subsurface scattering sphere (glass shell + dense blue medium)
            auto boundary = make_shared<sphere>(point3(360, 150, 145), 70, make_shared<dielectric>(1.5));
            g_state.world.add(boundary);
            g_state.world.add(make_shared<constant_medium>(boundary, 0.2, color(0.2, 0.4, 0.9)));

            // Global thin atmospheric mist
            boundary = make_shared<sphere>(point3(0, 0, 0), 5000, make_shared<dielectric>(1.5));
            g_state.world.add(make_shared<constant_medium>(boundary, 0.0001, color(1, 1, 1)));

            // Image-mapped Earth globe & Perlin noise marble sphere
            auto emat = make_shared<lambertian>(make_shared<image_texture>("earthmap.jpg"));
            g_state.world.add(make_shared<sphere>(point3(400, 200, 400), 100, emat));
            auto pertext = make_shared<noise_texture>(0.2);
            g_state.world.add(make_shared<sphere>(point3(220, 280, 300), 80, make_shared<lambertian>(pertext)));

            // Instanced (rotated & translated) BVH cluster of 1,000 small spheres
            hittable_list boxes2;
            auto white = make_shared<lambertian>(color(0.73, 0.73, 0.73));
            int ns = 1000;
            for (int j = 0; j < ns; j++) {
                boxes2.add(make_shared<sphere>(point3::random(0, 165), 10, white));
            }

            g_state.world.add(make_shared<translate>(
                make_shared<rotate_y>(make_shared<bvh_node>(boxes2), 15),
                vec3(-100, 270, 395)
            ));

            g_state.cam.aspect_ratio = 1.0;
            g_state.cam.background   = color(0, 0, 0);
            g_state.cam.vfov         = 40;
            g_state.cam.lookfrom     = point3(478, 278, -600);
            g_state.cam.lookat       = point3(278, 278, 0);
            g_state.move_speed       = 25.0;
            break;
        }
    }

    resize_window_to_aspect(hwnd);
}

void render_preview(HWND hwnd) {
    g_state.cam.image_width       = g_state.preview_width;
    g_state.cam.samples_per_pixel = g_state.preview_samples;
    g_state.cam.max_depth         = g_state.preview_depth;

    g_state.cam.render_to_buffer(g_state.world, g_state.rgb_buffer, false);

    int w = g_state.cam.image_width;
    int h = g_state.cam.rendered_height();
    g_state.bgra_buffer.resize(w * h);

    for (int i = 0; i < w * h; ++i) {
        uint32_t r = g_state.rgb_buffer[i * 3 + 0];
        uint32_t g = g_state.rgb_buffer[i * 3 + 1];
        uint32_t b = g_state.rgb_buffer[i * 3 + 2];
        g_state.bgra_buffer[i] = (0xFFu << 24) | (r << 16) | (g << 8) | b;
    }

    InvalidateRect(hwnd, nullptr, FALSE);
}

void handle_keypress(HWND hwnd, WPARAM key) {
    const double move_speed = g_state.move_speed;
    const double turn_speed = degrees_to_radians(5.0);

    vec3 view_dir = g_state.cam.lookat - g_state.cam.lookfrom;
    vec3 forward  = unit_vector(view_dir);
    vec3 right    = unit_vector(cross(forward, g_state.cam.vup));
    vec3 world_up = vec3(0, 1, 0);

    bool moved = true;

    // Switch between Book 2 scenes using number keys 1-9
    if (key >= '1' && key <= '9') {
        int scene_num = static_cast<int>(key - '0');
        SetWindowTextA(hwnd, "Ray Tracer (Book 2) - Loading scene...");
        build_book2_scene(scene_num, hwnd);
        SetWindowTextA(hwnd, "Ray Tracer (Book 2) - WASD: Move | Q/E: Down/Up | Arrows: Look | 1-9: Scenes | Enter: Save");
        render_preview(hwnd);
        return;
    }

    switch (key) {
        // Horizontal movement (WASD)
        case 'W':
            g_state.cam.lookfrom += forward * move_speed;
            g_state.cam.lookat   += forward * move_speed;
            break;
        case 'S':
            g_state.cam.lookfrom -= forward * move_speed;
            g_state.cam.lookat   -= forward * move_speed;
            break;
        case 'A':
            g_state.cam.lookfrom -= right * move_speed;
            g_state.cam.lookat   -= right * move_speed;
            break;
        case 'D':
            g_state.cam.lookfrom += right * move_speed;
            g_state.cam.lookat   += right * move_speed;
            break;

        // Vertical movement (E = up, Q = down)
        case 'E':
        case VK_SPACE:
            g_state.cam.lookfrom += world_up * move_speed;
            g_state.cam.lookat   += world_up * move_speed;
            break;
        case 'Q':
        case VK_SHIFT:
            g_state.cam.lookfrom -= world_up * move_speed;
            g_state.cam.lookat   -= world_up * move_speed;
            break;

        // Look around (Arrow keys)
        case VK_LEFT:
            g_state.cam.lookat = g_state.cam.lookfrom + rotate_around_axis(view_dir, world_up, turn_speed);
            break;
        case VK_RIGHT:
            g_state.cam.lookat = g_state.cam.lookfrom + rotate_around_axis(view_dir, world_up, -turn_speed);
            break;
        case VK_UP:
            g_state.cam.lookat = g_state.cam.lookfrom + rotate_around_axis(view_dir, right, turn_speed);
            break;
        case VK_DOWN:
            g_state.cam.lookat = g_state.cam.lookfrom + rotate_around_axis(view_dir, right, -turn_speed);
            break;

        // High-quality render to image.png
        case VK_RETURN: {
            SetWindowTextA(hwnd, "Ray Tracer (Book 2) - Rendering high-res image.png...");
            g_state.cam.image_width       = 800;
            g_state.cam.samples_per_pixel = 150;
            g_state.cam.max_depth         = 40;
            g_state.cam.render(g_state.world, "image.png");
            SetWindowTextA(hwnd, "Ray Tracer (Book 2) - Saved image.png! (WASD / QE / Arrows / 1-9 / Enter)");
            moved = false;
            break;
        }

        case VK_ESCAPE:
            PostQuitMessage(0);
            return;

        default:
            moved = false;
            break;
    }

    if (moved) {
        render_preview(hwnd);
    }
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_KEYDOWN:
            handle_keypress(hwnd, wParam);
            return 0;

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            if (!g_state.bgra_buffer.empty()) {
                RECT client_rect;
                GetClientRect(hwnd, &client_rect);
                int dst_w = client_rect.right - client_rect.left;
                int dst_h = client_rect.bottom - client_rect.top;

                int src_w = g_state.cam.image_width;
                int src_h = g_state.cam.rendered_height();

                BITMAPINFO bmi{};
                bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
                bmi.bmiHeader.biWidth       = src_w;
                bmi.bmiHeader.biHeight      = -src_h; // Negative = top-down image
                bmi.bmiHeader.biPlanes      = 1;
                bmi.bmiHeader.biBitCount    = 32;
                bmi.bmiHeader.biCompression = BI_RGB;

                StretchDIBits(
                    hdc,
                    0, 0, dst_w, dst_h,
                    0, 0, src_w, src_h,
                    g_state.bgra_buffer.data(),
                    &bmi,
                    DIB_RGB_COLORS,
                    SRCCOPY
                );
            }

            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProcA(hwnd, uMsg, wParam, lParam);
}

int main() {
    // Default to Scene 9: Book 2 Chapter 10 Final Scene
    build_book2_scene(9);

    HINSTANCE hInstance = GetModuleHandleA(nullptr);
    const char* CLASS_NAME = "RayTracerWindowClass";

    WNDCLASSA wc{};
    wc.lpfnWndProc   = WindowProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassA(&wc);

    int initial_h = 640;
    int initial_w = static_cast<int>(initial_h * g_state.cam.aspect_ratio);
    RECT rect = { 0, 0, initial_w, initial_h };
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);

    HWND hwnd = CreateWindowExA(
        0,
        CLASS_NAME,
        "Ray Tracer (Book 2) - WASD: Move | Q/E: Down/Up | Arrows: Look | 1-9: Scenes | Enter: Save",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rect.right - rect.left,
        rect.bottom - rect.top,
        nullptr, nullptr, hInstance, nullptr
    );

    if (!hwnd) return 1;

    render_preview(hwnd);

    MSG msg{};
    while (GetMessageA(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    return 0;
}
