#pragma once

#include <functional>
#include <type_traits>

namespace internal_ordered_set {

template<class T>
using NumericSum = std::conditional_t<std::is_floating_point_v<T>, long double,
    std::conditional_t<std::is_integral_v<T> && sizeof(T) <= 8,
        std::conditional_t<(sizeof(T) <= 4), long long, __int128>, void>>;

template<class T, class Compare>
constexpr bool is_descending = std::is_same_v<Compare, std::greater<T>> ||
                               std::is_same_v<Compare, std::greater<>>;

// 数値順を前提とする集計は標準の昇順・降順で利用できる。
template<class T, class Compare>
using NumericOrderSum = std::conditional_t<
    std::is_same_v<Compare, std::less<T>> || std::is_same_v<Compare, std::less<>> ||
        is_descending<T, Compare>, NumericSum<T>, void>;

}  // namespace internal_ordered_set
