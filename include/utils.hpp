#pragma once

#include <cmath>
#include <cstdint>
#include <fstream>
#include <limits>
#include <numbers>

// Byte order conversion functions
// Convert 16-bit value to big-endian
static constexpr uint16_t to_big_endian_16(uint16_t value) {
    #if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        return (value >> 8) | (value << 8);
    #else
        return value;
    #endif
}

// Convert 32-bit value to big-endian
static constexpr uint32_t to_big_endian_32(uint32_t value) {
    #if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        return ((value & 0xFF000000) >> 24) |
               ((value & 0x00FF0000) >> 8)  |
               ((value & 0x0000FF00) << 8)  |
               ((value & 0x000000FF) << 24);
    #else
        return value;
    #endif
}

// Convert from big-endian to host byte order
static constexpr uint16_t from_big_endian_16(uint16_t value) {
    return to_big_endian_16(value); // Same operation for conversion
}

static constexpr uint32_t from_big_endian_32(uint32_t value) {
    return to_big_endian_32(value); // Same operation for conversion
}

// Constexpr sqrt using Newton-Raphson method
static constexpr double csqrt(double x, double curr, double prev) {
    return curr == prev ? curr : csqrt(x, 0.5 * (curr + x / curr), curr);
}

static constexpr double csqrt(double x) {
    return x >= 0 && x < std::numeric_limits<double>::infinity()
        ? csqrt(x, x, 0)
        : std::numeric_limits<double>::quiet_NaN();
}

// Constexpr cos using Taylor series
static constexpr double ccos(double x) {
    // Normalize to [-PI, PI]
    constexpr double PI = std::numbers::pi;
    while (x > PI) x -= 2 * PI;
    while (x < -PI) x += 2 * PI;
    
    // Taylor series: cos(x) = 1 - x^2/2! + x^4/4! - x^6/6! + ...
    double result = 1.0;
    double term = 1.0;
    for (int n = 1; n <= 20; ++n) {
        term *= -x * x / ((2 * n - 1) * (2 * n));
        result += term;
    }
    return result;
}

// Helper to read a struct from a binary file
template <typename T>
static bool read_struct(std::ifstream& ifs, T& s) {
    ifs.read(reinterpret_cast<char*>(&s), sizeof(T));
    return static_cast<bool>(ifs);
}

// Helper to write a struct to a binary file
template <typename T>
static void write_struct(std::ofstream& ofs, const T& s) {
    ofs.write(reinterpret_cast<const char*>(&s), sizeof(T));
}

// calculate the number of bits needed to represent a value
static constexpr uint8_t entropy_size(int16_t value) {
    if (value == 0) {
        return 0;
    } else {    
        return static_cast<uint8_t>(std::floor(std::log2(std::abs(value))) + 1);
    }
}

// encode a number to entropy representation with given bit width
static constexpr uint16_t encode_entropy(int16_t value, uint8_t bits) {
    if (value >= 0) {
        return static_cast<uint16_t>(value);
    } else {
        return static_cast<uint16_t>((1U << bits) - 1 + value);
    }
}

// decode a number from entropy representation with given bit width
static constexpr int16_t decode_entropy(uint16_t value, uint8_t bits) {
    if (value >= (1U << (bits - 1))) {
        return static_cast<int16_t>(value);
    } else {
        return static_cast<int16_t>(value - (1U << bits) + 1);
    }
}

// transpose a matrix
template <size_t W, size_t H>
static constexpr auto transpose(const std::array<double, W * H>& matrix) {
    std::array<double, W * H> transposed{};
    for (size_t y = 0; y < H; ++y) {
        for (size_t x = 0; x < W; ++x) {
            transposed[x * H + y] = matrix[y * W + x];
        }
    }
    return transposed;
}

// multiply two matrices
template <size_t M, size_t N, size_t P>
static constexpr auto matmul(const std::array<double, M * N>& a,
                                        const std::array<double, N * P>& b) {
    std::array<double, M * P> result{};
    for (size_t i = 0; i < M; ++i) {
        for (size_t j = 0; j < P; ++j) {
            double sum = 0.0;
            for (size_t k = 0; k < N; ++k) {
                sum += a[i * N + k] * b[k * P + j];
            }
            result[i * P + j] = sum;
        }
    }
    return result;
}
