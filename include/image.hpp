#pragma once

#include "color.hpp"
#include <vector>

template <typename P>
class Image;

template <typename P>
class ImageView;

template <typename P, typename V>
class ComponentView {
public:
    template <bool IsConst>
    class ComponentIteratorImpl {
    public:
        using ViewRef = std::conditional_t<IsConst, const ImageView<P>&, ImageView<P>&>;
        using ValueRef = std::conditional_t<IsConst, const V&, V&>;

        ComponentIteratorImpl(ViewRef view, int channel, int index)
            : view_(view), channel_(channel), index_(index) {}

        ValueRef operator*() const {
            int x = index_ % view_.width();
            int y = index_ / view_.width();
            return view_.at(x, y)[channel_];
        }

        ComponentIteratorImpl& operator++() { ++index_; return *this; }
        bool operator!=(const ComponentIteratorImpl& other) const { return index_ != other.index_; }
        bool operator==(const ComponentIteratorImpl& other) const { return index_ == other.index_; }

    private:
        ViewRef view_;
        int channel_;
        int index_;
    };

    using ComponentIterator = ComponentIteratorImpl<false>;
    using ConstComponentIterator = ComponentIteratorImpl<true>;

    ComponentView() = delete;
    ComponentView(ImageView<P>& view, int channel)
        : width_(view.width()), height_(view.height()), channel_(channel), view_(view) {}
    
    int width() const { return width_; }
    int height() const { return height_; }
    int size() const { return width_ * height_; }
    int channel() const { return channel_; }

    const V& at(int x, int y) const { return view_.at(x, y)[channel_]; }
    V& at(int x, int y) { return view_.at(x, y)[channel_]; }

    auto begin() { return ComponentIterator(view_, channel_, 0); }
    auto end() { return ComponentIterator(view_, channel_, width_ * height_); }
    auto cbegin() const { return ConstComponentIterator(view_, channel_, 0); }
    auto cend() const { return ConstComponentIterator(view_, channel_, width_ * height_); }

    const V& operator[] (int index) const { 
        int x = index % width_;
        int y = index / width_;
        return view_.at(x, y)[channel_];
    }
    V& operator[] (int index) {
        int x = index % width_;
        int y = index / width_;
        return view_.at(x, y)[channel_];
    }

    const ComponentView<P, V> view(int sx, int sy, int width, int height) const {
        return ComponentView<P, V>(view_.view(sx, sy, width, height), channel_);
    }
    ComponentView<P, V> view(int sx, int sy, int width, int height) {
        return ComponentView<P, V>(view_.view(sx, sy, width, height), channel_);
    }

    ComponentView<P, V>& operator=(const ComponentView<P, V>& other) {
        for (int i = 0; i < size(); ++i) {
            (*this)[i] = other[i];
        }
        return *this;
    }
    ComponentView<P, V>& operator+=(const ComponentView<P, V>& other) {
        for (int i = 0; i < size(); ++i) {
            (*this)[i] += other[i];
        }
        return *this;
    }

    ComponentView<P, V>& operator-=(const ComponentView<P, V>& other) {
        for (int i = 0; i < size(); ++i) {
            (*this)[i] -= other[i];
        }
        return *this;
    }

    ComponentView<P, V>& operator*=(double scalar) {
        for (int i = 0; i < size(); ++i) {
            (*this)[i] *= scalar;
        }
        return *this;
    }

    ComponentView<P, V>& operator/=(double scalar) {
        for (int i = 0; i < size(); ++i) {
            (*this)[i] /= scalar;
        }
        return *this;
    }

private:
    int width_;
    int height_;
    int channel_;
    ImageView<P> view_;
};

template <typename P>
class ImageView {
public:
    template <bool IsConst>
    class ImageIteratorImpl {
    public:
        using ImageRef = std::conditional_t<IsConst, const Image<P>&, Image<P>&>;
        using PixelRef = std::conditional_t<IsConst, const P&, P&>;

        ImageIteratorImpl(ImageRef image, int sx, int sy, int width, int height, int index)
            : image_(image), sx_(sx), sy_(sy), width_(width), height_(height), index_(index) {}

        PixelRef operator*() const {
            int x = sx_ + (index_ % width_);
            int y = sy_ + (index_ / width_);
            return image_.at(x, y);
        }

        ImageIteratorImpl& operator++() { ++index_; return *this; }
        bool operator!=(const ImageIteratorImpl& other) const { return index_ != other.index_; }
        bool operator==(const ImageIteratorImpl& other) const { return index_ == other.index_; }

    private:
        ImageRef image_;
        int sx_;
        int sy_;
        int width_;
        int height_;
        int index_;
    };

    using ImageIterator = ImageIteratorImpl<false>;
    using ConstImageIterator = ImageIteratorImpl<true>;

    ImageView() = delete;
    ImageView(Image<P>& image, int sx, int sy, int width, int height)
        : image_(image), sx_(sx), sy_(sy), width_(width), height_(height) {}

    int width() const { return width_; }
    int height() const { return height_; }
    int size() const { return width_ * height_; }
    int channels() const { return image_.channels(); }

    const P& at(int x, int y) const { return image_.at(sx_ + x, sy_ + y); }
    P& at(int x, int y) { return image_.at(sx_ + x, sy_ + y); }

    auto begin() { return ImageIterator(image_, sx_, sy_, width_, height_, 0); }
    auto end() { return ImageIterator(image_, sx_, sy_, width_, height_, width_ * height_); }
    auto cbegin() const { return ConstImageIterator(image_, sx_, sy_, width_, height_, 0); }
    auto cend() const { return ConstImageIterator(image_, sx_, sy_, width_, height_, width_ * height_); }

    const ImageView<P> view(int sx, int sy, int width, int height) const { 
        return ImageView<P>(image_, sx_ + sx, sy_ + sy, width, height);
    }
    ImageView<P> view(int sx, int sy, int width, int height) {
        return ImageView<P>(image_, sx_ + sx, sy_ + sy, width, height);
    }

    template <typename V>
    const ComponentView<P, V> component(int channel) const {
        return ComponentView<P, V>(const_cast<ImageView<P>&>(*this), channel);
    }
    template <typename V>
    ComponentView<P, V> component(int channel) {
        return ComponentView<P, V>(*this, channel);
    }

    const P& operator[] (int index) const { 
        int x = index % width_;
        int y = index / width_;
        return image_.at(sx_ + x, sy_ + y);
    }
    P& operator[] (int index) { 
        int x = index % width_;
        int y = index / width_;
        return image_.at(sx_ + x, sy_ + y);
    }

    ImageView<P>& operator=(const ImageView<P>& other) {
        for (int i = 0; i < size(); ++i) {
            (*this)[i] = other[i];
        }
        return *this;
    }
    ImageView<P>& operator+=(const ImageView<P>& other) {
        for (int i = 0; i < size(); ++i) {
            (*this)[i] += other[i];
        }
        return *this;
    }

    ImageView<P>& operator-=(const ImageView<P>& other) {
        for (int i = 0; i < size(); ++i) {
            (*this)[i] -= other[i];
        }
        return *this;
    }

    ImageView<P>& operator*=(double scalar) {
        for (int i = 0; i < size(); ++i) {
            (*this)[i] *= scalar;
        }
        return *this;
    }

    ImageView<P>& operator/=(double scalar) {
        for (int i = 0; i < size(); ++i) {
            (*this)[i] /= scalar;
        }
        return *this;
    }

private:
    Image<P>& image_;
    int sx_;
    int sy_;
    int width_;
    int height_;
};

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
    Image(const ImageView<P>& view) {
        width_ = view.width();
        height_ = view.height();
        channels_ = view.channels();
        pixels_.resize(width_ * height_);
        for (int y = 0; y < height_; ++y) {
            for (int x = 0; x < width_; ++x) {
                this->at(x, y) = view.at(x, y);
            }
        }
    };

    int width() const { return width_; }
    int height() const { return height_; }
    int size() const { return width_ * height_; }
    int channels() const { return channels_; }

    const P& at(int x, int y) const { return pixels_[y * width_ + x]; }
    P& at(int x, int y) { return pixels_[y * width_ + x]; }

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

    Image upsample(int core_width, int core_height) const {
        int new_width = width_ * core_width;
        int new_height = height_ * core_height;
        Image upsampled_image(new_width, new_height, channels_);

        for (int y = 0; y < new_height; ++y) {
            for (int x = 0; x < new_width; ++x) {
                upsampled_image.at(x, y) = this->at(x / core_width, y / core_height);
            }
        }
        return upsampled_image;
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

    static Image concat(const std::vector<Image> blocks, int nx, int ny, int block_width, int block_height) {
        Image concatenated_image(nx * block_width, ny * block_height, blocks[0].channels());
        for (int by = 0; by < ny; ++by) {
            for (int bx = 0; bx < nx; ++bx) {
                const Image& block = blocks[by * nx + bx];
                for (int y = 0; y < block_height; ++y) {
                    for (int x = 0; x < block_width; ++x) {
                        concatenated_image.at(bx * block_width + x, by * block_height + y) = block.at(x, y);
                    }
                }
            }
        }
        return concatenated_image;
    }

    const ImageView<P> view(int sx, int sy, int width, int height) const {
        return ImageView<P>(const_cast<Image<P>&>(*this), sx, sy, width, height);
    }
    ImageView<P> view(int sx, int sy, int width, int height) {
        return ImageView<P>(*this, sx, sy, width, height);
    }

    const ImageView<P> view() const {
        return ImageView<P>(const_cast<Image<P>&>(*this), 0, 0, width_, height_);
    }
    ImageView<P> view() {
        return ImageView<P>(*this, 0, 0, width_, height_);
    }

    template <typename T>
    Image<T> convert() const;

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
