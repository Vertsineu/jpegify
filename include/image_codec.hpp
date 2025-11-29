#pragma once

#include "bit_reader.hpp"
#include "bit_writer.hpp"
#include "color.hpp"
#include "dct.hpp"
#include "huffman.hpp"
#include "image.hpp"
#include "utils.hpp"
#include <array>
#include <cstdint>
#include <string>

class ImageCodec {
public:
    virtual ~ImageCodec() = default;
    virtual bool load(const std::string& file, Image<RGB>& image) const = 0;
    virtual bool save(const Image<RGB>& image, const std::string& file) const = 0;
};

class BMPImageCodec : public ImageCodec {
public:
    bool load(const std::string& file, Image<RGB>& image) const override;
    bool save(const Image<RGB>& image, const std::string& file) const override;
private:
    #pragma pack(push, 1)
    struct BMPFileHeader {
        uint16_t file_type{0x4D42}; // "BM"
        uint32_t file_size{0};
        uint16_t reserved1{0};
        uint16_t reserved2{0};
        uint32_t offset_data{0};
    };

    struct BMPInfoHeader {
        // to be filled
        uint32_t size{0}; // size of this header
        int32_t width{0};
        int32_t height{0};
        uint16_t planes{1}; // must be 1
        uint16_t bit_count{24}; // 24: RGB, 32: RGBA
        uint32_t compression{0}; // 0 = uncompressed
        uint32_t size_image{0};
        int32_t x_pixels_per_meter{0};
        int32_t y_pixels_per_meter{0};
        uint32_t colors_used{0}; // 0 = all colors
        uint32_t colors_important{0}; // 0 = all important colors
    };
    #pragma pack(pop)
};

class JPEGImageCodec : public ImageCodec {
public:
    bool load(const std::string& file, Image<RGB>& image) const override;
    bool save(const Image<RGB>& image, const std::string& file) const override;
private:
    // DCT cosine matrix for 8x8 blocks
    static constexpr auto DCT_MATRIX = make_dct_matrix<8>();
    static constexpr auto I_DCT_MATRIX = transpose<8, 8>(DCT_MATRIX);

    // Quantization tables scaling factors
    static const uint8_t g_scale_dc = 1;
    static const uint8_t g_scale_ac = 1;
    
    // DQT for luminance
    static constexpr std::array<uint8_t, 64> LUMINANCE_QUANT_TABLE = [] () {
        std::array<uint8_t, 64> table{
            2, 2, 2, 2, 3, 3, 4, 5,
            2, 2, 2, 3, 3, 4, 5, 6,
            2, 2, 3, 3, 4, 5, 6, 7,
            2, 3, 3, 4, 5, 6, 7, 8,
            3, 3, 4, 5, 6, 7, 8, 9,
            3, 4, 5, 6, 7, 8, 9, 10,
            4, 5, 6, 7, 8, 9, 10, 11,
            5, 6, 7, 8, 9, 10, 11, 12
        };

        for (int i = 0; i < 64; ++i) {
            table[i] = (i == 0) ? table[i] * g_scale_dc : table[i] * g_scale_ac;
        }
        return table;
    }();
    
    // DQT for chrominance
    static constexpr std::array<uint8_t, 64> CHROMINANCE_QUANT_TABLE = [] () {
        std::array<uint8_t, 64> table{
            3, 3, 3, 4, 4, 5, 6, 7,
            3, 3, 4, 4, 5, 6, 7, 8,
            3, 4, 4, 5, 6, 7, 8, 9,
            4, 4, 5, 6, 7, 8, 9, 10,
            4, 5, 6, 7, 8, 9, 10, 11,
            5, 6, 7, 8, 9, 10, 11, 12,
            6, 7, 8, 9, 10, 11, 12, 13,
            7, 8, 9, 10, 11, 12, 13, 14
        };
        
        for (int i = 0; i < 64; ++i) {
            table[i] = (i == 0) ? table[i] * g_scale_dc : table[i] * g_scale_ac;
        }
        return table;
    }();
    
    // zigzag order
    static constexpr std::array<uint8_t, 64> ZIGZAG = {
        0,  1,  8, 16,  9,  2,  3, 10,
        17, 24, 32, 25, 18, 11,  4,  5,
        12, 19, 26, 33, 40, 48, 41, 34,
        27, 20, 13,  6,  7, 14, 21, 28,
        35, 42, 49, 56, 57, 50, 43, 36,
        29, 22, 15, 23, 30, 37, 44, 51,
        58, 59, 52, 45, 38, 31, 39, 46,
        53, 60, 61, 54, 47, 55, 62, 63
    };

    // Huffman table for DC coefficients of luminance
    static constexpr uint8_t LUMINANCE_DC_BITS[16] = {
        /* 1-base */ 0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0
    };
    static constexpr uint8_t LUMINANCE_DC_VAL[] = {
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11
    };
    static constexpr auto LUMINANCE_DC_HUFFMAN_TABLE = build_huffman_table(LUMINANCE_DC_BITS, LUMINANCE_DC_VAL);

    // Huffman table for DC coefficients of chrominance
    static constexpr uint8_t CHROMINANCE_DC_BITS[16] = {
        /* 1-base */ 0, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0
    };
    static constexpr uint8_t CHROMINANCE_DC_VAL[] = {
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11
    };
    static constexpr auto CHROMINANCE_DC_HUFFMAN_TABLE = build_huffman_table(CHROMINANCE_DC_BITS, CHROMINANCE_DC_VAL);

    // Huffman table for AC coefficients of luminance
    static constexpr uint8_t LUMINANCE_AC_BITS[16] = {
        /* 1-base */ 0, 2, 1, 3, 3, 2, 4, 3, 5, 5, 4, 4, 0, 0, 1, 0x7d
    };
    static constexpr uint8_t LUMINANCE_AC_VAL[] = {
        0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12,
        0x21, 0x31, 0x41, 0x06, 0x13, 0x51, 0x61, 0x07,
        0x22, 0x71, 0x14, 0x32, 0x81, 0x91, 0xa1, 0x08,
        0x23, 0x42, 0xb1, 0xc1, 0x15, 0x52, 0xd1, 0xf0,
        0x24, 0x33, 0x62, 0x72, 0x82, 0x09, 0x0a, 0x16,
        0x17, 0x18, 0x19, 0x1a, 0x25, 0x26, 0x27, 0x28,
        0x29, 0x2a, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39,
        0x3a, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49,
        0x4a, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59,
        0x5a, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69,
        0x6a, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79,
        0x7a, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89,
        0x8a, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98,
        0x99, 0x9a, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7,
        0xa8, 0xa9, 0xaa, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6,
        0xb7, 0xb8, 0xb9, 0xba, 0xc2, 0xc3, 0xc4, 0xc5,
        0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xd2, 0xd3, 0xd4,
        0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xe1, 0xe2,
        0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea,
        0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8,
        0xf9, 0xfa
    };
    static constexpr auto LUMINANCE_AC_HUFFMAN_TABLE = build_huffman_table(LUMINANCE_AC_BITS, LUMINANCE_AC_VAL);

    // Huffman table for AC coefficients of chrominance
    static constexpr uint8_t CHROMINANCE_AC_BITS[16] = {
        /* 1-base */ 0, 2, 1, 2, 4, 4, 3, 4, 7, 5, 4, 4, 0, 1, 2, 0x77
    };
    static constexpr uint8_t CHROMINANCE_AC_VAL[] = {
        0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21,
        0x31, 0x06, 0x12, 0x41, 0x51, 0x07, 0x61, 0x71,
        0x13, 0x22, 0x32, 0x81, 0x08, 0x14, 0x42, 0x91,
        0xa1, 0xb1, 0xc1, 0x09, 0x23, 0x33, 0x52, 0xf0,
        0x15, 0x62, 0x72, 0xd1, 0x0a, 0x16, 0x24, 0x34,
        0xe1, 0x25, 0xf1, 0x17, 0x18, 0x19, 0x1a, 0x26,
        0x27, 0x28, 0x29, 0x2a, 0x35, 0x36, 0x37, 0x38,
        0x39, 0x3a, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48,
        0x49, 0x4a, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58,
        0x59, 0x5a, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68,
        0x69, 0x6a, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78,
        0x79, 0x7a, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87,
        0x88, 0x89, 0x8a, 0x92, 0x93, 0x94, 0x95, 0x96,
        0x97, 0x98, 0x99, 0x9a, 0xa2, 0xa3, 0xa4, 0xa5,
        0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xb2, 0xb3, 0xb4,
        0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba, 0xc2, 0xc3,
        0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xd2,
        0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda,
        0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9,
        0xea, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8,
        0xf9, 0xfa
    };
    static constexpr auto CHROMINANCE_AC_HUFFMAN_TABLE = build_huffman_table(CHROMINANCE_AC_BITS, CHROMINANCE_AC_VAL);

    static constexpr uint8_t LUMINANCE_QTABLE_ID = 0;
    static constexpr uint8_t CHROMINANCE_QTABLE_ID = 1;
    
    #pragma pack(push, 1)
    // WARNING: JPEG uses big-endian byte order for all multi-byte values!
    // These structures assume values will be converted to big-endian before writing.
    // On little-endian systems (x86/x64), you must use htons() or manual conversion.

    struct JPEGSOI {
        uint16_t marker{to_big_endian_16(0xFFD8)}; // SOI
    };
    
    struct JPEGAPP {
        uint16_t marker{to_big_endian_16(0xFFE0)}; // APP0
        uint16_t length{to_big_endian_16(0x0010)}; // length of APP0 = 16 bytes
        char identifier[5] = {'J', 'F', 'I', 'F', '\0' };
        uint8_t version_major{1}; uint8_t version_minor{1}; // 1.01
        uint8_t density_units{1}; // dpi
        uint16_t x_density{to_big_endian_16(72)}; // 72 dpi in x
        uint16_t y_density{to_big_endian_16(72)}; // 72 dpi in y
        uint8_t thumbnail_width{0}; // no thumbnail
        uint8_t thumbnail_height{0}; // no thumbnail
    };

    struct JPEGDQTHeader {
        uint16_t marker{to_big_endian_16(0xFFDB)}; // DQT

        // to be filled
        uint16_t length{0}; // length of DQT
    };

    struct JPEGDQT {
        uint8_t info{0}; // high 4 bits: precision (0 means 8-bit),
                         // low 4 bits: table id (usually 0 for luminance, 1 for chrominance)
        uint8_t table[64]{0}; // DQT (NOT in zigzag order, just normal row-major)
    };

    struct JPEGSOFHeader {
        uint16_t marker{to_big_endian_16(0xFFC0)}; // SOF0
        uint16_t length{to_big_endian_16(0x0011)}; // length of SOF0 = 17 bytes
        uint8_t precision{8}; // sample precision (8 bits)

        // to be filled
        uint16_t height{0}; // image height
        uint16_t width{0}; // image width

        uint8_t components{3}; // number of components (3 for YCbCr)
    };

    struct JPEGSOF {
        // define every component
        // to be filled
        uint8_t component_id{1};
        uint8_t component_sampling{0}; // H and V sampling factors
        uint8_t component_qtable{0}; // quantization table id
    };

    struct JPEGDHTHeader {
        uint16_t marker{to_big_endian_16(0xFFC4)}; // DHT

        // to be filled
        uint16_t length{0}; // length of DHT
    };

    struct JPEGDHT {
        // to be filled
        uint8_t info{0}; // high 4 bits: table class (DC = 0, AC = 1),
                        // low 4 bits: table id
        // uint8_t counts[16]{0}; // number of codes for each length (1 to 16)
        // uint8_t symbols[]; // length of symbols is sum of counts
    };

    struct JPEGSOSHeader {
        uint16_t marker{to_big_endian_16(0xFFDA)}; // SOS

        // to be filled
        uint16_t length{0}; // length of SOS

        uint8_t components{3}; // number of components
    };

    struct JPEGSOS {
        uint8_t component_id{1};
        uint8_t component_huffman{0x00}; // high 4 bits: DC table id, low 4 bits: AC table id
    };

    struct JPEGSOSFooter {
        uint8_t spectral_start{0}; // spectral selection start
        uint8_t spectral_end{63}; // spectral selection end
        uint8_t successive_approximation{0}; // successive approximation
    };
    
    struct JPEGEOI {
        uint16_t marker{to_big_endian_16(0xFFD9)}; // EOI
    };
    #pragma pack(pop)

    struct ComponentInfo {
        uint8_t dqt_id;
        uint8_t dc_dht_id;
        uint8_t ac_dht_id;
        uint8_t h_sampling;
        uint8_t v_sampling;
    };

    int16_t read_block(
        BitReader& bit_reader,
        ComponentView<YCbCr, double>& block,
        const std::array<uint8_t, 64>& quant_table,
        const std::unique_ptr<HuffNode>& dc_huff,
        const std::unique_ptr<HuffNode>& ac_huff,
        const int16_t prev_dc,
        uint8_t Ss,
        uint8_t Se,
        uint8_t Ah,
        uint8_t Al
    ) const;

    int16_t write_block(
        BitWriter& bit_writer,
        const std::array<double, 64>& block,
        const std::array<uint8_t, 64>& quant_table,
        const int16_t prev_dc,
        const std::array<HuffCode, 256>& dc_huff_table,
        const std::array<HuffCode, 256>& ac_huff_table
    ) const;
};
