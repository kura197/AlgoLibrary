#pragma once
// https://github.com/kura197/AlgoLibrary/blob/main/library/range_distinct.h

#include <atcoder/fenwicktree>
#include <cassert>
#include <cstddef>
#include <map>
#include <utility>
#include <vector>

#include "wavelet_matrix.h"

namespace internal_range_distinct {

// 各位置の直前に現れた同じ値の位置を 1-indexed で記録する。初出は 0。
template<class T>
std::vector<int> previous_occurrences(const std::vector<T>& values) {
    std::map<T, int> last_position;
    std::vector<int> previous(values.size());
    for (int i = 0; i < static_cast<int>(values.size()); ++i) {
        int& last = last_position[values[i]];
        previous[i] = last;
        last = i + 1;
    }
    return previous;
}

}  // namespace internal_range_distinct

// 固定配列に対するオフラインクエリ。各 [l, r) の種類数を入力順に返す。
// 0 <= l <= r <= N。時間 O((N + Q) log(N + 2))、空間 O(N + Q)。
template<class T>
std::vector<int> range_distinct_offline(
    const std::vector<T>& values, const std::vector<std::pair<int, int>>& queries) {
    const int n = static_cast<int>(values.size());
    std::vector<int> answers(queries.size());
    if (queries.empty()) return answers;

    // 右端ごとにクエリの添字をつなぐ。空区間の答えは初期値の 0。
    const std::size_t end = queries.size();
    std::vector<std::size_t> first_query(values.size() + 1, end);
    std::vector<std::size_t> next_query(queries.size());
    for (std::size_t q = 0; q < queries.size(); ++q) {
        const auto [l, r] = queries[q];
        assert(0 <= l && l <= r && r <= n);
        if (l == r) continue;
        next_query[q] = first_query[r];
        first_query[r] = q;
    }

    const auto previous = internal_range_distinct::previous_occurrences(values);
    atcoder::fenwick_tree<int> latest(n);
    for (int i = 0; i < n; ++i) {
        // [0, i + 1) で値ごとに最後の出現位置だけを 1 にする。
        if (previous[i] != 0) latest.add(previous[i] - 1, -1);
        latest.add(i, 1);
        for (std::size_t q = first_query[i + 1]; q != end; q = next_query[q]) {
            answers[q] = latest.sum(queries[q].first, i + 1);
        }
    }
    return answers;
}

// 固定配列に対するオンラインクエリ。
// 構築時間・空間 O(N log(N + 2))、クエリ時間 O(log(N + 2))。
class RangeDistinctOnline {
public:
    template<class T>
    explicit RangeDistinctOnline(const std::vector<T>& values)
        : previous(internal_range_distinct::previous_occurrences(values)) {}

    // 0 <= l <= r <= N。区間 [l, r) の種類数を返す。空区間は 0。
    int count(int l, int r) const {
        assert(0 <= l && l <= r && r <= previous.size());
        if (l == r) return 0;

        // 区間内で最初に現れる要素は、直前の出現位置が l より前にある。
        // 1-indexed で記録しているので、l + 1 未満の個数を数える。
        return previous.count_less(l, r, l + 1);
    }

private:
    WaveletMatrix<int> previous;
};
