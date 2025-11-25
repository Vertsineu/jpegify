#include "image.hpp"
#include "image_loader.hpp"
#include "image_type.hpp"
#include <iostream>
#include <string>
#include <algorithm>
#include <random>
#include <cstring>

std::string get_extension(const std::string& filename) {
    size_t pos = filename.find_last_of('.');
    if (pos == std::string::npos) {
        return "";
    }
    std::string ext = filename.substr(pos + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    return ext;
}

ImageType get_image_type(const std::string& filename) {
    std::string ext = get_extension(filename);
    if (ext == "bmp") {
        return ImageType::IMAGE_BMP;
    } else if (ext == "jpg" || ext == "jpeg") {
        return ImageType::IMAGE_JPEG;
    }
    return ImageType::IMAGE_UNKNOWN;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage:" << std::endl;
        std::cerr << "  Convert: " << argv[0] << " <input_file> <output_file>" << std::endl;
        std::cerr << "  Generate noise: " << argv[0] << " --noise <width> <height> <output_file>" << std::endl;
        std::cerr << "Supported formats: .bmp, .jpg, .jpeg" << std::endl;
        return 1;
    }

    // Check if generating noise image
    if (std::strcmp(argv[1], "--noise") == 0 || std::strcmp(argv[1], "-n") == 0) {
        if (argc != 5) {
            std::cerr << "Usage: " << argv[0] << " --noise <width> <height> <output_file>" << std::endl;
            return 1;
        }

        int width = std::stoi(argv[2]);
        int height = std::stoi(argv[3]);
        std::string output_file = argv[4];

        if (width <= 0 || height <= 0) {
            std::cerr << "Error: Width and height must be positive" << std::endl;
            return 1;
        }

        ImageType output_type = get_image_type(output_file);
        if (output_type == ImageType::IMAGE_UNKNOWN) {
            std::cerr << "Error: Unsupported output file format" << std::endl;
            return 1;
        }

        // Generate noise image
        Image<RGB> image(width, height, 3);
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<double> dis(0.0, 1.0);

        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                auto& pixel = image.at(x, y);
                pixel.r = dis(gen);
                pixel.g = dis(gen);
                pixel.b = dis(gen);
            }
        }

        ImageLoader loader;
        std::cout << "Saving noise image to " << output_file << "..." << std::endl;
        if (!loader.save(image, output_file, output_type)) {
            std::cerr << "Error: Failed to save image" << std::endl;
            return 1;
        }

        std::cout << "Done! Generated " << width << "x" << height << " noise image" << std::endl;
        return 0;
    }

    // Convert mode
    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " <input_file> <output_file>" << std::endl;
        std::cerr << "Supported formats: .bmp, .jpg, .jpeg" << std::endl;
        return 1;
    }

    std::string input_file = argv[1];
    std::string output_file = argv[2];

    ImageType input_type = get_image_type(input_file);
    ImageType output_type = get_image_type(output_file);

    if (input_type == ImageType::IMAGE_UNKNOWN) {
        std::cerr << "Error: Unsupported input file format" << std::endl;
        return 1;
    }

    if (output_type == ImageType::IMAGE_UNKNOWN) {
        std::cerr << "Error: Unsupported output file format" << std::endl;
        return 1;
    }

    ImageLoader loader;
    Image<RGB> image;

    std::cout << "Loading " << input_file << "..." << std::endl;
    if (!loader.load(input_file, image, input_type)) {
        std::cerr << "Error: Failed to load image" << std::endl;
        return 1;
    }

    std::cout << "Image size: " << image.width() << "x" << image.height() << std::endl;
    std::cout << "Saving to " << output_file << "..." << std::endl;
    
    if (!loader.save(image, output_file, output_type)) {
        std::cerr << "Error: Failed to save image" << std::endl;
        return 1;
    }

    std::cout << "Done!" << std::endl;
    return 0;
}
