#pragma once
// https://github.com/kura197/AlgoLibrary/blob/main/library/ordered_set.h

#include <cassert>
#include <functional>
#include <iterator>
#include <type_traits>

#include "detail/ordered_set_sum_traits.h"
#include "detail/partitioned_multiset.h"

// Compare の順序で固定された k 番目の要素を管理する（重複可）
// insert, erase: O(log N), kth: O(1)
template<class T, class Compare = std::less<T>>
struct OrderedSet : internal_ordered_set::PartitionedMultiSet<T, Compare,
                        internal_ordered_set::NumericSum<T>> {
    using sum_type = internal_ordered_set::NumericSum<T>;

    // k は0-indexed
    explicit OrderedSet(int k = 0, const Compare& compare = Compare())
        : internal_ordered_set::PartitionedMultiSet<T, Compare, sum_type>(k, compare) {
        assert(k >= 0);
    }

    bool has_kth() const {
        return this->size() > k();
    }

    const T& kth() const {
        assert(has_kth());
        return *std::prev(this->lower.end());
    }

    int k() const {
        return *this->kth_index;
    }

    // Compare 順の先頭 min(k + 1, size()) 個の和。数値型のみ。O(1)
    sum_type sum_through_kth() const {
        if constexpr (std::is_void_v<sum_type>) {
            static_assert(!std::is_void_v<sum_type>, "sum_through_kth requires numeric T");
        } else {
            return this->lower.sum();
        }
    }
};
