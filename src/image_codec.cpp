#include "image_codec.hpp"
#include "bit_writer.hpp"
#include "bit_reader.hpp"
#include "color.hpp"
#include "huffman.hpp"
#include "image.hpp"
#include "utils.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <memory>
#include <ostream>
#include <span>
#include <unordered_map>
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
    std::ifstream ifs(file, std::ios::binary);
    if (!ifs) {
        std::cerr << "Error: Cannot open file " << file << std::endl;
        return false;
    }

    // SOI section
    JPEGSOI soi;
    read_struct(ifs, soi);

    int width, height, channels;
    Image<YCbCr> padded_image;
    uint16_t marker;
    uint16_t length;
    std::array<std::array<uint8_t, 64>, 4> dqts; // max 4 quantization tables from id 0 to 3
    std::array<std::unique_ptr<HuffNode>, 4> dc_dhts; // max 4 DC Huffman tables
    std::array<std::unique_ptr<HuffNode>, 4> ac_dhts; // max 4 AC Huffman tables
    std::array<ComponentInfo, 3> components_info; // support max 3 components
    uint8_t max_h_sampling = 1, max_v_sampling = 1;
    int mcu_width, mcu_height;
    uint8_t Ss, Se, Ah, Al;
    std::array<int16_t, 3> prev_dcs = {0, 0, 0};
    while (read_struct(ifs, marker)) {
        // all section except SOI and EOI have length field
        if (!read_struct(ifs, length)) {
            // EOI section
            break;
        }
        int bytes_read = 2;
        switch (from_big_endian_16(marker)) {
            case 0xFFDB: { 
                // DQT section
                while (bytes_read < from_big_endian_16(length)) {
                    JPEGDQT dqt;
                    read_struct(ifs, dqt);
                    int id = dqt.info & 0x0F; // leave out high 4 bits (precision)
                    std::copy(std::begin(dqt.table), std::end(dqt.table), dqts[id].begin());
                    bytes_read += sizeof(JPEGDQT);
                }
                break;
            }
            case 0xFFC4: {
                // DHT section
                while (bytes_read < from_big_endian_16(length)) {
                    JPEGDHT dht;
                    read_struct(ifs, dht);
                    int cl = (dht.info >> 4) & 0x0F; // high 4 bits: table class
                    int id = dht.info & 0x0F; // low 4 bits: table id

                    // read bits
                    uint8_t counts[16] = {};
                    read_struct(ifs, counts);

                    // read vals
                    std::vector<uint8_t> symbols;
                    for (const uint8_t count: counts) {
                        for (int i = 0; i < count; ++i) {
                            uint8_t symbol;
                            read_struct(ifs, symbol);
                            symbols.push_back(symbol);
                        }
                    }

                    // construct huffman tree
                    auto huff_tree = build_huffman_tree(counts, 16, symbols.data(), symbols.size());
                    
                    if (cl == 0) {
                        dc_dhts[id] = std::move(huff_tree);
                    } else {
                        ac_dhts[id] = std::move(huff_tree);
                    }

                    bytes_read += sizeof(dht) + sizeof(counts) + static_cast<int>(symbols.size());
                }
                break;
            }
            case 0xFFC0: case 0xFFC2: {
                // SOF0/SOF2 section
                // move back 4 bytes to re-read section
                ifs.seekg(-4, ifs.cur);

                // get the basic image info
                JPEGSOFHeader sof_header;
                read_struct(ifs, sof_header);
                width = from_big_endian_16(sof_header.width);
                height = from_big_endian_16(sof_header.height);
                channels = sof_header.components;

                // usually treat as YCbCr with 3 components
                // or only Y component for grayscale images
                for (int i = 0; i < sof_header.components; ++i) {
                    JPEGSOF sof;
                    read_struct(ifs, sof);
                    if (i >= 3) continue; // leave out extra components
                    auto& comp_info = components_info[i];
                    comp_info.dqt_id = sof.component_qtable;
                    comp_info.h_sampling = (sof.component_sampling >> 4) & 0x0F;
                    comp_info.v_sampling = sof.component_sampling & 0x0F;

                    max_h_sampling = std::max(max_h_sampling, comp_info.h_sampling);
                    max_v_sampling = std::max(max_v_sampling, comp_info.v_sampling);
                }

                mcu_width = 8 * max_h_sampling;
                mcu_height = 8 * max_v_sampling;
                padded_image = Image<YCbCr>(width, height, channels)
                    .pad(mcu_width, mcu_height);   

                break;
            }
            case 0xFFDA: {
                // SOS section
                // move back 4 bytes to re-read section
                ifs.seekg(-4, ifs.cur);

                JPEGSOSHeader sos_header;
                read_struct(ifs, sos_header);

                for (int i = 0; i < std::min(static_cast<int>(sos_header.components), 3); ++i) {
                    JPEGSOS sos;
                    read_struct(ifs, sos);
                    auto& comp_info = components_info[sos.component_id - 1];
                    comp_info.dc_dht_id = (sos.component_huffman >> 4) & 0x0F;
                    comp_info.ac_dht_id = sos.component_huffman & 0x0F;
                }

                JPEGSOSFooter sos_footer;
                read_struct(ifs, sos_footer);
                Ss = sos_footer.spectral_start;
                Se = sos_footer.spectral_end;
                Ah = (sos_footer.successive_approximation >> 4) & 0x0F;
                Al = sos_footer.successive_approximation & 0x0F;

                // data section
                BitReader bit_reader(ifs);

                for (int my = 0; my < height; my += mcu_height) {
                    for (int mx = 0; mx < width; mx += mcu_width) {
                        auto mcu_view = padded_image
                            .view(mx, my, mcu_width, mcu_height);

                        for (int ci = 0; ci < components_info.size(); ++ci) {
                            const auto& comp_info = components_info[ci];
                            const auto h_samp = comp_info.h_sampling;
                            const auto v_samp = comp_info.v_sampling;
                            const auto& quant_table = dqts[comp_info.dqt_id];
                            const auto& dc_huff = dc_dhts[comp_info.dc_dht_id];
                            const auto& ac_huff = ac_dhts[comp_info.ac_dht_id];
                            auto& prev_dc = prev_dcs[ci];

                            // downsample mcu to fit the component's sampling rate
                            auto downsampled_mcu = Image(mcu_view)
                                .downsample(max_h_sampling / h_samp, max_v_sampling / v_samp);

                            for (int by = 0; by < v_samp; ++by) {
                                for (int bx = 0; bx < h_samp; ++bx) {
                                    auto view = downsampled_mcu
                                        .view(bx * 8, by * 8, 8, 8)
                                        .component<double>(ci);

                                    prev_dc = read_block(bit_reader, view, quant_table, dc_huff, ac_huff, prev_dc, Ss, Se, Ah, Al);
                                }
                            }

                            // upsample back to original mcu size
                            auto upsampled_mcu = downsampled_mcu
                                .upsample(max_h_sampling / h_samp, max_v_sampling / v_samp);

                            mcu_view.component<double>(ci) = upsampled_mcu.view().component<double>(ci);
                        }
                    }
                }

                bit_reader.flush();

                break;
            }
            default: {
                // default leave out other sections
                ifs.seekg(from_big_endian_16(length) - 2, ifs.cur);
                break;
            }
        }
    }

    // clip the padded area
    image = padded_image.clip(0, 0, width, height).convert<RGB>();

    return true;
}

int16_t JPEGImageCodec::read_block(
    BitReader& bit_reader,
    ComponentView<YCbCr, double>& block,
    const std::array<uint8_t, 64>& quant_table,
    const std::unique_ptr<HuffNode>& dc_huff,
    const std::unique_ptr<HuffNode>& ac_huff,
    int16_t prev_dc,
    uint8_t Ss, uint8_t Se,
    uint8_t Ah, uint8_t Al
) const {
    // 1. we need to recompute zigzag block for later use
    std::array<double, 64> fblock{}; // spatial domain block
    std::array<int16_t, 64> quantized_block{};
    std::array<int16_t, 64> zigzag_block{};

    for (int y = 0; y < 8; ++y) {
        for (int x = 0; x < 8; ++x) {
            fblock[y * 8 + x] = real_to_byte(block[y * 8 + x]) - 128.0;
        }
    }

    auto dct_block = matmul<8, 8, 8>(matmul<8, 8, 8>(DCT_MATRIX, fblock), I_DCT_MATRIX);

    for (int i = 0; i < 64; ++i) {
        quantized_block[i] = static_cast<int16_t>(std::round(dct_block[i] / quant_table[i]));
    }

    for (int i = 0; i < 64; ++i) {
        zigzag_block[i] = quantized_block[ZIGZAG[i]];
    }

    // Progressive JPEG: only decode specific frequency range
    // Baseline JPEG: Ss=0, Se=63 (all coefficients)

    // DC coefficient decoding
    if (Ss == 0) {
        // Read Huffman-encoded DC size
        uint8_t dc_size = huffman_decode(bit_reader, dc_huff);

        // Read DC difference value
        int16_t dc_diff = 0;
        if (dc_size > 0) {
            uint16_t dc_bits = bit_reader.read_bits(dc_size);
            dc_diff = decode_entropy(dc_bits, dc_size);
        }

        // Calculate actual DC value
        int16_t dc_value = prev_dc + dc_diff;

        // Successive approximation for progressive JPEG
        if (Ah == 0) {
            zigzag_block[0] = dc_value << Al;
        } else {
            // Refine DC coefficient
            int16_t bit = bit_reader.read_bits(1);
            zigzag_block[0] = prev_dc + (bit << Al);
        }
        
        prev_dc = dc_value;
    }
    
    // AC coefficients decoding
    int k = std::max(static_cast<int>(Ss), 1);
    while (k <= Se) {
        // Read Huffman-encoded symbol (run/size)
        uint8_t symbol = huffman_decode(bit_reader, ac_huff);
        
        uint8_t run = (symbol >> 4) & 0x0F;  // High 4 bits: zero run length
        uint8_t size = symbol & 0x0F;         // Low 4 bits: coefficient size
        
        if (size == 0) {
            if (run == 0) {
                // EOB (End of Block)
                break;
            } else if (run == 15) {
                // ZRL (Zero Run Length): skip 16 zeros
                k += 16;
                continue;
            }
        }

        // Skip 'run' zeros
        k += run;
        
        if (k > Se) break;
        
        // Read AC coefficient value
        uint16_t ac_bits = bit_reader.read_bits(size);
        int16_t ac_coeff = decode_entropy(ac_bits, size);

        // Successive approximation for progressive JPEG
        if (Ah == 0) {
            zigzag_block[k] = ac_coeff << Al;
        } else {
            // Refine AC coefficient
            int16_t bit = bit_reader.read_bits(1);
            if (zigzag_block[k] >= 0) {
                zigzag_block[k] += 1 << Al;
            } else {
                zigzag_block[k] -= 1 << Al;
            }
        }
        
        k++;
    }

    // Inverse zigzag ordering
    for (int i = 0; i < 64; ++i) {
        quantized_block[ZIGZAG[i]] = zigzag_block[i];
    }

    // Dequantization
    for (int i = 0; i < 64; ++i) {
        dct_block[i] = static_cast<double>(quantized_block[i]) * quant_table[i];
    }

    // Apply 2D IDCT: IDCT_result = DCT_MATRIX^T * input * DCT_MATRIX
    const auto spatial_block = matmul<8, 8, 8>(matmul<8, 8, 8>(I_DCT_MATRIX, dct_block), DCT_MATRIX);
    
    // Level shift and convert back to [0, 1]
    for (int y = 0; y < 8; ++y) {
        for (int x = 0; x < 8; ++x) {
            double value = spatial_block[y * 8 + x];
            if (Ss == 0) {
                value += 128.0;
            }
            block.at(x, y) += byte_to_real(static_cast<uint8_t>(std::clamp(value, 0.0, 255.0)));
        }
    }
    
    return prev_dc;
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
    JPEGSOFHeader sof0_header;
    JPEGSOF sof0_y, sof0_cb, sof0_cr;

    sof0_header.height = to_big_endian_16(static_cast<uint16_t>(image.height()));
    sof0_header.width = to_big_endian_16(static_cast<uint16_t>(image.width()));
    write_struct(ofs, sof0_header);

    sof0_y.component_id = 1; // Y
    sof0_y.component_sampling = 0x22; // H=2, V=2
    sof0_y.component_qtable = LUMINANCE_QTABLE_ID; // quantization table id 0
    write_struct(ofs, sof0_y);

    sof0_cb.component_id = 2; // Cb
    sof0_cb.component_sampling = 0x11; // H=1, V=1
    sof0_cb.component_qtable = CHROMINANCE_QTABLE_ID; // quantization table id 1
    write_struct(ofs, sof0_cb);

    sof0_cr.component_id = 3; // Cr
    sof0_cr.component_sampling = 0x11; // H=1, V=1
    sof0_cr.component_qtable = CHROMINANCE_QTABLE_ID; // quantization table id 1
    write_struct(ofs, sof0_cr);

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
    JPEGSOSHeader sos_header;
    JPEGSOS sos_y, sos_cb, sos_cr;
    JPEGSOSFooter sos_footer;

    sos_header.length = to_big_endian_16(
        sizeof(sos_y) + sizeof(sos_cb) + sizeof(sos_cr) + sizeof(sos_footer) + 3 // including 2 bytes for length field and 1 byte for components field
    );
    write_struct(ofs, sos_header);

    sos_y.component_id = 1; // Y
    sos_y.component_huffman = 0x00; // DC table id 0, AC table id 0
    write_struct(ofs, sos_y);

    sos_cb.component_id = 2; // Cb
    sos_cb.component_huffman = 0x11; // DC table id 1, AC table id 1
    write_struct(ofs, sos_cb);

    sos_cr.component_id = 3; // Cr
    sos_cr.component_huffman = 0x11; // DC table id 1,
    write_struct(ofs, sos_cr);

    write_struct(ofs, sos_footer);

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
                std::copy_n(
                    block.view()
                        .component<double>(0)
                        .cbegin(), 
                    64, 
                    y_block.data()
                );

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
            std::copy_n(
                downsampled_mcu.view()
                    .component<double>(1)
                    .cbegin(), 
                64, 
                cb_block.data()
            );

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
            std::copy_n(
                downsampled_mcu.view()
                    .component<double>(2)
                    .cbegin(), 
                64, 
                cr_block.data()
            );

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