#pragma once

#include "color.hpp"
#include "image_type.hpp"
#include "image_codec.hpp"
#include <memory>
#include <unordered_map>

// Use RGB as the default pixel type
class ImageLoader {
public:
    ImageLoader() {
        // register built-in codecs
        this->register_codecer(IMAGE_BMP, std::make_unique<BMPImageCodec>());
        this->register_codecer(IMAGE_JPEG, std::make_unique<JPEGImageCodec>());
    };

    void register_codecer(ImageType type, std::unique_ptr<ImageCodec> codec) {
        this->codecs_[type] = std::move(codec);
    }

    bool load(const std::string& file, Image<RGB>& image, ImageType type) {
        auto it = this->codecs_.find(type);
        if (it != this->codecs_.end()) {
            return it->second->load(file, image);
        }
        return false;
    }

    bool save(const Image<RGB>& image, const std::string& file, ImageType type) {
        auto it = this->codecs_.find(type);
        if (it != this->codecs_.end()) {
            return it->second->save(image, file);
        }
        return false;
    }

private:
    std::unordered_map<ImageType, std::unique_ptr<ImageCodec>> codecs_;
};
