#pragma once
// https://github.com/kura197/AlgoLibrary/blob/main/library/lis.h

#include <algorithm>
#include <functional>
#include <utility>
#include <vector>

enum class LISMode {
    Strict,     // 狭義増加 (同値を連続して選べない)
    NonStrict,  // 広義増加 (同値を連続して選べる)
};

// 最長増加部分列 (LIS)。N := 入力長、K := LIS長。
// デフォルトは Strict。従来の get_lis_length は広義増加だった点に注意。
// Compare は狭義弱順序を満たすこと。以下の計算量は比較を O(1) とする。
// std::greater<T> を指定すると減少部分列を求める。
// 復元する列は最適解の1つで、添字最小・辞書順最小などの保証はない。
// 入力は変更せず、INF や T のデフォルト構築・数値演算を必要としない。
// 使用例:
//   const std::vector<int> a{3, 1, 2, 2, 4};
//   int length = get_lis_length(a);                      // 3
//   int non_strict = get_lis_length(a, LISMode::NonStrict); // 4
//   auto indices = get_lis_indices(a);                  // {1, 3, 4}
//   auto values = get_lis(a);                           // {1, 2, 4}
//   auto ending = get_lis_ending_lengths(a);            // {1, 1, 2, 2, 3}
//   int decreasing = get_lis_length(a, LISMode::Strict, std::greater<int>{}); // 2

namespace lis_detail {

// tails[k] は長さ k+1 の候補の末尾の添字。
// 新しい末尾候補 index を置く位置を求める。O(log(K+1))
template<class T, class Compare>
int tail_position(const std::vector<T>& values, const std::vector<int>& tails,
                  int index, LISMode mode, Compare& compare) {
    const auto less_index = [&](int lhs, int rhs) {
        return compare(values[lhs], values[rhs]);
    };
    const auto it = mode == LISMode::Strict
        ? std::lower_bound(tails.begin(), tails.end(), index, less_index)
        : std::upper_bound(tails.begin(), tails.end(), index, less_index);
    return static_cast<int>(it - tails.begin());
}

}  // namespace lis_detail

// LIS の長さを返す。空配列なら0。
// 時間 O(N log(N+1))、追加空間 O(K)。
template<class T, class Compare = std::less<T>>
int get_lis_length(const std::vector<T>& values, LISMode mode = LISMode::Strict,
                   Compare compare = Compare{}) {
    std::vector<int> tails;
    for (int i = 0; i < static_cast<int>(values.size()); ++i) {
        const int pos = lis_detail::tail_position(values, tails, i, mode, compare);
        if (pos == static_cast<int>(tails.size())) tails.push_back(i);
        else tails[pos] = i;
    }
    return static_cast<int>(tails.size());
}

// LIS を構成する0始まりの添字を、元の配列での昇順に返す。空配列なら空。
// 時間 O(N log(N+1))、追加空間 O(N)。
template<class T, class Compare = std::less<T>>
std::vector<int> get_lis_indices(const std::vector<T>& values,
                                 LISMode mode = LISMode::Strict,
                                 Compare compare = Compare{}) {
    std::vector<int> tails;
    std::vector<int> previous(values.size(), -1);
    for (int i = 0; i < static_cast<int>(values.size()); ++i) {
        const int pos = lis_detail::tail_position(values, tails, i, mode, compare);
        if (pos > 0) previous[i] = tails[pos - 1];
        if (pos == static_cast<int>(tails.size())) tails.push_back(i);
        else tails[pos] = i;
    }

    std::vector<int> result;
    if (tails.empty()) return result;
    result.reserve(tails.size());
    for (int v = tails.back(); v != -1; v = previous[v]) result.push_back(v);
    std::reverse(result.begin(), result.end());
    return result;
}

// LIS を構成する値の列を返す。空配列なら空。T はコピー可能であること。
// 時間 O(N log(N+1))、追加空間 O(N)。
template<class T, class Compare = std::less<T>>
std::vector<T> get_lis(const std::vector<T>& values, LISMode mode = LISMode::Strict,
                       Compare compare = Compare{}) {
    const auto indices = get_lis_indices(values, mode, std::move(compare));
    std::vector<T> result;
    result.reserve(indices.size());
    for (int index : indices) result.push_back(values[index]);
    return result;
}

// result[i] := values[i] を必ず末尾に選ぶ LIS の長さ。
// prefix 全体の LIS 長ではない。空配列なら空。
// 時間 O(N log(N+1))、追加空間 O(N)。
template<class T, class Compare = std::less<T>>
std::vector<int> get_lis_ending_lengths(const std::vector<T>& values,
                                       LISMode mode = LISMode::Strict,
                                       Compare compare = Compare{}) {
    std::vector<int> tails;
    std::vector<int> result;
    result.reserve(values.size());
    for (int i = 0; i < static_cast<int>(values.size()); ++i) {
        const int pos = lis_detail::tail_position(values, tails, i, mode, compare);
        result.push_back(pos + 1);
        if (pos == static_cast<int>(tails.size())) tails.push_back(i);
        else tails[pos] = i;
    }
    return result;
}
