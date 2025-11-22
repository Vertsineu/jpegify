#include "image_codec.hpp"
#include <fstream>
#include <iostream>
#include <vector>

bool BMPImageCodec::load(const std::string& file, Image& image) {
    std::ifstream ifs(file, std::ios::binary);
    if (!ifs) {
        std::cerr << "Error: Cannot open file " << file << std::endl;
        return false;
    }

    BMPFileHeader file_header;
    BMPInfoHeader info_header;

    // Read file header
    ifs.read(reinterpret_cast<char*>(&file_header), sizeof(file_header));
    if (file_header.file_type != 0x4D42) {
        std::cerr << "Error: Not a BMP file" << std::endl;
        return false;
    }

    // Read info header
    ifs.read(reinterpret_cast<char*>(&info_header), sizeof(info_header));

    // Check if we support this format (24-bit uncompressed)
    if (info_header.bit_count != 24 || info_header.compression != 0) {
        std::cerr << "Error: Only 24-bit uncompressed BMP is supported" << std::endl;
        return false;
    }

    // Move to pixel data
    ifs.seekg(file_header.offset_data, ifs.beg);

    int width = info_header.width;
    int height = std::abs(info_header.height);
    bool top_down = info_header.height < 0;

    // Create image
    image = Image(width, height, 3);

    // BMP rows are padded to multiples of 4 bytes
    int row_padded = (width * 3 + 3) & (~3);
    std::vector<uint8_t> row_data(row_padded);

    // Read pixel data (BMP stores bottom-to-top by default)
    for (int y = 0; y < height; ++y) {
        ifs.read(reinterpret_cast<char*>(row_data.data()), row_padded);
        
        int img_y = top_down ? y : (height - 1 - y);
        
        for (int x = 0; x < width; ++x) {
            // BMP stores as BGR
            auto& pixel = image.at(x, img_y);
            pixel[2] = row_data[x * 3 + 0];  // B
            pixel[1] = row_data[x * 3 + 1];  // G
            pixel[0] = row_data[x * 3 + 2];  // R
            pixel[3] = 255;                   // A
        }
    }

    return true;
}

bool BMPImageCodec::save(const Image& image, const std::string& file) {
    std::ofstream ofs(file, std::ios::binary);
    if (!ofs) {
        std::cerr << "Error: Cannot create file " << file << std::endl;
        return false;
    }

    int width = image.width();
    int height = image.height();

    // BMP rows are padded to multiples of 4 bytes
    int row_padded = (width * 3 + 3) & (~3);
    int padding = row_padded - width * 3;

    BMPFileHeader file_header;
    file_header.offset_data = sizeof(BMPFileHeader) + sizeof(BMPInfoHeader);
    file_header.file_size = file_header.offset_data + row_padded * height;

    BMPInfoHeader info_header;
    info_header.size = sizeof(BMPInfoHeader);
    info_header.width = width;
    info_header.height = height; // Positive = bottom-up
    info_header.planes = 1;
    info_header.bit_count = 24;
    info_header.compression = 0; // Uncompressed
    info_header.size_image = row_padded * height;

    // Write headers
    ofs.write(reinterpret_cast<const char *>(&file_header), sizeof(file_header));
    ofs.write(reinterpret_cast<const char *>(&info_header), sizeof(info_header));

    // Write pixel data (bottom-to-top)
    std::vector<uint8_t> padding_bytes(padding, 0);

    for (int y = height - 1; y >= 0; --y) {
        for (int x = 0; x < width; ++x) {
            const auto &pixel = image.at(x, y);
            // Write as BGR
            ofs.put(pixel[2]); // B
            ofs.put(pixel[1]); // G
            ofs.put(pixel[0]); // R
        }
        // Write padding
        if (padding > 0) {
            ofs.write(reinterpret_cast<const char *>(padding_bytes.data()), padding);
        }
    }

    return true;
}

bool JPEGImageCodec::load(const std::string& file, Image& image) {
    // Implementation of JPEG loading (omitted for brevity)
    return true;
}

bool JPEGImageCodec::save(const Image& image, const std::string& file) {
    // Implementation of JPEG saving (omitted for brevity)
    return true;
}
