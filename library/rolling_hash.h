#pragma once
// https://github.com/kura197/AlgoLibrary/blob/main/library/rolling_hash.h

#include <algorithm>
#include <cassert>
#include <deque>
#include <string>
#include <vector>

using namespace std;

const long long MOD1 = 1000000007LL;
const long long MOD2 = 1000000009LL;
const long long B1 = 1000003LL;
const long long B2 = 1000033LL;

struct Hash {
    long long h1, h2;
    Hash(long long h1 = 0, long long h2 = 0) : h1(h1), h2(h2) {}
    bool operator==(const Hash& other) const {
        return h1 == other.h1 && h2 == other.h2;
    }
    bool operator!=(const Hash& other) const {
        return !(*this == other);
    }
};

long long mod_norm(long long x, long long mod){
    x %= mod;
    if(x < 0) x += mod;
    return x;
}

// 蟻p332
// 文字列検索 O(b.length())
// aはbに含まれているか？
bool contain(string a, string b){
    int al = a.length();
    int bl = b.length();
    if(al > bl) return false;

    // Bのal乗を計算
    Hash t(1, 1);
    for(int i = 0; i < al; i++){
        t.h1 = t.h1 * B1 % MOD1;
        t.h2 = t.h2 * B2 % MOD2;
    }

    // aとbの最初のal文字に関するハッシュ値を計算
    Hash ah, bh;
    for(int i = 0; i < al; i++){
        long long ac = static_cast<unsigned char>(a[i]) + 1;
        long long bc = static_cast<unsigned char>(b[i]) + 1;
        ah.h1 = (ah.h1 * B1 + ac) % MOD1;
        ah.h2 = (ah.h2 * B2 + ac) % MOD2;
        bh.h1 = (bh.h1 * B1 + bc) % MOD1;
        bh.h2 = (bh.h2 * B2 + bc) % MOD2;
    }

    // bの場所を1ずつ進めながらハッシュ値をチェック
    for(int i = 0; i + al <= bl; i++){
        if(ah == bh) return true;
        if(i + al < bl){
            long long add = static_cast<unsigned char>(b[i+al]) + 1;
            long long del = static_cast<unsigned char>(b[i]) + 1;
            bh.h1 = mod_norm((bh.h1 * B1 + add) - del * t.h1, MOD1);
            bh.h2 = mod_norm((bh.h2 * B2 + add) - del * t.h2, MOD2);
        }
    }

    return false;
}


// aの末尾とbの先頭を何文字重ねることができるか
int overlap(string a, string b){
    int al = a.length();
    int bl = b.length();
    int ans = 0;
    Hash ah, bh, t(1, 1);
    for(int i = 1; i <= min(al, bl); i++){
        long long ac = static_cast<unsigned char>(a[al-i]) + 1;
        long long bc = static_cast<unsigned char>(b[i-1]) + 1;
        ah.h1 = (ah.h1 + ac * t.h1) % MOD1;
        ah.h2 = (ah.h2 + ac * t.h2) % MOD2;
        bh.h1 = (bh.h1 * B1 + bc) % MOD1;
        bh.h2 = (bh.h2 * B2 + bc) % MOD2;
        if(ah == bh) ans = i;
        t.h1 = t.h1 * B1 % MOD1;
        t.h2 = t.h2 * B2 % MOD2;
    }
    return ans;
}




//////////////////////////////////

/// hash function
Hash get_hash(const vector<long long>& vec){
    Hash hash;
    for(auto x : vec){
        hash.h1 = (hash.h1 * B1 + mod_norm(x, MOD1)) % MOD1;
        hash.h2 = (hash.h2 * B2 + mod_norm(x, MOD2)) % MOD2;
    }
    return hash;
}

/////////////////////////////////

template<long long Mod1 = MOD1, long long Mod2 = MOD2>
struct RollingHashValue {
    Hash hash;
    int len;

    RollingHashValue(Hash hash = Hash(), int len = 0) : hash(hash), len(len) {}

    bool operator==(const RollingHashValue& other) const {
        return hash == other.hash && len == other.len;
    }

    bool operator!=(const RollingHashValue& other) const {
        return !(*this == other);
    }
};

// 2 Mod のハッシュで列の両端への追加・削除と連結を行う。
// Mod1, Mod2 は異なる素数を使う。基数は B1, B2 を各 Mod で正規化して固定する。
// B1 が Mod1 の倍数、または B2 が Mod2 の倍数となる組合せは使用できない。
// 負の値も扱え、deque と pop の戻り値は正規化前の元の値を保持する。
// 同じ Mod の組合せであれば、どのインスタンスの値も比較・連結できる。
// 空間 O(N)。累乗表は、一度必要になった最大の長さまで保持する。
// 使用例:
//   RollingDequeHash<> hash;  // 標準の Mod と基数
//   hash.push_back('a' + 1);
//   hash.push_front('b' + 1);
//   auto value = hash.get();  // value.hash.h1, value.hash.h2, value.len
//   RollingDequeHash<998244353LL, 1000000007LL> custom;
template<long long Mod1 = MOD1, long long Mod2 = MOD2>
struct RollingDequeHash {
    static_assert(Mod1 > 1 && Mod2 > 1 && Mod1 != Mod2,
                  "RollingDequeHash: use two distinct prime moduli");
    using Value = RollingHashValue<Mod1, Mod2>;

    static constexpr long long base1 = B1 % Mod1;
    static constexpr long long base2 = B2 % Mod2;
    static_assert(base1 != 0 && base2 != 0,
                  "RollingDequeHash: fixed bases must be nonzero modulo each modulus");
    Hash inv_base;
    mutable vector<Hash> pow_base;

    deque<long long> dq;
    Value value;

    // 固定基数で空の列を構築する。O(log Mod1 + log Mod2)
    RollingDequeHash() {
        inv_base = Hash(modinv(base1, Mod1), modinv(base2, Mod2));
        pow_base.emplace_back(1, 1);
    }

    // a^e mod mod。mod > 1、e >= 0。O(log(e + 1))
    static long long modpow(long long a, long long e, long long mod) {
        assert(mod > 1 && e >= 0);
        a = mod_norm(a, mod);
        long long r = 1;
        while (e > 0) {
            if (e & 1) r = add_product(r, a, 0, mod);
            a = add_product(a, a, 0, mod);
            e >>= 1;
        }
        return r;
    }

    // 素数 mod における逆元。a は mod の倍数でないこと。O(log mod)
    static long long modinv(long long a, long long mod) {
        assert(mod > 1 && mod_norm(a, mod) != 0);
        return modpow(a, mod - 2, mod);
    }

    // n 乗までの累乗表を用意する。O(新しく追加する要素数 + 1)
    void ensure_pow(int n) const {
        assert(n >= 0);
        while ((int)pow_base.size() <= n) {
            const Hash last = pow_base.back();
            pow_base.emplace_back(
                add_product(last.h1, base1, 0, Mod1),
                add_product(last.h2, base2, 0, Mod2));
        }
    }

    // O(1)
    int size() const {
        return value.len;
    }

    // O(1)
    bool empty() const {
        return dq.empty();
    }

    // 2つのハッシュと長さを返す。O(1)
    Value get() const {
        return value;
    }

    // 2つのハッシュのみを返す。O(1)
    Hash get_hash() const {
        return value.hash;
    }

    // left + right の値を返す。自身の列は変更しない。
    // 累乗表が準備済みなら O(1)、未準備なら表の追加要素数に比例する。
    Value concat(const Value& left, const Value& right) const {
        assert(left.len >= 0 && right.len >= 0);
        ensure_pow(right.len);
        return {
            Hash(add_product(left.hash.h1, pow_base[right.len].h1, right.hash.h1, Mod1),
                 add_product(left.hash.h2, pow_base[right.len].h2, right.hash.h2, Mod2)),
            left.len + right.len
        };
    }

    // 自身 + other の値を返す。計算量は上記と同じ。
    Value concat(const RollingDequeHash& other) const {
        return concat(value, other.value);
    }

    // 末尾に追加する。償却 O(1)
    void push_back(long long x) {
        value.hash.h1 = add_product(value.hash.h1, base1, mod_norm(x, Mod1), Mod1);
        value.hash.h2 = add_product(value.hash.h2, base2, mod_norm(x, Mod2), Mod2);
        value.len++;
        dq.push_back(x);
        ensure_pow(size());
    }

    // 先頭に追加する。償却 O(1)
    void push_front(long long x) {
        ensure_pow(size());
        value.hash.h1 = add_product(mod_norm(x, Mod1), pow_base[size()].h1, value.hash.h1, Mod1);
        value.hash.h2 = add_product(mod_norm(x, Mod2), pow_base[size()].h2, value.hash.h2, Mod2);
        value.len++;
        dq.push_front(x);
        ensure_pow(size());
    }

    // 末尾を削除し、追加時の元の値を返す。空の列には使用しない。O(1)
    long long pop_back() {
        assert(!empty());
        long long x = dq.back();
        dq.pop_back();

        value.hash.h1 = add_product(
            mod_norm(value.hash.h1 - mod_norm(x, Mod1), Mod1), inv_base.h1, 0, Mod1);
        value.hash.h2 = add_product(
            mod_norm(value.hash.h2 - mod_norm(x, Mod2), Mod2), inv_base.h2, 0, Mod2);
        value.len--;

        return x;
    }

    // 先頭を削除し、追加時の元の値を返す。空の列には使用しない。O(1)
    long long pop_front() {
        assert(!empty());
        long long x = dq.front();
        dq.pop_front();

        value.len--;
        ensure_pow(size());
        value.hash.h1 = mod_norm(value.hash.h1
            - add_product(mod_norm(x, Mod1), pow_base[size()].h1, 0, Mod1), Mod1);
        value.hash.h2 = mod_norm(value.hash.h2
            - add_product(mod_norm(x, Mod2), pow_base[size()].h2, 0, Mod2), Mod2);

        return x;
    }

    // 長さ・2つのハッシュを比較する。O(1)
    bool operator==(const RollingDequeHash& other) const {
        return value == other.value;
    }

    // O(1)
    bool operator!=(const RollingDequeHash& other) const {
        return !(*this == other);
    }

private:
    // 正規化された非負の a, b, c から (a*b+c) mod mod を計算する。O(1)
    static long long add_product(long long a, long long b, long long c, long long mod) {
        return static_cast<long long>((static_cast<__int128>(a) * b + c) % mod);
    }
};
