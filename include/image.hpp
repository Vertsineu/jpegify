#pragma once

#include <array>
#include <cstdint>
#include <vector>

class Image {
public:
    Image() = default;
    Image(int width, int height, int channels) {
        width_ = width;
        height_ = height;
        channels_ = channels;
        pixels_.resize(width * height, {0, 0, 0, 0});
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

    const std::array<uint8_t, 4>& at(int x, int y) const {
        return pixels_[y * width_ + x]; 
    }
    std::array<uint8_t, 4>& at(int x, int y) {
        return pixels_[y * width_ + x];
    }

private:
    int width_;
    int height_;
    int channels_;
    std::vector<std::array<uint8_t, 4>> pixels_;
};

