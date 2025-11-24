#pragma once

#include <cstdint>
#include <ostream>

class BitWriter {
public:
    BitWriter(std::ostream& output)
        : output_(output), buffer_(0), bit_count_(0) {}

    void write_bits(uint16_t bits, uint8_t length) {
        for (int i = length - 1; i >= 0; --i) {
            buffer_ <<= 1;
            buffer_ |= (bits >> i) & 1;
            bit_count_++;

            if (bit_count_ == 8) {
                output_.put(buffer_);
                if (buffer_ == 0xFF) {
                    output_.put(0x00); // byte stuffing
                }
                buffer_ = 0;
                bit_count_ = 0;
            }
        }
    };

    void flush() {
        if (bit_count_ > 0) {
            buffer_ <<= (8 - bit_count_);
            output_.put(buffer_);
            if (buffer_ == 0xFF) {
                output_.put(0x00); // byte stuffing
            }
            buffer_ = 0;
            bit_count_ = 0;
        }
    }

private:
    std::ostream& output_;
    uint8_t buffer_;
    uint8_t bit_count_;
};
