#include "image_codec.hpp"
#include "bit_writer.hpp"
#include "color.hpp"
#include "utils.hpp"
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <ostream>
#include <span>
#include <vector>

bool BMPImageCodec::load(const std::string& file, Image<RGB>& image) const {
    std::ifstream ifs(file, std::ios::binary);
    if (!ifs) {
        std::cerr << "Error: Cannot open file " << file << std::endl;
        return false;
    }

    BMPFileHeader file_header;
    BMPInfoHeader info_header;

    // Read file header
    read_struct(ifs, file_header);
    if (file_header.file_type != 0x4D42) {
        std::cerr << "Error: Not a BMP file" << std::endl;
        return false;
    }

    // Read info header
    read_struct(ifs, info_header);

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
    image = Image<RGB>(width, height, 3);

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
            pixel.r = byte_to_real(row_data[x * 3 + 2]); // R
            pixel.g = byte_to_real(row_data[x * 3 + 1]); // G
            pixel.b = byte_to_real(row_data[x * 3 + 0]); // B
        }
    }

    return true;
}

bool BMPImageCodec::save(const Image<RGB>& image, const std::string& file) const {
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
    info_header.size_image = row_padded * height;

    // Write headers
    write_struct(ofs, file_header);
    write_struct(ofs, info_header);

    // Write pixel data (bottom-to-top)
    std::vector<uint8_t> padding_bytes(padding, 0);

    for (int y = height - 1; y >= 0; --y) {
        for (int x = 0; x < width; ++x) {
            const auto &pixel = image.at(x, y);
            // Write as BGR
            ofs.put(real_to_byte(pixel.b)); // B
            ofs.put(real_to_byte(pixel.g)); // G
            ofs.put(real_to_byte(pixel.r)); // R
        }
        // Write padding
        if (padding > 0) {
            ofs.write(reinterpret_cast<const char*>(padding_bytes.data()), padding);
        }
    }

    return true;
}

bool JPEGImageCodec::load(const std::string& file, Image<RGB>& image) const {
    // Implementation of JPEG loading (omitted for brevity)
    return true;
}

bool JPEGImageCodec::save(const Image<RGB>& image, const std::string& file) const {
    std::ofstream ofs(file, std::ios::binary);
    if (!ofs) {
        std::cerr << "Error: Cannot create file " << file << std::endl;
        return false;
    }

    // SOI section
    JPEGSOI soi;
    write_struct(ofs, soi);
    
    // APP0 section
    JPEGAPP app0;
    write_struct(ofs, app0);

    // DQT section
    JPEGDQTHeader dqt_header;
    JPEGDQT luminance_dqt;
    JPEGDQT chrominance_dqt;

    dqt_header.length = to_big_endian_16(sizeof(luminance_dqt) + sizeof(chrominance_dqt) + 2); // including 2 bytes for length field
    write_struct(ofs, dqt_header);

    luminance_dqt.info = 0x00; // 8-bit, table id 0
    std::copy(std::begin(LUMINANCE_QUANT_TABLE), std::end(LUMINANCE_QUANT_TABLE), luminance_dqt.table);
    write_struct(ofs, luminance_dqt);

    chrominance_dqt.info = 0x01; // 8-bit, table id 1
    std::copy(std::begin(CHROMINANCE_QUANT_TABLE), std::end(CHROMINANCE_QUANT_TABLE), chrominance_dqt.table);
    write_struct(ofs, chrominance_dqt);

    // SOF0 section
    JPEGSOF sof0;
    sof0.height = to_big_endian_16(static_cast<uint16_t>(image.height()));
    sof0.width = to_big_endian_16(static_cast<uint16_t>(image.width()));
    write_struct(ofs, sof0);

    // DHT section
    JPEGDHTHeader dht_header;
    JPEGDHT luminance_dc_dht;
    JPEGDHT luminance_ac_dht;
    JPEGDHT chrominance_dc_dht;
    JPEGDHT chrominance_ac_dht;

    dht_header.length = to_big_endian_16(
        sizeof(luminance_dc_dht) + sizeof(LUMINANCE_DC_BITS) + sizeof(LUMINANCE_DC_VAL) +
        sizeof(luminance_ac_dht) + sizeof(LUMINANCE_AC_BITS) + sizeof(LUMINANCE_AC_VAL) +
        sizeof(chrominance_dc_dht) + sizeof(CHROMINANCE_DC_BITS) + sizeof(CHROMINANCE_DC_VAL) +
        sizeof(chrominance_ac_dht) + sizeof(CHROMINANCE_AC_BITS) + sizeof(CHROMINANCE_AC_VAL) + 2 // including 2 bytes for length field
    );
    write_struct(ofs, dht_header);

    luminance_dc_dht.info = 0x00; // DC, table id 0
    write_struct(ofs, luminance_dc_dht);
    write_struct(ofs, LUMINANCE_DC_BITS);
    write_struct(ofs, LUMINANCE_DC_VAL);

    luminance_ac_dht.info = 0x10; // AC, table id 0
    write_struct(ofs, luminance_ac_dht);
    write_struct(ofs, LUMINANCE_AC_BITS);
    write_struct(ofs, LUMINANCE_AC_VAL);
    
    chrominance_dc_dht.info = 0x01; // DC, table id 1
    write_struct(ofs, chrominance_dc_dht);
    write_struct(ofs, CHROMINANCE_DC_BITS);
    write_struct(ofs, CHROMINANCE_DC_VAL);

    chrominance_ac_dht.info = 0x11; // AC, table id 1
    write_struct(ofs, chrominance_ac_dht);
    write_struct(ofs, CHROMINANCE_AC_BITS);
    write_struct(ofs, CHROMINANCE_AC_VAL);

    // SOS section
    JPEGSOS sos;
    write_struct(ofs, sos);

    // data section

    // 1. pad image to multiple of 16x16 for 4:2:0 subsampling
    const auto padded_image = image.pad(16, 16);
    const int width = padded_image.width();
    const int height = padded_image.height();

    // 2. foreach 16x16 MCU, process
    BitWriter bit_writer(ofs);
    int16_t prev_dc_y = 0;
    int16_t prev_dc_cb = 0;
    int16_t prev_dc_cr = 0;
    
    for (int my = 0; my < height; my += 16) {
        for (int mx = 0; mx < width; mx += 16) {
            // each 16x16 MCU consists of 4 8x8 blocks
            auto mcu = padded_image
                .clip(mx, my, 16, 16)
                .convert<YCbCr>();
            auto blocks = mcu.split(8, 8);  
            auto downsampled_mcu = mcu.downsample(2, 2); // for Cb and Cr

            // in 4:2:0, each MCU has 4 Y blocks, 1 Cb block, 1 Cr block
            // 1. Process 4 Y 8x8 blocks
           for (const auto& block : blocks) {
                auto y_block = std::array<double, 64>{};
                std::copy_n(block.component<double>(0).data(), 64, y_block.data());

                prev_dc_y = write_block(
                    bit_writer,
                    y_block,
                    LUMINANCE_QUANT_TABLE,
                    prev_dc_y,
                    LUMINANCE_DC_HUFFMAN_TABLE,
                    LUMINANCE_AC_HUFFMAN_TABLE
                );
            }

            // 2. Process 1 Cb 8x8 block
            auto cb_block = std::array<double, 64>{};
            std::copy_n(downsampled_mcu.component<double>(1).data(), 64, cb_block.data());

            prev_dc_cb = write_block(
                bit_writer,
                cb_block, // use average block for chrominance
                CHROMINANCE_QUANT_TABLE,
                prev_dc_cb,
                CHROMINANCE_DC_HUFFMAN_TABLE,
                CHROMINANCE_AC_HUFFMAN_TABLE
            );
            
            // process cr_block
            auto cr_block = std::array<double, 64>{};
            std::copy_n(downsampled_mcu.component<double>(2).data(), 64, cr_block.data());

            prev_dc_cr = write_block(
                bit_writer,
                cr_block, // use average block for chrominance
                CHROMINANCE_QUANT_TABLE,
                prev_dc_cr,
                CHROMINANCE_DC_HUFFMAN_TABLE,
                CHROMINANCE_AC_HUFFMAN_TABLE
            );
        }
    }

    bit_writer.flush();
    
    // EOI section
    JPEGEOI eoi;
    write_struct(ofs, eoi);

    return true;
}

int16_t JPEGImageCodec::write_block(
    BitWriter& bit_writer,
    const std::array<double, 64>& block,
    const std::array<uint8_t, 64>& quant_table,
    const int16_t prev_dc,
    const std::array<HuffCode, 256>& dc_huff_table,
    const std::array<HuffCode, 256>& ac_huff_table
) const {
    std::array<double, 64> fblock{}; // spatial domain block

    // 1. Convert to float and level shift
    for (int y = 0; y < 8; ++y) {
        for (int x = 0; x < 8; ++x) {
            fblock[y * 8 + x] = real_to_byte(block[y * 8 + x]) - 128.0;
        }
    }

    // 2. Apply 2D DCT: DCT_result = DCT_MATRIX * input * DCT_MATRIX^T
    const auto dct_block = matmul<8, 8, 8>(matmul<8, 8, 8>(DCT_MATRIX, fblock), I_DCT_MATRIX);

    // 3. Quantization
    std::array<int16_t, 64> quantized_block{};
    for (int i = 0; i < 64; ++i) {
        quantized_block[i] = static_cast<int16_t>(std::round(dct_block[i] / quant_table[i]));
    }

    // 4. Zigzag ordering
    std::array<int16_t, 64> zigzag_block{};
    for (int i = 0; i < 64; ++i) {
        zigzag_block[i] = quantized_block[ZIGZAG[i]];
    }

    // 5. Entropy coding (Huffman + RLE)
    // DC coefficient
    int16_t dc_diff = zigzag_block[0] - prev_dc;
    // how many bits to represent dc_diff
    uint8_t dc_size = entropy_size(dc_diff);
    const auto& dc_code = dc_huff_table[dc_size];
    bit_writer.write_bits(dc_code.code, dc_code.length);
    // represent dc_diff in dc_size bits using complement for negative numbers
    if (dc_size > 0) {
        uint16_t dc_bits = encode_entropy(dc_diff, dc_size);
        bit_writer.write_bits(dc_bits, dc_size);
    }
    
    // AC coefficients
    int zero_count = 0;
    for (int i = 1; i < 64; ++i) {
        if (zigzag_block[i] == 0) {
            zero_count++;
        } else {
            while (zero_count >= 16) {
                // ZRL
                const auto& zrl_code = ac_huff_table[0xF0];
                bit_writer.write_bits(zrl_code.code, zrl_code.length);
                zero_count -= 16;
            }
            // size of the coefficient
            int16_t ac_coeff = zigzag_block[i];
            uint8_t ac_size = entropy_size(ac_coeff);
            uint8_t run_size = (zero_count << 4) | ac_size;
            const auto& ac_code = ac_huff_table[run_size];
            bit_writer.write_bits(ac_code.code, ac_code.length);
            // represent ac_coeff in ac_size bits using complement for negative numbers
            if (ac_size > 0) {
                uint16_t ac_bits = encode_entropy(ac_coeff, ac_size);
                bit_writer.write_bits(ac_bits, ac_size);
            }
            zero_count = 0;
        }
    }

    // EOB
    if (zero_count > 0) {
        const auto& eob_code = ac_huff_table[0x00];
        bit_writer.write_bits(eob_code.code, eob_code.length);
    }

    // return previous DC for next block
    return zigzag_block[0];
}