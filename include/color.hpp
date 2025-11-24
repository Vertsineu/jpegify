#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

struct RGB {
    RGB() : r(0.0), g(0.0), b(0.0) {}
    RGB(double red, double green, double blue)
        : r(red), g(green), b(blue) {}

    double r;
    double g;
    double b;

    RGB operator+(const RGB& other) const {
        return RGB(
            std::clamp(r + other.r, 0.0, 1.0),
            std::clamp(g + other.g, 0.0, 1.0),
            std::clamp(b + other.b, 0.0, 1.0)
        );
    }

    RGB operator-(const RGB& other) const {
        return RGB(
            std::clamp(r - other.r, 0.0, 1.0),
            std::clamp(g - other.g, 0.0, 1.0),
            std::clamp(b - other.b, 0.0, 1.0)
        );
    }

    RGB operator*(double scalar) const {
        return RGB(
            std::clamp(r * scalar, 0.0, 1.0),
            std::clamp(g * scalar, 0.0, 1.0),
            std::clamp(b * scalar, 0.0, 1.0)
        );
    }

    RGB operator/(double scalar) const {
        return RGB(
            std::clamp(r / scalar, 0.0, 1.0),
            std::clamp(g / scalar, 0.0, 1.0),
            std::clamp(b / scalar, 0.0, 1.0)
        );
    }
};

struct YCbCr {
    YCbCr() : y(0.0), cb(0.0), cr(0.0) {}
    YCbCr(double y, double cb, double cr)
        : y(y), cb(cb), cr(cr) {}

    double y;
    double cb;
    double cr;

    YCbCr operator+(const YCbCr& other) const {
        return YCbCr(
            std::clamp(y + other.y, 0.0, 1.0),
            std::clamp(cb + other.cb, 0.0, 1.0),
            std::clamp(cr + other.cr, 0.0, 1.0)
        );
    }

    YCbCr operator-(const YCbCr& other) const {
        return YCbCr(
            std::clamp(y - other.y, 0.0, 1.0),
            std::clamp(cb - other.cb, 0.0, 1.0),
            std::clamp(cr - other.cr, 0.0, 1.0)
        );
    }

    YCbCr operator*(double scalar) const {
        return YCbCr(
            std::clamp(y * scalar, 0.0, 1.0),
            std::clamp(cb * scalar, 0.0, 1.0),
            std::clamp(cr * scalar, 0.0, 1.0)
        );
    }

    YCbCr operator/(double scalar) const {
        return YCbCr(
            std::clamp(y / scalar, 0.0, 1.0),
            std::clamp(cb / scalar, 0.0, 1.0),
            std::clamp(cr / scalar, 0.0, 1.0)
        );
    }
};

static inline YCbCr rgb_to_ycbcr(const RGB& rgb) {
    double Y  =  0.299 * rgb.r + 0.587 * rgb.g + 0.114 * rgb.b;
    double Cb = -0.168736 * rgb.r - 0.331264 * rgb.g + 0.5 * rgb.b + 0.5;
    double Cr =  0.5 * rgb.r - 0.418688 * rgb.g - 0.081312 * rgb.b + 0.5;

    return YCbCr(
        std::clamp(Y, 0.0, 1.0),
        std::clamp(Cb, 0.0, 1.0),
        std::clamp(Cr, 0.0, 1.0)
    );
}

static inline RGB ycbcr_to_rgb(const YCbCr& ycbcr) {
    double r = ycbcr.y + 1.402 * (ycbcr.cr - 0.5);
    double g = ycbcr.y - 0.344136 * (ycbcr.cb - 0.5) - 0.714136 * (ycbcr.cr - 0.5);
    double b = ycbcr.y + 1.772 * (ycbcr.cb - 0.5);

    return RGB(
        std::clamp(r, 0.0, 1.0),
        std::clamp(g, 0.0, 1.0),
        std::clamp(b, 0.0, 1.0)
    );
}

static inline uint8_t real_to_byte(double value) {
    return static_cast<uint8_t>(std::clamp(static_cast<int>(std::round(value * 255.0)), 0, 255));
}

static inline double byte_to_real(uint8_t byte) {
    return static_cast<double>(byte) / 255.0;
}
