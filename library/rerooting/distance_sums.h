#pragma once
// https://github.com/kura197/AlgoLibrary/blob/main/library/rerooting/distance_sums.h

#include "detail/core.h"

namespace internal_rerooting {

// 対象部分木の頂点数と、現在の頂点からの距離の総和。
struct DistanceSumDP { long long count, sum; };

// merge は互いに素な方向の頂点数と距離和を足す。
inline DistanceSumDP distance_sum_merge(DistanceSumDP a, DistanceSumDP b) {
    return {a.count + b.count, a.sum + b.sum};
}

// add_vertex は頂点自身を加える。自身への距離は 0。
inline DistanceSumDP distance_sum_add_vertex(DistanceSumDP x, int /*v*/) {
    return {x.count + 1, x.sum};
}

// add_edge では from 側のすべての頂点への距離が cost ずつ増える。
inline DistanceSumDP distance_sum_add_edge(DistanceSumDP x, int /*from*/, int /*to*/, long long cost) {
    return {x.count, x.sum + x.count * cost};
}

// e は頂点を含まない状態。成分ごとの加算の単位元。
inline DistanceSumDP distance_sum_e() { return {0, 0}; }

}  // namespace internal_rerooting

// 各頂点 v から全頂点への距離の総和を返す。
// 中間計算は long long の範囲内とする。時間・空間 O(N)。
inline std::vector<long long> tree_distance_sums(const Graph& tree) {
    using namespace internal_rerooting;
    const auto states = Rerooting<DistanceSumDP, distance_sum_merge, distance_sum_add_vertex,
                                  distance_sum_add_edge, distance_sum_e>(tree).solve();
    std::vector<long long> result;
    result.reserve(states.size());
    for (const auto& state : states) result.push_back(state.sum);
    return result;
}
