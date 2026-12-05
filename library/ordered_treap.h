#pragma once
// https://github.com/kura197/AlgoLibrary/blob/main/library/ordered_treap.h

#include <cassert>
#include <cstdint>
#include <functional>
#include <optional>
#include <type_traits>
#include <vector>

#include "detail/ordered_set_sum_traits.h"

namespace internal_ordered_set {

template<class Sum>
struct SubtreeSum {
    Sum subtree_sum{};
};

template<>
struct SubtreeSum<void> {};

}  // namespace internal_ordered_set

// 部分木サイズを持つランダム化 Treap
// Compare が定める順序で要素を管理し、各操作は期待 O(log N)
// Compare 上で同値な値は同じキーとして扱う
template<class T, class Compare, bool allow_duplicates>
struct OrderedTreap {
    using sum_type = internal_ordered_set::NumericOrderSum<T, Compare>;

    struct Node : internal_ordered_set::SubtreeSum<sum_type> {
        T value;
        std::uint64_t priority;
        int left;
        int right;
        int multiplicity;
        int subtree_size;

        Node(const T& value_, std::uint64_t priority_)
            : value(value_), priority(priority_), left(-1), right(-1),
              multiplicity(1), subtree_size(1) {
            if constexpr (!std::is_void_v<sum_type>) this->subtree_sum = static_cast<sum_type>(value);
        }
    };

    explicit OrderedTreap(
        const Compare& compare = Compare(),
        std::uint64_t seed = 0x123456789abcdef0ULL
    ) : root(-1), compare(compare), random_state(seed) {}

    // value を追加する。set で既に存在する場合は false
    bool insert(const T& value) {
        bool inserted = false;
        root = insert_impl(root, value, inserted);
        return inserted;
    }

    // value を1つ削除する。存在しない場合は false
    bool erase(const T& value) {
        bool erased = false;
        root = erase_impl(root, value, false, erased);
        return erased;
    }

    // value を全て削除し、削除した個数を返す
    int erase_all(const T& value) {
        int erased = 0;
        root = erase_all_impl(root, value, erased);
        return erased;
    }

    bool contains(const T& value) const {
        return count(value) > 0;
    }

    int count(const T& value) const {
        int node_id = root;
        while (node_id != -1) {
            if (equivalent(value, nodes[node_id].value)) {
                return nodes[node_id].multiplicity;
            }
            if (compare(value, nodes[node_id].value)) {
                node_id = nodes[node_id].left;
            } else {
                node_id = nodes[node_id].right;
            }
        }
        return 0;
    }

    // Compare の順序で value より前にある要素数
    int order_of_key(const T& value) const {
        int result = 0;
        int node_id = root;
        while (node_id != -1) {
            const Node& node = nodes[node_id];
            if (compare(node.value, value)) {
                result += node_size(node.left) + node.multiplicity;
                node_id = node.right;
            } else {
                node_id = node.left;
            }
        }
        return result;
    }

    // Compare の順序で value より後ろにない要素数
    int order_of_upper_key(const T& value) const {
        int result = 0;
        int node_id = root;
        while (node_id != -1) {
            const Node& node = nodes[node_id];
            if (!compare(value, node.value)) {
                result += node_size(node.left) + node.multiplicity;
                node_id = node.right;
            } else {
                node_id = node.left;
            }
        }
        return result;
    }

    // Compare の順序で0-indexedの k 番目の要素
    T kth(int k) const {
        assert(0 <= k && k < size());
        int node_id = root;
        while (node_id != -1) {
            const Node& node = nodes[node_id];
            int left_size = node_size(node.left);
            if (k < left_size) {
                node_id = node.left;
            } else if (k < left_size + node.multiplicity) {
                return node.value;
            } else {
                k -= left_size + node.multiplicity;
                node_id = node.right;
            }
        }
        assert(false);
        return nodes[root].value;
    }

    // lower_bound / upper_bound の順位。該当要素がなければ size() と等しい
    int lower_bound_index(const T& value) const {
        return order_of_key(value);
    }

    int upper_bound_index(const T& value) const {
        return order_of_upper_key(value);
    }

    // lower_bound / upper_bound の値。該当要素が存在することを仮定する
    T lower_bound(const T& value) const {
        int index = lower_bound_index(value);
        assert(index < size());
        return kth(index);
    }

    T upper_bound(const T& value) const {
        int index = upper_bound_index(value);
        assert(index < size());
        return kth(index);
    }

    // Compare の順序で value の直前・直後の値。同値を除き、なければ std::nullopt
    std::optional<T> predecessor(const T& value) const {
        const int index = lower_bound_index(value);
        if (index == 0) return std::nullopt;
        return kth(index - 1);
    }

    std::optional<T> successor(const T& value) const {
        const int index = upper_bound_index(value);
        if (index == size()) return std::nullopt;
        return kth(index);
    }

    // 数値として最小・最大の k 個の和。0 <= k <= size()。重複も数える。
    // 数値を std::less / std::greater で並べる場合に使える。期待 O(log N)
    sum_type sum_smallest(int k) const {
        return sum_by_rank(k, internal_ordered_set::is_descending<T, Compare>);
    }

    sum_type sum_largest(int k) const {
        return sum_by_rank(k, !internal_ordered_set::is_descending<T, Compare>);
    }

    // 各要素と x の差の絶対値の総和。空なら0。期待 O(log N)
    sum_type sum_abs_from(const T& x) const {
        if constexpr (std::is_void_v<sum_type>) {
            static_assert(!std::is_void_v<sum_type>, "sum_abs_from requires numeric T and std::less or std::greater");
        } else {
            if (empty()) return sum_type{};
            const int before = lower_bound_index(x);
            const int after = size() - before;
            const auto center = static_cast<sum_type>(x);
            const auto left = center * before - sum_by_rank(before, false);
            const auto right = sum_by_rank(after, true) - center * after;
            if constexpr (internal_ordered_set::is_descending<T, Compare>) return -left - right;
            return left + right;
        }
    }

    // Compare の順序で最初・最後の要素
    T min_element() const {
        return kth(0);
    }

    T max_element() const {
        return kth(size() - 1);
    }

    int size() const {
        return node_size(root);
    }

    bool empty() const {
        return root == -1;
    }

    void clear() {
        nodes.clear();
        free_nodes.clear();
        root = -1;
    }

    void reserve(int capacity) {
        assert(capacity >= 0);
        nodes.reserve(capacity);
        free_nodes.reserve(capacity);
    }

private:
    std::vector<Node> nodes;
    std::vector<int> free_nodes;
    int root;
    Compare compare;
    std::uint64_t random_state;

    bool equivalent(const T& left, const T& right) const {
        return !compare(left, right) && !compare(right, left);
    }

    int node_size(int node_id) const {
        return node_id == -1 ? 0 : nodes[node_id].subtree_size;
    }

    sum_type node_sum(int node_id) const {
        return node_id == -1 ? sum_type{} : nodes[node_id].subtree_sum;
    }

    // Compare 順の先頭または末尾から k 個を取り、部分木ごとに合計する。
    sum_type sum_by_rank(int k, bool from_back) const {
        if constexpr (std::is_void_v<sum_type>) {
            static_assert(!std::is_void_v<sum_type>, "rank sums require numeric T and std::less or std::greater");
        } else {
            assert(0 <= k && k <= size());
            sum_type sum{};
            int node_id = root;
            while (k > 0) {
                const Node& node = nodes[node_id];
                if (k == node.subtree_size) return sum + node.subtree_sum;
                const int first = from_back ? node.right : node.left;
                const int first_size = node_size(first);
                if (k <= first_size) {
                    node_id = first;
                    continue;
                }
                k -= first_size;
                sum += node_sum(first);
                if (k <= node.multiplicity) return sum + static_cast<sum_type>(node.value) * k;
                sum += static_cast<sum_type>(node.value) * node.multiplicity;
                k -= node.multiplicity;
                node_id = from_back ? node.left : node.right;
            }
            return sum;
        }
    }

    void pull(int node_id) {
        Node& node = nodes[node_id];
        node.subtree_size = node_size(node.left) + node.multiplicity + node_size(node.right);
        if constexpr (!std::is_void_v<sum_type>) {
            node.subtree_sum = node_sum(node.left) + static_cast<sum_type>(node.value) * node.multiplicity
                               + node_sum(node.right);
        }
    }

    std::uint64_t next_priority() {
        std::uint64_t value = (random_state += 0x9e3779b97f4a7c15ULL);
        value = (value ^ (value >> 30)) * 0xbf58476d1ce4e5b9ULL;
        value = (value ^ (value >> 27)) * 0x94d049bb133111ebULL;
        return value ^ (value >> 31);
    }

    int make_node(const T& value) {
        std::uint64_t priority = next_priority();
        if (free_nodes.empty()) {
            nodes.push_back(Node(value, priority));
            return (int)nodes.size() - 1;
        }
        int node_id = free_nodes.back();
        free_nodes.pop_back();
        nodes[node_id] = Node(value, priority);
        return node_id;
    }

    int rotate_left(int node_id) {
        int child = nodes[node_id].right;
        nodes[node_id].right = nodes[child].left;
        nodes[child].left = node_id;
        pull(node_id);
        pull(child);
        return child;
    }

    int rotate_right(int node_id) {
        int child = nodes[node_id].left;
        nodes[node_id].left = nodes[child].right;
        nodes[child].right = node_id;
        pull(node_id);
        pull(child);
        return child;
    }

    int insert_impl(int node_id, const T& value, bool& inserted) {
        if (node_id == -1) {
            inserted = true;
            return make_node(value);
        }
        if (equivalent(value, nodes[node_id].value)) {
            if (allow_duplicates) {
                nodes[node_id].multiplicity++;
                pull(node_id);
                inserted = true;
            }
            return node_id;
        }

        if (compare(value, nodes[node_id].value)) {
            int child = insert_impl(nodes[node_id].left, value, inserted);
            nodes[node_id].left = child;
            if (nodes[child].priority > nodes[node_id].priority) {
                node_id = rotate_right(node_id);
            }
        } else {
            int child = insert_impl(nodes[node_id].right, value, inserted);
            nodes[node_id].right = child;
            if (nodes[child].priority > nodes[node_id].priority) {
                node_id = rotate_left(node_id);
            }
        }
        pull(node_id);
        return node_id;
    }

    int merge(int left, int right) {
        if (left == -1) return right;
        if (right == -1) return left;
        if (nodes[left].priority > nodes[right].priority) {
            nodes[left].right = merge(nodes[left].right, right);
            pull(left);
            return left;
        }
        nodes[right].left = merge(left, nodes[right].left);
        pull(right);
        return right;
    }

    int erase_impl(int node_id, const T& value, bool all, bool& erased) {
        if (node_id == -1) return -1;
        if (equivalent(value, nodes[node_id].value)) {
            erased = true;
            if (!all && nodes[node_id].multiplicity > 1) {
                nodes[node_id].multiplicity--;
                pull(node_id);
                return node_id;
            }
            int merged = merge(nodes[node_id].left, nodes[node_id].right);
            free_nodes.push_back(node_id);
            return merged;
        }

        if (compare(value, nodes[node_id].value)) {
            nodes[node_id].left = erase_impl(nodes[node_id].left, value, all, erased);
        } else {
            nodes[node_id].right = erase_impl(nodes[node_id].right, value, all, erased);
        }
        pull(node_id);
        return node_id;
    }

    int erase_all_impl(int node_id, const T& value, int& erased) {
        if (node_id == -1) return -1;
        if (equivalent(value, nodes[node_id].value)) {
            erased = nodes[node_id].multiplicity;
            int merged = merge(nodes[node_id].left, nodes[node_id].right);
            free_nodes.push_back(node_id);
            return merged;
        }

        if (compare(value, nodes[node_id].value)) {
            nodes[node_id].left = erase_all_impl(nodes[node_id].left, value, erased);
        } else {
            nodes[node_id].right = erase_all_impl(nodes[node_id].right, value, erased);
        }
        pull(node_id);
        return node_id;
    }
};

template<class T, class Compare = std::less<T>>
using OrderedSetTreap = OrderedTreap<T, Compare, false>;

template<class T, class Compare = std::less<T>>
using OrderedMultiSetTreap = OrderedTreap<T, Compare, true>;
