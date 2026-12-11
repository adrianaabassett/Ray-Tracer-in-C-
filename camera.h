#ifndef CAMERA_H
#define CAMERA_H

#include "rtweekend.h"
#include "hittable.h"
#include "material.h"
#include "stb_image_write.h"

#include <iostream>
#include <vector>

class camera {
  public:
    double aspect_ratio   = 1.0;
    int image_width       = 100;
    int samples_per_pixel = 10;
    int max_depth         = 10;
    color background      = color(0, 0, 0);

    double vfov     = 90;
    point3 lookfrom = point3(0, 0, 0);
    point3 lookat   = point3(0, 0, -1);
    vec3   vup      = vec3(0, 1, 0);

    double defocus_angle = 0;
    double focus_dist    = 10;

    int rendered_height() const {
        int h = static_cast<int>(image_width / aspect_ratio);
        return (h < 1) ? 1 : h;
    }

    void render_to_buffer(const hittable& world, std::vector<unsigned char>& framebuffer, bool show_progress = false) {
        setup();

        constexpr int channels = 3;
        framebuffer.resize(image_width * image_height * channels);

        for (int y = 0; y < image_height; ++y) {
            if (show_progress) {
                std::clog << "\rScanlines remaining: " << (image_height - y) << ' ' << std::flush;
            }
            for (int x = 0; x < image_width; ++x) {
                color total_color(0, 0, 0);
                for (int s = 0; s < samples_per_pixel; ++s) {
                    ray r = build_jittered_ray(x, y);
                    total_color += shade_ray(r, max_depth, world);
                }

                int offset = (y * image_width + x) * channels;
                write_color(framebuffer, offset, total_color, samples_per_pixel);
            }
        }
    }

    bool render(const hittable& world, const char* filename = "image.png") {
        std::vector<unsigned char> framebuffer;
        render_to_buffer(world, framebuffer, true);

        constexpr int channels = 3;
        if (stbi_write_png(filename, image_width, image_height, channels,
                           framebuffer.data(), image_width * channels)) {
            std::clog << "\rDone. Saved to " << filename << "          \n";
            return true;
        }

        std::cerr << "\rFailed to write " << filename << "         \n";
        return false;
    }

  private:
    int image_height = 0;
    point3 origin;
    point3 pixel_origin;
    vec3 step_u;
    vec3 step_v;
    vec3 u, v, w;
    vec3 defocus_disk_u;
    vec3 defocus_disk_v;

    void setup() {
        image_height = rendered_height();
        origin = lookfrom;

        double theta = degrees_to_radians(vfov);
        double h = std::tan(theta / 2);
        double vp_height = 2.0 * h * focus_dist;
        double vp_width = vp_height * (static_cast<double>(image_width) / image_height);

        w = unit_vector(lookfrom - lookat);
        u = unit_vector(cross(vup, w));
        v = cross(w, u);

        vec3 vp_u = vp_width * u;
        vec3 vp_v = vp_height * -v;

        step_u = vp_u / image_width;
        step_v = vp_v / image_height;

        point3 vp_top_left = origin - (focus_dist * w) - 0.5 * (vp_u + vp_v);
        pixel_origin = vp_top_left + 0.5 * (step_u + step_v);

        double defocus_radius = focus_dist * std::tan(degrees_to_radians(defocus_angle / 2));
        defocus_disk_u = u * defocus_radius;
        defocus_disk_v = v * defocus_radius;
    }

    ray build_jittered_ray(int x, int y) const {
        double jitter_x = random_double() - 0.5;
        double jitter_y = random_double() - 0.5;

        point3 target = pixel_origin + (x + jitter_x) * step_u + (y + jitter_y) * step_v;
        point3 ray_origin = (defocus_angle <= 0) ? origin : defocus_disk_sample();
        double ray_time = random_double();

        return ray(ray_origin, target - ray_origin, ray_time);
    }

    point3 defocus_disk_sample() const {
        vec3 p = random_in_unit_disk();
        return origin + (p[0] * defocus_disk_u) + (p[1] * defocus_disk_v);
    }

    color shade_ray(const ray& r, int depth, const hittable& world) const {
        if (depth <= 0)
            return color(0, 0, 0);

        hit_record rec;
        if (!world.hit(r, interval(0.001, infinity), rec))
            return background;

        ray scattered;
        color attenuation;
        color color_from_emission = rec.mat->emitted(rec.u, rec.v, rec.p);

        if (!rec.mat->scatter(r, rec, attenuation, scattered))
            return color_from_emission;

        color color_from_scatter = attenuation * shade_ray(scattered, depth - 1, world);

        return color_from_emission + color_from_scatter;
    }
};

#endif
