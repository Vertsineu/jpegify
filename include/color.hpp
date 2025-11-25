#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>

struct RGB {
    RGB() : r(0.0), g(0.0), b(0.0) {}
    RGB(double red, double green, double blue) {
        r = std::clamp(red, 0.0, 1.0);
        g = std::clamp(green, 0.0, 1.0);
        b = std::clamp(blue, 0.0, 1.0);
    }

    double r;
    double g;
    double b;

    double& component(int index) {
        switch (index) {
            case 0: return r;
            case 1: return g;
            case 2: return b;
            default: throw std::out_of_range("RGB component index out of range");
        }
    }
    
    const double& component(int index) const { return const_cast<RGB*>(this)->component(index); }

    const double& operator[](int index) const { return component(index); }
    double& operator[](int index) { return component(index); }

    RGB operator+(const RGB& other) const { return RGB(r + other.r, g + other.g, b + other.b); }
    RGB operator-(const RGB& other) const { return RGB(r - other.r, g - other.g, b - other.b); }
    RGB operator*(double scalar) const { return RGB(r * scalar, g * scalar, b * scalar); }
    RGB operator/(double scalar) const { return RGB(r / scalar, g / scalar, b / scalar); }

    RGB& operator+=(const RGB& other) {
        r = std::clamp(r + other.r, 0.0, 1.0);
        g = std::clamp(g + other.g, 0.0, 1.0);
        b = std::clamp(b + other.b, 0.0, 1.0);
        return *this;
    }

    RGB& operator-=(const RGB& other) {
        r = std::clamp(r - other.r, 0.0, 1.0);
        g = std::clamp(g - other.g, 0.0, 1.0);
        b = std::clamp(b - other.b, 0.0, 1.0);
        return *this;
    }

    RGB& operator*=(double scalar) {
        r = std::clamp(r * scalar, 0.0, 1.0);
        g = std::clamp(g * scalar, 0.0, 1.0);
        b = std::clamp(b * scalar, 0.0, 1.0);
        return *this;
    }

    RGB& operator/=(double scalar) {
        r = std::clamp(r / scalar, 0.0, 1.0);
        g = std::clamp(g / scalar, 0.0, 1.0);
        b = std::clamp(b / scalar, 0.0, 1.0);
        return *this;
    }
};

struct YCbCr {
    YCbCr() : y(0.0), cb(0.0), cr(0.0) {}
    YCbCr(double y, double cb, double cr)
        : y(y), cb(cb), cr(cr) {}

    double y;
    double cb;
    double cr;

    double& component(int index) {
        switch (index) {
            case 0: return y;
            case 1: return cb;
            case 2: return cr;
            default: throw std::out_of_range("YCbCr component index out of range");
        }
    }

    const double& component(int index) const { return const_cast<YCbCr*>(this)->component(index); }

    const double& operator[](int index) const { return component(index); }
    double& operator[](int index) { return component(index); }

    YCbCr operator+(const YCbCr& other) const { return YCbCr(y + other.y, cb + other.cb, cr + other.cr); }
    YCbCr operator-(const YCbCr& other) const { return YCbCr(y - other.y, cb - other.cb, cr - other.cr); }
    YCbCr operator*(double scalar) const { return YCbCr(y * scalar, cb * scalar, cr * scalar); }
    YCbCr operator/(double scalar) const { return YCbCr(y / scalar, cb / scalar, cr / scalar); }

    YCbCr& operator+=(const YCbCr& other) {
        y = std::clamp(y + other.y, 0.0, 1.0);
        cb = std::clamp(cb + other.cb, 0.0, 1.0);
        cr = std::clamp(cr + other.cr, 0.0, 1.0);
        return *this;
    }

    YCbCr& operator-=(const YCbCr& other) {
        y = std::clamp(y - other.y, 0.0, 1.0);
        cb = std::clamp(cb - other.cb, 0.0, 1.0);
        cr = std::clamp(cr - other.cr, 0.0, 1.0);
        return *this;
    }

    YCbCr& operator*=(double scalar) {
        y = std::clamp(y * scalar, 0.0, 1.0);
        cb = std::clamp(cb * scalar, 0.0, 1.0);
        cr = std::clamp(cr * scalar, 0.0, 1.0);
        return *this;
    }

    YCbCr& operator/=(double scalar) {
        y = std::clamp(y / scalar, 0.0, 1.0);
        cb = std::clamp(cb / scalar, 0.0, 1.0);
        cr = std::clamp(cr / scalar, 0.0, 1.0);
        return *this;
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
