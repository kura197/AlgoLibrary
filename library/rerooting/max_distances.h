#pragma once
// https://github.com/kura197/AlgoLibrary/blob/main/library/rerooting/max_distances.h

#include "detail/core.h"

namespace internal_rerooting {

// 現在の頂点から対象部分木内の頂点までの最大距離。
using MaxDistanceDP = long long;

// merge は各方向から得た最大距離のうち大きい方を選ぶ。
inline MaxDistanceDP max_distance_merge(MaxDistanceDP a, MaxDistanceDP b) {
    return a < b ? b : a;
}

// add_vertex は頂点自身を候補に加える。自身への距離は 0。
inline MaxDistanceDP max_distance_add_vertex(MaxDistanceDP x, int /*v*/) { return x; }

// add_edge は辺の重みを足し、to から見た最大距離に変換する。
inline MaxDistanceDP max_distance_add_edge(MaxDistanceDP x, int /*from*/, int /*to*/, long long cost) {
    return x + cost;
}

// e は非負の値の最大値を取る演算の単位元。隣接方向がなければ距離は 0。
inline MaxDistanceDP max_distance_e() { return 0; }

}  // namespace internal_rerooting

// 各頂点 v から最も遠い頂点までの距離を返す。
// 辺重みは非負、距離は long long の範囲内とする。時間・空間 O(N)。
inline std::vector<long long> tree_max_distances(const Graph& tree) {
    using namespace internal_rerooting;
    return Rerooting<MaxDistanceDP, max_distance_merge, max_distance_add_vertex,
                     max_distance_add_edge, max_distance_e>(tree).solve();
}
