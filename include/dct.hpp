#pragma once

#include "utils.hpp"
#include <array>
#include <cstddef>
#include <numbers>

template<size_t N>
static constexpr std::array<double, N * N> make_dct_matrix() {
    std::array<double, N * N> C{};

    constexpr double PI = std::numbers::pi;
    const double scale0 = csqrt(1.0 / double(N));
    const double scale = csqrt(2.0 / double(N));

    for (std::size_t k = 0; k < N; ++k) {
        for (std::size_t n = 0; n < N; ++n) {
            double v = 0;
            if (k == 0) {
                v = scale0;
            } else {
                v = scale * ccos(PI * (2.0 * double(n) + 1.0) * double(k) / (2.0 * double(N)));
            }
            C[k * N + n] = v;
        }
    }
    return C;
}
