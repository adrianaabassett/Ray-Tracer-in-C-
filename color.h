#ifndef COLOR_H
#define COLOR_H

#include "interval.h"
#include "vec3.h"

#include <cmath>
#include <vector>

inline double linear_to_gamma(double linear_component) {
    if (linear_component > 0)
        return std::sqrt(linear_component);

    return 0;
}

inline void write_color(std::vector<unsigned char>& framebuffer, int offset,
                        const color& accumulated, int samples_per_pixel) {
    double inv_samples = 1.0 / samples_per_pixel;
    double r = accumulated.x() * inv_samples;
    double g = accumulated.y() * inv_samples;
    double b = accumulated.z() * inv_samples;

    // Replace NaN components with zero.
    if (r != r) r = 0.0;
    if (g != g) g = 0.0;
    if (b != b) b = 0.0;

    r = linear_to_gamma(r);
    g = linear_to_gamma(g);
    b = linear_to_gamma(b);

    static const interval valid_range(0.000, 0.999);
    framebuffer[offset + 0] = static_cast<unsigned char>(256 * valid_range.clamp(r));
    framebuffer[offset + 1] = static_cast<unsigned char>(256 * valid_range.clamp(g));
    framebuffer[offset + 2] = static_cast<unsigned char>(256 * valid_range.clamp(b));
}

#endif
