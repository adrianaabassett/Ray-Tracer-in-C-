#ifndef RTW_STB_IMAGE_H
#define RTW_STB_IMAGE_H

#ifdef _MSC_VER
    #pragma warning (push, 0)
#endif

#if defined(__has_include) && __has_include("stb_image.h")
    #define RTW_HAS_STB_IMAGE 1
    #define STB_IMAGE_IMPLEMENTATION
    #define STBI_FAILURE_USERMSG
    #include "stb_image.h"
    #undef STB_IMAGE_IMPLEMENTATION
#else
    #define RTW_HAS_STB_IMAGE 0
#endif

#include <cstdlib>
#include <iostream>
#include <string>

class rtw_image {
  public:
    rtw_image() {}

    rtw_image(const char* image_filename) {
        auto filename = std::string(image_filename);

        if (load(filename)) return;
        if (load("images/" + filename)) return;
        if (load("../images/" + filename)) return;
        if (load("../../images/" + filename)) return;

        std::cerr << "WARNING: Could not load image file '" << image_filename << "'.\n";
    }

    ~rtw_image() {
#if RTW_HAS_STB_IMAGE
        delete[] bdata;
        STBI_FREE(fdata);
#endif
    }

    bool load(const std::string& filename) {
#if RTW_HAS_STB_IMAGE
        auto n = bytes_per_pixel;
        fdata = stbi_loadf(filename.c_str(), &image_width, &image_height, &n, bytes_per_pixel);
        if (fdata == nullptr) return false;

        bytes_per_scanline = image_width * bytes_per_pixel;
        convert_to_bytes();
        return true;
#else
        (void)filename;
        return false;
#endif
    }

    int width()  const { return (fdata == nullptr) ? 0 : image_width; }
    int height() const { return (fdata == nullptr) ? 0 : image_height; }

    const unsigned char* pixel_data(int x, int y) const {
        static unsigned char magenta[] = { 255, 0, 255 };
        if (bdata == nullptr) return magenta;

        x = clamp(x, 0, image_width);
        y = clamp(y, 0, image_height);

        return bdata + y * bytes_per_scanline + x * bytes_per_pixel;
    }

  private:
    const int      bytes_per_pixel = 3;
    float         *fdata = nullptr;
    unsigned char *bdata = nullptr;
    int            image_width = 0;
    int            image_height = 0;
    int            bytes_per_scanline = 0;

    static int clamp(int x, int low, int high) {
        if (x < low) return low;
        if (x < high) return x;
        return high - 1;
    }

    static unsigned char float_to_byte(float value) {
        if (value <= 0.0f) return 0;
        if (1.0f <= value) return 255;
        return static_cast<unsigned char>(256.0f * value);
    }

    void convert_to_bytes() {
        int total_bytes = image_width * image_height * bytes_per_pixel;
        bdata = new unsigned char[total_bytes];

        auto *bptr = bdata;
        auto *fptr = fdata;
        for (auto i = 0; i < total_bytes; i++, fptr++, bptr++)
            *bptr = float_to_byte(*fptr);
    }
};

#ifdef _MSC_VER
    #pragma warning (pop)
#endif

#endif
