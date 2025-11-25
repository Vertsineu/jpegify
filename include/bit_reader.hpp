#pragma once

#include <cstdint>
#include <istream>

class BitReader {
public:
    BitReader(std::istream& input)
        : input_(input), buffer_(0), bit_count_(0), last_byte_(0) {}

    uint16_t read_bits(uint8_t length) {
        uint16_t result = 0;
        for (int i = 0; i < length; ++i) {
            if (bit_count_ == 0) {
                buffer_ = input_.get();
                
                // Handle byte stuffing: 0xFF 0x00 -> 0xFF (skip the 0x00)
                if (buffer_ == 0xFF) {
                    uint8_t next_byte = input_.get();
                    if (next_byte != 0x00) {
                        // This is a marker, not stuffed data - put it back
                        input_.unget();
                    }
                    // If next_byte == 0x00, we just skip it (byte stuffing)
                }
                
                bit_count_ = 8;
            }

            result <<= 1;
            result |= (buffer_ >> 7) & 1;
            buffer_ <<= 1;
            bit_count_--;
        }
        return result;
    }

    void flush() {
        bit_count_ = 0;
        buffer_ = 0;
    }

    bool eof() const {
        return input_.eof();
    }

private:
    std::istream& input_;
    uint8_t buffer_;
    uint8_t bit_count_;
    uint8_t last_byte_;
};
