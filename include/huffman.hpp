#pragma once

#include "bit_reader.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>

struct HuffCode {
    uint16_t code;   // Huffman code (up to 16 bits)
    uint8_t length;  // number of bits
};

struct HuffNode {
    uint8_t symbol;      // symbol value
    std::unique_ptr<HuffNode> children[2]; // left(0) and right(1) children

    bool is_leaf() const {
        return !children[0] && !children[1];
    }
};

template<size_t BitsN, size_t ValN>
static constexpr auto build_huffman_table(const uint8_t (&bits)[BitsN],
                                const uint8_t (&vals)[ValN])
{
    std::array<HuffCode, 256> table{}; // symbol -> code,length
    uint16_t code = 0;
    size_t val_index = 0;

    // JPEG canonical Huffman code generation
    for (int len = 0; len < 16; ++len) {
        const int count = bits[len];
        for (int i = 0; i < count; ++i) {
            uint8_t symbol = vals[val_index++];
            table[symbol] = { code, (uint8_t) (len + 1) };
            code++;
        }
        code <<= 1; // next length -> left shift
    }
    return table;
}

static std::unique_ptr<HuffNode> build_huffman_tree(const uint8_t* bits, 
                                                    size_t bits_n, 
                                                    const uint8_t* vals, 
                                                    size_t val_n) 
{
    auto root = std::make_unique<HuffNode>();
    uint16_t code = 0;
    size_t val_index = 0;

    // JPEG canonical Huffman code generation
    for (int len = 0; len < 16; ++len) {
        const int count = bits[len];
        for (int i = 0; i < count; ++i) {
            uint8_t symbol = vals[val_index++];
            // Insert into tree
            HuffNode* current = root.get();
            for (int bit_pos = len; bit_pos >= 0; --bit_pos) {
                uint8_t bit = (code >> bit_pos) & 1;
                if (!current->children[bit]) {
                    current->children[bit] = std::make_unique<HuffNode>();
                }
                current = current->children[bit].get();
            }
            current->symbol = symbol;
            code++;
        }
        code <<= 1; // next length -> left shift
    }
    return root;
}

// Decode a Huffman symbol from bit stream
static uint8_t huffman_decode(BitReader& bit_reader, const std::unique_ptr<HuffNode>& root) {
    HuffNode* current = root.get();
    
    while (!current->is_leaf()) {
        uint8_t bit = bit_reader.read_bits(1);
        current = current->children[bit].get();
        
        if (!current) {
            // Invalid Huffman code
            return 0;
        }
    }
    
    return current->symbol;
}
