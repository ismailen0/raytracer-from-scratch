#ifndef COLORH
#define COLORH
#include <cstdint>
#include "vec3.h"
#include "interval.h"

using color = vec3;

double linear_to_gamma(double x);
void write_color(std::ostream& out, const color& pixel_color){
    // Note that we need to have r,g,b values in a range of [0,1]
    auto r = pixel_color.x();
    auto g = pixel_color.y();
    auto b = pixel_color.z();

    r = linear_to_gamma(r);
    g = linear_to_gamma(g);
    b = linear_to_gamma(b);

    static const interval intensity(0.000, 0.999);
    int rbyte = int(256 * intensity.clamp(r));
    int gbyte = int(256 * intensity.clamp(g));
    int bbyte = int(256 * intensity.clamp(b));

    out << rbyte << ' ' << gbyte << ' ' << bbyte << '\n';
}
inline double linear_to_gamma(double x) {
    return std::sqrt(x);
}

uint32_t to_pixel(const color& pixel_color){
    // Note that we need to have r,g,b values in a range of [0,1]
    auto r = pixel_color.x();
    auto g = pixel_color.y();
    auto b = pixel_color.z();

    r = linear_to_gamma(r);
    g = linear_to_gamma(g);
    b = linear_to_gamma(b);

    static const interval intensity(0.000, 0.999);
    int rbyte = int(256 * intensity.clamp(r));
    int gbyte = int(256 * intensity.clamp(g));
    int bbyte = int(256 * intensity.clamp(b));

    return 0xFF000000 | (rbyte << 16) | (gbyte << 8) | bbyte;
}
#endif