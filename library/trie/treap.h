#pragma once
// https://github.com/kura197/AlgoLibrary/blob/main/library/trie/treap.h

#include <cassert>
#include <cstdint>
#include <functional>
#include <utility>
#include <vector>

#include "detail/basic_trie.h"

namespace sparse_trie_detail {

// 1つの Trie ノードの子を、登録数の部分木和を持つ Treap で管理する。
// 辺は削除せず、登録数0でも保持する。D は過去に確保した出次数。
template<class Key, class Compare>
struct TreapChildren {
    struct Node {
        Key key;
        int to;
        int weight = 0;
        int sum = 0;
        int left = -1;
        int right = -1;
        std::uint64_t priority;

        Node(const Key& key_, int to_, std::uint64_t priority_)
            : key(key_), to(to_), priority(priority_) {}
    };

    std::vector<Node> nodes;
    int root = -1;
    Compare compare;
    std::uint64_t random_state = 0x123456789abcdef0ULL;

    // O(1)。Compare 上で同値なキーは同じ辺として扱う。
    TreapChildren(Compare comp = Compare{}) : compare(std::move(comp)) {}

    // 行き先を返す。存在しなければ -1。期待 O(log(D+1))
    int find(const Key& key) const {
        int v = root;
        while (v != -1) {
            if (compare(key, nodes[v].key)) v = nodes[v].left;
            else if (compare(nodes[v].key, key)) v = nodes[v].right;
            else return nodes[v].to;
        }
        return -1;
    }

    // 未登録の辺を重み0で追加する。期待 O(log(D+1))
    void insert(const Key& key, int to) { root = insert_impl(root, key, to); }

    // 既存の辺の重みと、探索経路の部分木和を更新する。期待 O(log(D+1))
    void add(const Key& key, int delta) {
        int v = root;
        while (v != -1) {
            nodes[v].sum += delta;
            if (compare(key, nodes[v].key)) v = nodes[v].left;
            else if (compare(nodes[v].key, key)) v = nodes[v].right;
            else {
                nodes[v].weight += delta;
                assert(nodes[v].weight >= 0);
                return;
            }
        }
        assert(false && "TreapTrie: updating a nonexistent edge");
    }

    // key より前の辺を通る登録列数。期待 O(log(D+1))
    int count_less(const Key& key) const {
        int result = 0;
        int v = root;
        while (v != -1) {
            if (compare(nodes[v].key, key)) {
                result += sum(nodes[v].left) + nodes[v].weight;
                v = nodes[v].right;
            } else {
                v = nodes[v].left;
            }
        }
        return result;
    }

private:
    // SplitMix64 で次の優先度を生成する。O(1)
    std::uint64_t next_priority() {
        std::uint64_t x = (random_state += 0x9e3779b97f4a7c15ULL);
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
        return x ^ (x >> 31);
    }

    // 部分木の重み和。O(1)
    int sum(int v) const { return v == -1 ? 0 : nodes[v].sum; }

    // 子の情報から部分木和を更新する。O(1)
    void pull(int v) {
        nodes[v].sum = sum(nodes[v].left) + nodes[v].weight + sum(nodes[v].right);
    }

    // 右回転後の根を返す。O(1)
    int rotate_right(int v) {
        const int u = nodes[v].left;
        nodes[v].left = nodes[u].right;
        nodes[u].right = v;
        pull(v);
        pull(u);
        return u;
    }

    // 左回転後の根を返す。O(1)
    int rotate_left(int v) {
        const int u = nodes[v].right;
        nodes[v].right = nodes[u].left;
        nodes[u].left = v;
        pull(v);
        pull(u);
        return u;
    }

    // 辺を挿入し、新しい根を返す。期待 O(log(D+1))
    int insert_impl(int v, const Key& key, int to) {
        if (v == -1) {
            const int id = static_cast<int>(nodes.size());
            nodes.emplace_back(key, to, next_priority());
            return id;
        }
        if (compare(key, nodes[v].key)) {
            const int child = insert_impl(nodes[v].left, key, to);
            nodes[v].left = child;
            if (nodes[child].priority > nodes[v].priority) v = rotate_right(v);
        } else if (compare(nodes[v].key, key)) {
            const int child = insert_impl(nodes[v].right, key, to);
            nodes[v].right = child;
            if (nodes[child].priority > nodes[v].priority) v = rotate_left(v);
        } else {
            assert(nodes[v].to == to);
        }
        pull(v);
        return v;
    }
};

}  // namespace sparse_trie_detail

// 登録数の部分木和を持つ Treap を使った疎な Trie。
// 基本操作・count_less/count_less_equal は全て期待 O((L+1)log(D+1))。
// キーの Compare は狭義弱順序を満たすこと。空間 O(V+N)。
// 列の深さ方向に再帰しない (Treap 内だけ期待 O(log(D+1)) 段の再帰)。
// 詳細なAPIは detail/basic_trie.h、使用例は README.md を参照。
// 例: TreapTrie<long long> trie; trie.insert({1LL << 60, -7, 42});
template<class Key = long long, class Compare = std::less<Key>>
using TreapTrie = sparse_trie_detail::OrderedTrie<
    Key, sparse_trie_detail::TreapChildren<Key, Compare>>;
