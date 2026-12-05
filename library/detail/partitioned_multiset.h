#pragma once

#include <cassert>
#include <iterator>
#include <optional>
#include <set>
#include <type_traits>
#include <utility>

namespace internal_ordered_set {

template<class T, class Compare, class Sum>
class MultiSetWithSum : private std::multiset<T, Compare> {
    using Base = std::multiset<T, Compare>;
    using typename Base::const_iterator;

public:
    using Base::begin;
    using Base::count;
    using Base::empty;
    using Base::end;
    using Base::find;
    using Base::key_comp;
    using Base::lower_bound;
    using Base::size;
    using Base::upper_bound;

    explicit MultiSetWithSum(const Compare& compare) : Base(compare) {}
    MultiSetWithSum(const MultiSetWithSum&) = default;
    MultiSetWithSum& operator=(const MultiSetWithSum&) = default;

    MultiSetWithSum(MultiSetWithSum&& other)
        : Base(std::move(other)), sum_(other.sum_) {
        other.clear();
    }

    MultiSetWithSum& operator=(MultiSetWithSum&& other) {
        if (this != &other) {
            Base::operator=(std::move(other));
            sum_ = other.sum_;
            other.clear();
        }
        return *this;
    }

    void insert(const T& value) {
        Base::insert(value);
        sum_ += static_cast<Sum>(value);
    }

    void erase(const_iterator it) {
        sum_ -= static_cast<Sum>(*it);
        Base::erase(it);
        if (Base::empty()) sum_ = Sum{};
    }

    typename Base::size_type erase(const T& value) {
        const auto [first, last] = Base::equal_range(value);
        typename Base::size_type removed = 0;
        for (auto it = first; it != last; ++it) {
            sum_ -= static_cast<Sum>(*it);
            ++removed;
        }
        Base::erase(first, last);
        if (Base::empty()) sum_ = Sum{};
        return removed;
    }

    void clear() {
        Base::clear();
        sum_ = Sum{};
    }

    Sum sum() const { return sum_; }

private:
    Sum sum_{};
};

// Compare の順序で、lower に先頭の要素を、upper に残りを保持する
// lower のサイズは固定順位 k があれば min(k + 1, size())、なければ ceil(size() / 2)
template<class T, class Compare, class Sum = void>
struct PartitionedMultiSet {
    void insert(const T& value) {
        if (upper.empty() || !upper.key_comp()(*upper.begin(), value)) {
            lower.insert(value);
        } else {
            upper.insert(value);
        }
        rebalance();
    }

    // value を1つ削除する。存在しなければ false
    bool erase(const T& value) {
        typename std::multiset<T, Compare>::iterator it = lower.find(value);
        if (it != lower.end()) {
            lower.erase(it);
            rebalance();
            return true;
        }

        it = upper.find(value);
        if (it == upper.end()) return false;
        upper.erase(it);
        rebalance();
        return true;
    }

    // value を全て削除し、削除した個数を返す
    int erase_all(const T& value) {
        const T key = value;
        int erased = (int)lower.erase(key);
        erased += (int)upper.erase(key);
        rebalance();
        return erased;
    }

    bool contains(const T& value) const {
        return lower.find(value) != lower.end() || upper.find(value) != upper.end();
    }

    // 計算量: O(log N + count(value))
    int count(const T& value) const {
        return (int)lower.count(value) + (int)upper.count(value);
    }

    // Compare の順序で value の直前・直後の値。同値を除き、なければ std::nullopt。O(log N)
    std::optional<T> predecessor(const T& value) const {
        auto it = upper.lower_bound(value);
        if (it != upper.begin()) return *std::prev(it);
        it = lower.lower_bound(value);
        if (it != lower.begin()) return *std::prev(it);
        return std::nullopt;
    }

    std::optional<T> successor(const T& value) const {
        auto it = lower.upper_bound(value);
        if (it != lower.end()) return *it;
        it = upper.upper_bound(value);
        if (it != upper.end()) return *it;
        return std::nullopt;
    }

    // Compare の順序で最初・最後の要素: O(1)
    const T& min_element() const {
        assert(!empty());
        return *lower.begin();
    }

    const T& max_element() const {
        assert(!empty());
        if (!upper.empty()) return *std::prev(upper.end());
        return *std::prev(lower.end());
    }

    int size() const {
        return (int)lower.size() + (int)upper.size();
    }

    bool empty() const {
        return lower.empty() && upper.empty();
    }

    void clear() {
        lower.clear();
        upper.clear();
    }

protected:
    PartitionedMultiSet(std::optional<int> kth_index, const Compare& compare)
        : lower(compare), upper(compare), kth_index(kth_index) {}

    using MultiSet = std::conditional_t<std::is_void_v<Sum>, std::multiset<T, Compare>,
        MultiSetWithSum<T, Compare, Sum>>;
    MultiSet lower;
    MultiSet upper;
    std::optional<int> kth_index;

private:
    void rebalance() {
        int total = size();
        int target = total / 2 + total % 2;
        if (kth_index) target = total <= *kth_index ? total : *kth_index + 1;

        while ((int)lower.size() > target) {
            typename std::multiset<T, Compare>::iterator it = std::prev(lower.end());
            upper.insert(*it);
            lower.erase(it);
        }
        while ((int)lower.size() < target) {
            typename std::multiset<T, Compare>::iterator it = upper.begin();
            lower.insert(*it);
            upper.erase(it);
        }
    }
};

}  // namespace internal_ordered_set
