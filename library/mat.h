#pragma once
// https://github.com/kura197/AlgoLibrary/blob/main/library/mat.h

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>

using namespace std;

namespace internal_mat {

template<class T, class = void>
struct has_val_method : false_type {};

template<class T>
struct has_val_method<T, void_t<decltype(declval<const T&>().val())>> : true_type {};

template<class T>
struct Arithmetic {
    static T zero() { return T(0); }
    static T one() { return T(1); }

    template<class U>
    static void add_assign(T& a, U&& b) { a += std::forward<U>(b); }

    static decltype(auto) mul(const T& a, const T& b) { return a * b; }
};

template<class T, int Id, bool Maximize>
struct Tropical {
    static_assert(std::is_integral_v<T> && sizeof(T) <= 8,
                  "MinPlus and MaxPlus require an integer type of at most 64 bits");
    static_assert(!Maximize || std::is_signed_v<T>, "MaxPlus requires a signed integer type");

    static T zero() { return unreachable; }
    static T one() { return T(0); }

    static void add_assign(T& a, T b) {
        if constexpr (Maximize) a = std::max(a, b);
        else a = std::min(a, b);
    }

    static T mul(T a, T b) {
        if (a == unreachable || b == unreachable) return unreachable;
        using Wide = std::conditional_t<(sizeof(T) <= 4), long long, __int128_t>;
        const Wide sum = static_cast<Wide>(a) + b;
        if constexpr (Maximize) assert(sum > unreachable && sum <= std::numeric_limits<T>::max());
        else assert(sum >= std::numeric_limits<T>::lowest() && sum < unreachable);
        return static_cast<T>(sum);
    }

protected:
    static void set_unreachable(T value) {
        if constexpr (Maximize) assert(value < T(0));
        else assert(value > T(0));
        unreachable = value;
    }

private:
    inline static T unreachable = Maximize ? std::numeric_limits<T>::lowest() : std::numeric_limits<T>::max();
};

}  // namespace internal_mat

// INF は T と Id が同じ行列で共用する。変更する場合は行列の作成前に設定する。
// 中間結果も含め、有限値は [lowest(), INF) に収まること。
template<class T, int Id = 0>
struct MinPlus : internal_mat::Tropical<T, Id, false> {
    static T inf() { return MinPlus::zero(); }
    static void set_inf(T value) { MinPlus::set_unreachable(value); }
};

// NEG_INF は T と Id が同じ行列で共用する。変更する場合は行列の作成前に設定する。
// 中間結果も含め、有限値は (NEG_INF, max()] に収まること。
template<class T, int Id = 0>
struct MaxPlus : internal_mat::Tropical<T, Id, true> {
    static T neg_inf() { return MaxPlus::zero(); }
    static void set_neg_inf(T value) { MaxPlus::set_unreachable(value); }
};

template<class T>
struct Vector {
    vector<T> data;

    Vector() = default;
    explicit Vector(int n) : data(n) {}
    Vector(int n, const T& value) : data(n, value) {}
    explicit Vector(vector<T> values) : data(std::move(values)) {}

    int size() const {
        return (int)data.size();
    }

    T& operator[](int i) {
        return data[i];
    }

    const T& operator[](int i) const {
        return data[i];
    }

    void print(ostream& os = cout) const {
        for (int i = 0; i < size(); i++) {
            if (i) os << ' ';
            if constexpr (internal_mat::has_val_method<T>::value) {
                os << data[i].val();
            } else {
                os << data[i];
            }
        }
        os << '\n';
    }

    template<class Printer>
    void print_with(Printer printer, ostream& os = cout) const {
        for (int i = 0; i < size(); i++) {
            if (i) os << ' ';
            printer(os, data[i]);
        }
        os << '\n';
    }
};

template<class T, class Ops = internal_mat::Arithmetic<T>>
struct Matrix {
    vector<Vector<T>> data;

    Matrix() = default;
    Matrix(int height, int width) : data(height, default_row(width)) {}
    Matrix(int height, int width, const T& value) : data(height, Vector<T>(width, value)) {}
    explicit Matrix(vector<Vector<T>> values) : data(std::move(values)) {}

    int height() const {
        return (int)data.size();
    }

    int width() const {
        return data.empty() ? 0 : data[0].size();
    }

    Vector<T>& operator[](int i) {
        return data[i];
    }

    const Vector<T>& operator[](int i) const {
        return data[i];
    }

    static Matrix identity(int n) {
        Matrix ret(n, n, Ops::zero());
        for (int i = 0; i < n; i++) ret[i][i] = Ops::one();
        return ret;
    }

    void print(ostream& os = cout) const {
        for (const auto& row : data) row.print(os);
    }

    template<class Printer>
    void print_with(Printer printer, ostream& os = cout) const {
        for (const auto& row : data) row.print_with(printer, os);
    }

private:
    static Vector<T> default_row(int width) {
        if constexpr (std::is_same_v<Ops, internal_mat::Arithmetic<T>>) return Vector<T>(width);
        else return Vector<T>(width, Ops::zero());
    }
};

template<class T = long long, int Id = 0>
using MinPlusMatrix = Matrix<T, MinPlus<T, Id>>;

template<class T = long long, int Id = 0>
using MaxPlusMatrix = Matrix<T, MaxPlus<T, Id>>;

template<class T, class Ops>
Matrix<T, Ops> mat_mul(const Matrix<T, Ops>& a, const Matrix<T, Ops>& b) {
    assert(a.width() == b.height());
    Matrix<T, Ops> c(a.height(), b.width(), Ops::zero());
    for (int i = 0; i < a.height(); i++) {
        for (int k = 0; k < a.width(); k++) {
            for (int j = 0; j < b.width(); j++) {
                Ops::add_assign(c[i][j], Ops::mul(a[i][k], b[k][j]));
            }
        }
    }
    return c;
}

template<class T, class Ops>
Vector<T> mat_mul(const Matrix<T, Ops>& a, const Vector<T>& b) {
    assert(a.width() == b.size());
    Vector<T> c(a.height(), Ops::zero());
    for (int i = 0; i < a.height(); i++) {
        for (int j = 0; j < b.size(); j++) {
            Ops::add_assign(c[i], Ops::mul(a[i][j], b[j]));
        }
    }
    return c;
}

template<class T, class Ops>
Matrix<T, Ops> mat_pow(Matrix<T, Ops> a, long long n) {
    assert(a.height() == a.width());
    Matrix<T, Ops> ret = Matrix<T, Ops>::identity(a.height());
    while (n > 0) {
        if (n & 1) ret = mat_mul(ret, a);
        n >>= 1;
        if (n > 0) a = mat_mul(a, a);
    }
    return ret;
}
