#pragma once
// https://github.com/kura197/AlgoLibrary/blob/main/library/median_set.h

#include <functional>
#include <iterator>
#include <optional>
#include <type_traits>

#include "detail/ordered_set_sum_traits.h"
#include "detail/partitioned_multiset.h"

// Compare の順序で中央値を管理する（重複可）
// insert, erase: O(log N), 中央値の取得: O(1)
template<class T, class Compare = std::less<T>>
struct MedianMultiSet : internal_ordered_set::PartitionedMultiSet<T, Compare,
                            internal_ordered_set::NumericOrderSum<T, Compare>> {
    using sum_type = internal_ordered_set::NumericOrderSum<T, Compare>;

    explicit MedianMultiSet(const Compare& compare = Compare())
        : internal_ordered_set::PartitionedMultiSet<T, Compare, sum_type>(std::nullopt, compare) {}

    // 空なら std::nullopt。要素数が偶数なら中央の2要素のうち前側
    std::optional<T> lower_median() const {
        if (this->empty()) return std::nullopt;
        return *std::prev(this->lower.end());
    }

    // 空なら std::nullopt。要素数が偶数なら中央の2要素のうち後ろ側
    std::optional<T> upper_median() const {
        if (this->empty()) return std::nullopt;
        if (this->lower.size() == this->upper.size()) return *this->upper.begin();
        return *std::prev(this->lower.end());
    }

    // 中央値からの絶対偏差の和。空なら0。数値を std::less / std::greater で並べる場合に使える。
    // 実数は long double で計算する。O(1)
    auto sum_absolute_deviations() const {
        if constexpr (std::is_void_v<sum_type>) {
            static_assert(!std::is_void_v<sum_type>, "sum_absolute_deviations requires numeric T and std::less or std::greater");
        } else {
            if (this->empty()) return sum_type{};
            const auto x = static_cast<sum_type>(*std::prev(this->lower.end()));
            const auto low = x * static_cast<sum_type>(this->lower.size()) - this->lower.sum();
            const auto high = this->upper.sum() - x * static_cast<sum_type>(this->upper.size());
            return (low < 0 ? -low : low) + (high < 0 ? -high : high);
        }
    }
};
