#include "image.hpp"
#include "image_loader.hpp"
#include "image_type.hpp"
#include <ios>
#include <iostream>
#include <random>

int main(int argc, char** argv) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    ImageLoader loader;
    Image<RGB> image(256, 256, 3);

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<double> dis(0.0, 1.0);
    
    for (int i = 0; i< image.width(); ++i) {
        for (int j = 0; j < image.height(); ++j) {
            auto& pixel = image.at(i, j);
            pixel.r = dis(gen);
            pixel.g = dis(gen);
            pixel.b = dis(gen);
        }
    }

    loader.save(image, "test.jpg", ImageType::IMAGE_JPEG);
    loader.load("test.jpg", image, ImageType::IMAGE_JPEG);
    loader.save(image, "test.bmp", ImageType::IMAGE_BMP);

    std::cout << "hello world!" << std::endl;
    return 0;
}
