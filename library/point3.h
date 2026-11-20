#pragma once
// https://github.com/kura197/AlgoLibrary/blob/main/library/point3.h

#include <cassert>
#include <cmath>

#include "detail/point_traits.h"

// 3次元座標。座標の加減算・定数倍は T、内積・外積・長さの2乗は calc_type を使う。
// calc_type: 32bit以下の整数 -> long long、その他の整数 -> __int128、実数 -> long double。
// 各型の表現範囲内で使用する。cross の戻り値は Point3<calc_type>。
// 例: Point3<long long> a{1, 2, 3}; Point3<double> b{1.5, 2.5, 3.5};
template<class T = long long>
struct Point3 {
    static_assert(point_detail::is_coordinate_v<T>, "Point3<T>: T must be a numeric type");
    using value_type = T;
    using calc_type = point_detail::calculation_t<T>;

    T x{}, y{}, z{};

    friend Point3 operator+(Point3 a, const Point3& b) { return a += b; }
    friend Point3 operator-(Point3 a, const Point3& b) { return a -= b; }
    friend Point3 operator-(const Point3& a) { return {T(-a.x), T(-a.y), T(-a.z)}; }
    friend Point3 operator*(Point3 a, T k) { return a *= k; }
    friend Point3 operator*(T k, Point3 a) { return a *= k; }

    Point3& operator+=(const Point3& b) { x += b.x; y += b.y; z += b.z; return *this; }
    Point3& operator-=(const Point3& b) { x -= b.x; y -= b.y; z -= b.z; return *this; }
    Point3& operator*=(T k) { x *= k; y *= k; z *= k; return *this; }

    friend bool operator==(const Point3& a, const Point3& b) {
        return a.x == b.x && a.y == b.y && a.z == b.z;
    }
    friend bool operator!=(const Point3& a, const Point3& b) { return !(a == b); }
};

// 内積。O(1)
template<class T>
typename Point3<T>::calc_type dot(const Point3<T>& a, const Point3<T>& b) {
    using C = typename Point3<T>::calc_type;
    return C(a.x) * C(b.x) + C(a.y) * C(b.y) + C(a.z) * C(b.z);
}

// 外積。各成分を calc_type で保持する。O(1)
template<class T>
Point3<typename Point3<T>::calc_type> cross(const Point3<T>& a, const Point3<T>& b) {
    using C = typename Point3<T>::calc_type;
    return {
        C(a.y) * C(b.z) - C(a.z) * C(b.y),
        C(a.z) * C(b.x) - C(a.x) * C(b.z),
        C(a.x) * C(b.y) - C(a.y) * C(b.x)
    };
}

// 長さの2乗。O(1)
template<class T>
typename Point3<T>::calc_type norm2(const Point3<T>& a) { return dot(a, a); }

// 長さ。整数型で2乗せず実数に変換して求める。O(1)
template<class T>
long double norm(const Point3<T>& a) {
    return std::hypot(static_cast<long double>(a.x), static_cast<long double>(a.y),
                      static_cast<long double>(a.z));
}

namespace point_detail {

// 角度計算用の実数座標に変換する。O(1)
template<class T>
Point3<long double> real_point(const Point3<T>& p) {
    return {static_cast<long double>(p.x), static_cast<long double>(p.y),
            static_cast<long double>(p.z)};
}

}  // namespace point_detail

// 2ベクトルのなす角 [0, pi]。角度計算は long double で行う。O(1)
template<class T>
long double get_radian(const Point3<T>& a, const Point3<T>& b) {
    const auto ar = point_detail::real_point(a);
    const auto br = point_detail::real_point(b);
    return std::atan2(norm(cross(ar, br)), dot(ar, br));
}

// 2ベクトルのなす角 [0, 180]。O(1)
template<class T>
long double get_degree(const Point3<T>& a, const Point3<T>& b) {
    return get_radian(a, b) * 180.0L / std::acos(-1.0L);
}

// 3点 A, B, C の角 ABC。座標の差も long double で計算する。O(1)
template<class T>
long double angle_radian(const Point3<T>& a, const Point3<T>& b, const Point3<T>& c) {
    const auto ar = point_detail::real_point(a);
    const auto br = point_detail::real_point(b);
    const auto cr = point_detail::real_point(c);
    return get_radian(ar - br, cr - br);
}

// 角 ABC を度数法で返す。O(1)
template<class T>
long double angle_degree(const Point3<T>& a, const Point3<T>& b, const Point3<T>& c) {
    return angle_radian(a, b, c) * 180.0L / std::acos(-1.0L);
}

// 非零の法線 normal から見た a から b への有向角 [-pi, pi]。
// a, b は normal に垂直な平面内のベクトルとする。法線の長さは正規化する。O(1)
template<class T>
long double get_signed_radian(const Point3<T>& a, const Point3<T>& b, const Point3<T>& normal) {
    const auto ar = point_detail::real_point(a);
    const auto br = point_detail::real_point(b);
    const auto nr = point_detail::real_point(normal);
    const long double length = norm(nr);
    assert(length > 0);
    return std::atan2(dot(nr, cross(ar, br)) / length, dot(ar, br));
}

// 法線 normal から見た有向角を度数法で返す。O(1)
template<class T>
long double get_signed_degree(const Point3<T>& a, const Point3<T>& b, const Point3<T>& normal) {
    return get_signed_radian(a, b, normal) * 180.0L / std::acos(-1.0L);
}
