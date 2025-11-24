#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

struct HuffCode {
    uint16_t code;   // Huffman code (up to 16 bits)
    uint8_t length;  // number of bits
};

template<size_t BitsN, size_t ValN>
static constexpr auto build_huffman_table(const uint8_t (&bits)[BitsN],
                                const uint8_t (&huffval)[ValN])
{
    std::array<HuffCode, 256> table{}; // symbol -> code,length
    uint16_t code = 0;
    size_t val_index = 0;

    // JPEG canonical Huffman code generation
    for (int len = 0; len < 16; ++len) {
        const int count = bits[len];
        for (int i = 0; i < count; ++i) {
            uint8_t symbol = huffval[val_index++];
            table[symbol] = { code, (uint8_t) (len + 1) };
            code++;
        }
        code <<= 1; // next length -> left shift
    }
    return table;
}
