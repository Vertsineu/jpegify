#include "image.hpp"
#include "image_loader.hpp"
#include "image_type.hpp"
#include <iostream>
#include <random>

int main(int argc, char** argv) {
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

    std::cout << "hello world!" << std::endl;
    return 0;
}
