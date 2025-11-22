#pragma once

#include <cstdint>

struct RGB {
    RGB() : r(0), g(0), b(0) {}
    RGB(uint8_t red, uint8_t green, uint8_t blue)
        : r(red), g(green), b(blue) {}

    uint8_t r;
    uint8_t g;
    uint8_t b;
};

struct YCbCr {
    YCbCr() : y(0), cb(0), cr(0) {}
    YCbCr(double y, double cb, double cr)
        : y(y), cb(cb), cr(cr) {}

    double y;
    double cb;
    double cr;
};
