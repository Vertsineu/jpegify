#include "image.hpp"
#include "image_loader.hpp"
#include "image_type.hpp"
#include <iostream>

int main(int argc, char** argv) {
    ImageLoader loader;
    Image image(256, 256, 3);

    for (int i = 0; i< image.width(); ++i) {
        for (int j = 0; j < image.height(); ++j) {
            auto& pixel = image.at(i, j);
            pixel[0] = static_cast<uint8_t>((i * 255) / image.width());  // R
            pixel[1] = static_cast<uint8_t>((j * 255) / image.height()); // G
            pixel[2] = 128;                                              // B
        }
    }

    loader.save(image, "test.bmp", ImageType::IMAGE_BMP);


    std::cout << "hello world!" << std::endl;
    return 0;
}
