#pragma once

#include <type_traits>

namespace point_detail {

// strict C++17 でも GCC/Clang の拡張整数を認識する。
template<class T>
inline constexpr bool is_integer_v = std::is_integral_v<T>
    || std::is_same_v<T, __int128> || std::is_same_v<T, unsigned __int128>;

template<class T>
inline constexpr bool is_coordinate_v = is_integer_v<T> || std::is_floating_point_v<T>;

// 符号のある計算型を使い、整数座標の外積の負値も表せるようにする。
template<class T>
using calculation_t = std::conditional_t<is_integer_v<T>,
    std::conditional_t<(sizeof(T) <= 4), long long, __int128>, long double>;

// std::gcd の拡張整数対応は実装依存なので、整数計算型で直接計算する。
template<class T>
T gcd(T a, T b) {
    if (a < 0) a = -a;
    if (b < 0) b = -b;
    while (b != 0) {
        const T remainder = a % b;
        a = b;
        b = remainder;
    }
    return a;
}

}  // namespace point_detail
