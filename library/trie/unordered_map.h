#pragma once
// https://github.com/kura197/AlgoLibrary/blob/main/library/trie/unordered_map.h

#include <cassert>
#include <functional>
#include <unordered_map>

#include "detail/basic_trie.h"

namespace sparse_trie_detail {

template<class Key, class Hash, class Equal>
struct UnorderedMapChildren {
    std::unordered_map<Key, Edge, Hash, Equal> edges;

    // O(1)。キーの一致判定は Equal を使う。
    UnorderedMapChildren(Hash hash = Hash{}, Equal equal = Equal{})
        : edges(0, hash, equal) {}

    // 行き先を返す。存在しなければ -1。平均 O(1)
    int find(const Key& key) const {
        const auto it = edges.find(key);
        return it == edges.end() ? -1 : it->second.to;
    }

    // 未登録の辺を追加する。平均償却 O(1)
    void insert(const Key& key, int to) { edges.emplace(key, Edge{to, 0}); }

    // 既存の辺の登録数を更新する。平均 O(1)
    void add(const Key& key, int delta) {
        const auto it = edges.find(key);
        assert(it != edges.end());
        it->second.count += delta;
        assert(it->second.count >= 0);
    }
};

}  // namespace sparse_trie_detail

// 大きな整数などの列を管理する疎な Trie。
// 各基本操作は列長 L に対して平均・償却 O(L+1)。空間 O(V+N)。
// count(word) は利用可能。辞書順の count_less/count_less_equal は提供しない。
// vector<Key>、string などの列を渡せる。重複・空列・削除後のノード取得に対応。
// 例: UnorderedMapTrie<long long> trie; trie.insert({1LL << 60, -7, 42});
template<class Key = long long, class Hash = std::hash<Key>, class Equal = std::equal_to<Key>>
using UnorderedMapTrie = sparse_trie_detail::BasicTrie<
    Key, sparse_trie_detail::UnorderedMapChildren<Key, Hash, Equal>>;
