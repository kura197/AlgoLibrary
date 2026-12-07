#pragma once
// https://github.com/kura197/AlgoLibrary/blob/main/library/chineserem.h

#include <cassert>
#include <utility>
#include <vector>

#include "gcd.h"

using namespace std;

// Reference : https://qiita.com/drken/items/ae02240cd1f8edfc86fd
//
// A = a * x % b を満たす x を求めたいときは
// A + b * y = a * x とみて、a * x - b * y = A を解けばよい
// extGCD(a, b, p, q) で a * p + b * q = d = gcd(a, b) を得たあと、
// A % d == 0 なら p *= A / d, q *= -A / d として 1 つの解が得られる
// x の最小非負解は p を法 b / d で正規化した剰余。

namespace internal_chinese_rem {

inline long long normalize_remainder(long long a, long long m) {
    assert(m > 0);
    const long long r = a % m;
    return r < 0 ? r + m : r;
}

}  // namespace internal_chinese_rem

// 既存の関数名でも gcd.h の拡張 Euclid の互除法を使える。
inline long long extGcd(long long a, long long b, long long& p, long long& q) {
    return extGCD(a, b, p, q);
}

// 中国剰余定理
// x % m1 == b1 && x % m2 == b2であるxを計算.
// リターン値を (r, m) とすると解は x ≡  r (mod m) (x % m == r)
// 解なしの場合は (0, -1) をリターン
pair<long long, long long> ChineseRem(long long b1, long long m1, long long b2, long long m2) {
    assert(m1 > 0 && m2 > 0);
    b1 = internal_chinese_rem::normalize_remainder(b1, m1);
    b2 = internal_chinese_rem::normalize_remainder(b2, m2);

    long long p, q;
    long long d = extGCD(m1, m2, p, q);
    if ((b2 - b1) % d != 0) return make_pair(0, -1);

    long long m = m1 * (m2 / d);
    long long tmp = (b2 - b1) / d * p % (m2 / d);
    long long r = internal_chinese_rem::normalize_remainder(b1 + m1 * tmp, m);
    return make_pair(r, m);
}

// 全てのidxに対して、
// x % M[idx] == B[idx] を満たすxを計算.
// リターン値を (r, m) とすると解は x ≡  r (mod m) (x % m == r)
// 解なしの場合は (0, -1) をリターン
pair<long long, long long> ChineseRem(const vector<long long>& B, const vector<long long>& M) {
    assert(B.size() == M.size());
    if (B.empty()) return make_pair(0, -1);
    if (B.size() == 1) return make_pair(internal_chinese_rem::normalize_remainder(B[0], M[0]), M[0]);

    auto p = ChineseRem(B[0], M[0], B[1], M[1]);
    for (size_t i = 2; i < B.size(); i++) {
        if (p.second == -1) return p;
        p = ChineseRem(p.first, p.second, B[i], M[i]);
    }
    return p;
}

// xとnが互いで素でない時、逆元が存在しない場合がある(return -1)
// 素数でないnのもとで、xの逆元を計算する
// x * x**(-1) = 1 (mod n)
// x * t = 1 (mod n) となるtを求める
long long inv_mod(long long x, long long n) {
    assert(n > 0);
    return min_nonnegative_x(x, n, 1).value_or(-1);
}
