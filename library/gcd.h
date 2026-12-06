#pragma once
// https://github.com/kura197/AlgoLibrary/blob/main/library/gcd.h

#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>

namespace internal_gcd {

inline __int128_t extended_gcd(__int128_t a, __int128_t b, __int128_t& x, __int128_t& y) {
    if (b == 0) {
        x = a < 0 ? -1 : 1;
        y = 0;
        return a < 0 ? -a : a;
    }

    const auto d = extended_gcd(b, a % b, y, x);
    y -= (a / b) * x;
    return d;
}

}  // namespace internal_gcd

// ax + by = gcd(a, b) を満たす x, y と非負の gcd を返す。O(log max(|a|, |b|))
// gcd が long long の範囲を超える場合は std::overflow_error。
inline long long extGCD(long long a, long long b, long long& x, long long& y) {
    __int128_t wide_x, wide_y;
    const auto d = internal_gcd::extended_gcd(a, b, wide_x, wide_y);
    if (d > std::numeric_limits<long long>::max()) {
        throw std::overflow_error("extGCD: gcd does not fit in long long");
    }
    x = static_cast<long long>(wide_x);
    y = static_cast<long long>(wide_y);
    return static_cast<long long>(d);
}

// a*x + b*y = c を満たす整数解のうち、最小の非負の x を返す。
// c を省略した場合は gcd(a, b)。非負解がなければ std::nullopt。
// x が long long の範囲を超える場合は std::overflow_error。
inline std::optional<long long> min_nonnegative_x(
    long long a, long long b, std::optional<long long> c = std::nullopt
) {
    __int128_t x, y;
    const auto d = internal_gcd::extended_gcd(a, b, x, y);
    const __int128_t target = c ? *c : d;
    if (d == 0) {
        if (target == 0) return 0;
        return std::nullopt;
    }
    if (target % d != 0) return std::nullopt;

    x *= target / d;
    if (b != 0) {
        // 解の x は |b| / d ごとに現れる。
        const __int128_t wide_b = b;
        const auto period = (wide_b < 0 ? -wide_b : wide_b) / d;
        x %= period;
        if (x < 0) x += period;
    }

    if (x < 0) return std::nullopt;
    if (x > std::numeric_limits<long long>::max()) {
        throw std::overflow_error("min_nonnegative_x: x does not fit in long long");
    }
    return static_cast<long long>(x);
}
