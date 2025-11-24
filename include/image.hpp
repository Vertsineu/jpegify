#pragma once

#include "color.hpp"
#include <vector>

template<typename P>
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

    const std::vector<P>& data() const {
        return pixels_;
    }

    const P& at(int x, int y) const {
        return pixels_[y * width_ + x]; 
    }
    P& at(int x, int y) {
        return pixels_[y * width_ + x];
    }

    Image pad(int block_width, int block_height) const {
        int padded_width = (width_ + block_width - 1) / block_width * block_width;
        int padded_height = (height_ + block_height - 1) / block_height * block_height;
        Image padded_image(padded_width, padded_height, channels_);

        for (int y = 0; y < padded_height; ++y) {
            for (int x = 0; x < padded_width; ++x) {
                if (x < width_ && y < height_) {
                    padded_image.at(x, y) = this->at(x, y);
                } else {
                    // Pad with edge pixels
                    int src_x = std::min(x, width_ - 1);
                    int src_y = std::min(y, height_ - 1);
                    padded_image.at(x, y) = this->at(src_x, src_y);
                }
            }
        }
        return padded_image;
    }

    Image clip(int left, int top, int width, int height) const {
        Image clipped_image(width, height, channels_);
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                clipped_image.at(x, y) = this->at(left + x, top + y);
            }
        }
        return clipped_image;   
    }

    Image downsample(int core_width, int core_height) const {
        int new_width = width_ / core_width;
        int new_height = height_ / core_height;
        Image downsampled_image(new_width, new_height, channels_);

        for (int y = 0; y < new_height; ++y) {
            for (int x = 0; x < new_width; ++x) {
                // Average core_size x core_size block
                P sum{};
                const int area = core_width * core_height;
                for (int dy = 0; dy < core_height; ++dy) {
                    for (int dx = 0; dx < core_width; ++dx) {
                        // to avoid overflow, do division here
                        sum = sum + (this->at(x * core_width + dx, y * core_height + dy) / area);
                    }
                }
                downsampled_image.at(x, y) = sum;
            }
        }
        return downsampled_image;
    }

    std::vector<Image> split(int block_width, int block_height) const {
        std::vector<Image> blocks;
        int blocks_x = width_ / block_width;
        int blocks_y = height_ / block_height;

        for (int by = 0; by < blocks_y; ++by) {
            for (int bx = 0; bx < blocks_x; ++bx) {
                Image block = this->clip(bx * block_width, by * block_height, block_width, block_height);
                blocks.push_back(block);
            }
        }
        return blocks;
    }

    template <typename T>
    Image<T> convert() const;

    template <typename V>
    std::vector<V> component(int channel) const;

    Image operator+(const Image& other) const {
        Image result(width_, height_, channels_);
        for (int y = 0; y < height_; ++y) {
            for (int x = 0; x < width_; ++x) {
                result.at(x, y) = this->at(x, y) + other.at(x, y);
            }
        }
        return result;
    }

    Image operator-(const Image& other) const {
        Image result(width_, height_, channels_);
        for (int y = 0; y < height_; ++y) {
            for (int x = 0; x < width_; ++x) {
                result.at(x, y) = this->at(x, y) - other.at(x, y);
            }
        }
        return result;
    }

    Image operator*(double scalar) const {
        Image result(width_, height_, channels_);
        for (int y = 0; y < height_; ++y) {
            for (int x = 0; x < width_; ++x) {
                result.at(x, y) = this->at(x, y) * scalar;
            }
        }
        return result;
    }

    Image operator/(double scalar) const {
        Image result(width_, height_, channels_);
        for (int y = 0; y < height_; ++y) {
            for (int x = 0; x < width_; ++x) {
                result.at(x, y) = this->at(x, y) / scalar;
            }
        }
        return result;
    }

private:
    int width_;
    int height_;
    int channels_;
    std::vector<P> pixels_;
};

template <>
template <>
inline Image<YCbCr> Image<RGB>::convert<>() const {
    Image<YCbCr> converted_image(width_, height_, channels_);
    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            const RGB& rgb_pixel = this->at(x, y);
            converted_image.at(x, y) = rgb_to_ycbcr(rgb_pixel);
        }
    }
    return converted_image;
}

template <>
template <>
inline Image<RGB> Image<YCbCr>::convert<>() const {
    Image<RGB> converted_image(width_, height_, channels_);
    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            const YCbCr& ycbcr_pixel = this->at(x, y);
            converted_image.at(x, y) = ycbcr_to_rgb(ycbcr_pixel);
        }
    }
    return converted_image;
}

template <> 
template <>
inline std::vector<double> Image<YCbCr>::component<>(int channel) const {
    std::vector<double> result(64);
    for (int y = 0; y < 8; ++y) {
        for (int x = 0; x < 8; ++x) {
            const YCbCr& pixel = this->at(x, y);
            switch (channel) {
                case 0: result[y * 8 + x] = pixel.y; break;
                case 1: result[y * 8 + x] = pixel.cb; break;
                case 2: result[y * 8 + x] = pixel.cr; break;
                default: result[y * 8 + x] = 0.0; break;
            }
        }
    }
    return result;
}

template <>
template <>
inline std::vector<double> Image<RGB>::component<>(int channel) const {
    std::vector<double> result(64);
    for (int y = 0; y < 8; ++y) {
        for (int x = 0; x < 8; ++x) {
            const RGB& pixel = this->at(x, y);
            switch (channel) {
                case 0: result[y * 8 + x] = pixel.r; break;
                case 1: result[y * 8 + x] = pixel.g; break;
                case 2: result[y * 8 + x] = pixel.b; break;
                default: result[y * 8 + x] = 0.0; break;
            }
        }
    }
    return result;
}
