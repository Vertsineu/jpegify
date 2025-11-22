#pragma once

#include "color.hpp"
#include <vector>

class Image {
public:
    Image() = default;
    Image(int width, int height, int channels) {
        width_ = width;
        height_ = height;
        channels_ = channels;
        pixels_.resize(width * height);
    };

    int width() const {
        return width_;
    }
    
    int height() const {
        return height_;
    }

    int channels() const {
        return channels_;
    }

    std::vector<RGB> data() const {
        return pixels_;
    }

    const RGB& at(int x, int y) const {
        return pixels_[y * width_ + x]; 
    }
    RGB& at(int x, int y) {
        return pixels_[y * width_ + x];
    }

private:
    int width_;
    int height_;
    int channels_;
    std::vector<RGB> pixels_;
};

