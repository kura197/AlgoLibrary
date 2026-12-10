#pragma once
// https://github.com/kura197/AlgoLibrary/blob/main/library/rerooting/connected_subtree_counts.h

#include <cstdint>

#include "detail/core.h"

namespace internal_rerooting {

// merge は各方向からの独立な選択を掛け合わせる。
template<long long Mod>
long long subtree_count_merge(long long a, long long b) {
    return static_cast<long long>(static_cast<__int128_t>(a) * b % Mod);
}

// add_vertex は現在の頂点を必ず選ぶ。選択肢の数は変わらない。
inline long long subtree_count_add_vertex(long long x, int /*v*/) { return x; }

// add_edge は from 側から何も選ばない選択肢を 1 通り加える。
// from 側から選ぶ場合は、連結性を保つため from を含む必要がある。
template<long long Mod>
long long subtree_count_add_edge(long long x, int /*from*/, int /*to*/, long long /*cost*/) {
    return (x + 1) % Mod;
}

// e は掛け算の単位元。隣接方向がなければ、自身だけを選ぶ 1 通り。
template<long long Mod>
long long subtree_count_e() { return 1 % Mod; }

}  // namespace internal_rerooting

// 各頂点 v を含む連結な頂点集合の個数を Mod で割った余りを返す。
// 辺重みは使わない。時間・空間 O(N)。
template<long long Mod>
std::vector<long long> tree_connected_subtree_counts(const Graph& tree) {
    static_assert(Mod > 0, "Mod must be positive");
    using namespace internal_rerooting;
    return Rerooting<long long, subtree_count_merge<Mod>, subtree_count_add_vertex,
                     subtree_count_add_edge<Mod>, subtree_count_e<Mod>>(tree).solve();
}
