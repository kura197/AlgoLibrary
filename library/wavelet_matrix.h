#pragma once
// https://github.com/kura197/AlgoLibrary/blob/main/library/wavelet_matrix.h

#include <algorithm>
#include <cassert>
#include <optional>
#include <vector>

// 静的な整数配列を座標圧縮して管理する。添字と順位は 0-indexed、区間は [l, r)。
// 値の種類数を M とすると、構築時間 O(N log(N + 2))、空間 O(N log(M + 2))。
// クエリは特記のない限り O(log(M + 2))。
template<class T>
class WaveletMatrix {
public:
    explicit WaveletMatrix(const std::vector<T>& values)
        : n(static_cast<int>(values.size())), alphabet(values) {
        std::sort(alphabet.begin(), alphabet.end());
        alphabet.erase(std::unique(alphabet.begin(), alphabet.end()), alphabet.end());

        int bits = 0;
        for (int id = alphabet_size() - 1; id > 0; id >>= 1) ++bits;
        levels.resize(bits);

        std::vector<int> ids(n);
        for (int i = 0; i < n; ++i) ids[i] = lower_id(values[i]);
        std::vector<int> reordered(n);

        // 上位ビットから順に、0 のグループと 1 のグループに安定分割する。
        for (int shift = bits - 1; shift >= 0; --shift) {
            auto& zeros = levels[shift].zeros;
            zeros.resize(values.size() + 1);
            for (int i = 0; i < n; ++i) {
                zeros[i + 1] = zeros[i] + !is_one(ids[i], shift);
            }
            int next_zero = 0;
            int next_one = zeros.back();
            for (int id : ids) {
                if (is_one(id, shift)) reordered[next_one++] = id;
                else reordered[next_zero++] = id;
            }
            ids.swap(reordered);
        }
    }

    int size() const { return n; }
    bool empty() const { return n == 0; }

    // 元の配列の pos 番目の値。0 <= pos < size()。
    T access(int pos) const {
        assert(0 <= pos && pos < n);
        int id = 0;
        for (int shift = top_shift(); shift >= 0; --shift) {
            const auto& level = levels[shift];
            const bool one = level.zeros[pos] == level.zeros[pos + 1];
            if (one) id |= 1 << shift;
            pos = level.next(pos, one);
        }
        return alphabet[id];
    }

    // [l, r) にある x の個数。
    int count(int l, int r, const T& x) const {
        assert_range(l, r);
        const int id = lower_id(x);
        if (id == alphabet_size() || alphabet[id] != x) return 0;
        return count_id(l, r, id);
    }

    // [0, r) にある x の個数。
    int rank(int r, const T& x) const {
        return count(0, r, x);
    }

    // 配列全体で x が現れる位置のうち k 番目。存在しない場合は std::nullopt。
    // 時間 O(log(N + 2) log(M + 2))。
    std::optional<int> select(int k, const T& x) const {
        assert(0 <= k);
        const int id = lower_id(x);
        if (id == alphabet_size() || alphabet[id] != x) return std::nullopt;
        int l = 0;
        int r = n;
        while (l < r) {
            const int mid = l + (r - l) / 2;
            if (count_id(0, mid + 1, id) <= k) l = mid + 1;
            else r = mid;
        }
        if (l == n) return std::nullopt;
        return l;
    }

    // [l, r) にある x 未満の値の個数。
    int count_less(int l, int r, const T& x) const {
        assert_range(l, r);
        return count_less_id(l, r, lower_id(x));
    }

    // [l, r) で lo <= 値 < hi を満たす要素数。lo >= hi なら 0。
    int range_freq(int l, int r, const T& lo, const T& hi) const {
        assert_range(l, r);
        if (!(lo < hi)) return 0;
        return count_less_id(l, r, lower_id(hi)) - count_less_id(l, r, lower_id(lo));
    }

    // [l, r) の k 番目に小さい値。重複も数える。0 <= k < r - l。
    T kth_smallest(int l, int r, int k) const {
        assert_range(l, r);
        assert(0 <= k && k < r - l);
        int id = 0;
        for (int shift = top_shift(); shift >= 0; --shift) {
            const auto& level = levels[shift];
            const int zeros = level.zeros[r] - level.zeros[l];
            const bool one = k >= zeros;
            if (one) {
                k -= zeros;
                id |= 1 << shift;
            }
            l = level.next(l, one);
            r = level.next(r, one);
        }
        return alphabet[id];
    }

    // [l, r) の k 番目に大きい値。重複も数える。0 <= k < r - l。
    T kth_largest(int l, int r, int k) const {
        assert_range(l, r);
        assert(0 <= k && k < r - l);
        return kth_smallest(l, r, r - l - 1 - k);
    }

    // [l, r) にある x 未満の最大値。存在しなければ std::nullopt。
    std::optional<T> predecessor(int l, int r, const T& x) const {
        const int k = count_less(l, r, x);
        if (k == 0) return std::nullopt;
        return kth_smallest(l, r, k - 1);
    }

    // [l, r) にある x より大きい最小値。存在しなければ std::nullopt。
    std::optional<T> successor(int l, int r, const T& x) const {
        assert_range(l, r);
        const int upper = static_cast<int>(std::upper_bound(alphabet.begin(), alphabet.end(), x)
                                            - alphabet.begin());
        const int k = count_less_id(l, r, upper);
        if (k == r - l) return std::nullopt;
        return kth_smallest(l, r, k);
    }

private:
    struct Level {
        std::vector<int> zeros;

        // 安定分割後のグループ内へ、区間の境界を移す。
        int next(int pos, bool one) const {
            if (one) return zeros.back() + (pos - zeros[pos]);
            return zeros[pos];
        }
    };

    int n;
    std::vector<T> alphabet;
    std::vector<Level> levels;

    int alphabet_size() const { return static_cast<int>(alphabet.size()); }
    int top_shift() const { return static_cast<int>(levels.size()) - 1; }

    static bool is_one(int id, int shift) { return (id >> shift) & 1; }

    void assert_range([[maybe_unused]] int l, [[maybe_unused]] int r) const {
        assert(0 <= l && l <= r && r <= n);
    }

    int lower_id(const T& x) const {
        return static_cast<int>(std::lower_bound(alphabet.begin(), alphabet.end(), x)
                                - alphabet.begin());
    }

    int count_id(int l, int r, int id) const {
        for (int shift = top_shift(); shift >= 0; --shift) {
            const auto& level = levels[shift];
            const bool one = is_one(id, shift);
            l = level.next(l, one);
            r = level.next(r, one);
        }
        return r - l;
    }

    int count_less_id(int l, int r, int upper) const {
        if (upper == alphabet_size()) return r - l;
        int answer = 0;
        for (int shift = top_shift(); shift >= 0; --shift) {
            const auto& level = levels[shift];
            const bool one = is_one(upper, shift);
            if (one) answer += level.zeros[r] - level.zeros[l];
            l = level.next(l, one);
            r = level.next(r, one);
        }
        return answer;
    }
};
