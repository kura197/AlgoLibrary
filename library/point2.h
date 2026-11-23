#pragma once
// https://github.com/kura197/AlgoLibrary/blob/main/library/point2.h

#include <algorithm>
#include <cassert>
#include <cmath>
#include <numeric>
#include <vector>

#include "detail/point_traits.h"

// 2次元座標。座標の加減算・定数倍は T、内積・外積・面積は calc_type で計算する。
// calc_type: 32bit以下の整数 -> long long、その他の整数 -> __int128、実数 -> long double。
// 各型の表現範囲内で使用する。実数の比較には自動で EPS を適用しない。
// 例: Point2<long long> a{1, 2}; Point2<long double> b{1.5L, 2.5L};
template<class T = long long>
struct Point2 {
    static_assert(point_detail::is_coordinate_v<T>, "Point2<T>: T must be a numeric type");
    using value_type = T;
    using calc_type = point_detail::calculation_t<T>;

    T x{}, y{};

    friend Point2 operator+(Point2 a, const Point2& b) { return a += b; }
    friend Point2 operator-(Point2 a, const Point2& b) { return a -= b; }
    friend Point2 operator-(const Point2& a) { return {T(-a.x), T(-a.y)}; }
    friend Point2 operator*(Point2 a, T k) { return a *= k; }
    friend Point2 operator*(T k, Point2 a) { return a *= k; }

    Point2& operator+=(const Point2& b) { x += b.x; y += b.y; return *this; }
    Point2& operator-=(const Point2& b) { x -= b.x; y -= b.y; return *this; }
    Point2& operator*=(T k) { x *= k; y *= k; return *this; }

    friend bool operator<(const Point2& a, const Point2& b) {
        if (a.x != b.x) return a.x < b.x;
        return a.y < b.y;
    }
    friend bool operator==(const Point2& a, const Point2& b) {
        return a.x == b.x && a.y == b.y;
    }
    friend bool operator!=(const Point2& a, const Point2& b) { return !(a == b); }
};

// 外積。O(1)
template<class T>
typename Point2<T>::calc_type cross(const Point2<T>& a, const Point2<T>& b) {
    using C = typename Point2<T>::calc_type;
    return C(a.x) * C(b.y) - C(a.y) * C(b.x);
}

// 3点について、ベクトル ab と ac の外積。差を求める前に計算型へ拡張する。O(1)
template<class T>
typename Point2<T>::calc_type cross(const Point2<T>& a, const Point2<T>& b,
                                   const Point2<T>& c) {
    using C = typename Point2<T>::calc_type;
    return (C(b.x) - C(a.x)) * (C(c.y) - C(a.y))
         - (C(b.y) - C(a.y)) * (C(c.x) - C(a.x));
}

// 内積。O(1)
template<class T>
typename Point2<T>::calc_type dot(const Point2<T>& a, const Point2<T>& b) {
    using C = typename Point2<T>::calc_type;
    return C(a.x) * C(b.x) + C(a.y) * C(b.y);
}

namespace point_detail {

// from -> to のベクトル。差を計算する前に計算型に変換する。O(1)
template<class T>
Point2<calculation_t<T>> difference(const Point2<T>& from, const Point2<T>& to) {
    using C = calculation_t<T>;
    return {C(to.x) - C(from.x), C(to.y) - C(from.y)};
}

// 距離・射影計算用の実数座標に変換する。O(1)
template<class T>
Point2<long double> real_point(const Point2<T>& p) {
    return {static_cast<long double>(p.x), static_cast<long double>(p.y)};
}

}  // namespace point_detail

// 非零ベクトル a, b が平行か。同じ向き・逆向きの両方を含む。O(1)
template<class T>
bool is_parallel(const Point2<T>& a, const Point2<T>& b) {
    assert((a.x != 0 || a.y != 0) && (b.x != 0 || b.y != 0));
    return cross(a, b) == 0;
}

// 直線 ab, cd が平行か。同一直線も true。a != b, c != d が必要。O(1)
template<class T>
bool is_parallel(const Point2<T>& a, const Point2<T>& b,
                 const Point2<T>& c, const Point2<T>& d) {
    assert(a != b && c != d);
    return is_parallel(point_detail::difference(a, b), point_detail::difference(c, d));
}

// 非零ベクトル a, b が直交するか。O(1)
template<class T>
bool is_orthogonal(const Point2<T>& a, const Point2<T>& b) {
    assert((a.x != 0 || a.y != 0) && (b.x != 0 || b.y != 0));
    return dot(a, b) == 0;
}

// 直線 ab, cd が直交するか。a != b, c != d が必要。O(1)
template<class T>
bool is_orthogonal(const Point2<T>& a, const Point2<T>& b,
                   const Point2<T>& c, const Point2<T>& d) {
    assert(a != b && c != d);
    return is_orthogonal(point_detail::difference(a, b), point_detail::difference(c, d));
}

// 有向直線 ab に対して c が左側なら1、右側なら-1、共線なら0。
// a == b の場合も0を返す。O(1)
template<class T>
int orientation(const Point2<T>& a, const Point2<T>& b, const Point2<T>& c) {
    const auto value = cross(a, b, c);
    return (value > 0) - (value < 0);
}

// AOJ CGL_1_C と同じ5分類。a != b が必要。O(1)
// 1: 左側 (COUNTER_CLOCKWISE)、-1: 右側 (CLOCKWISE)
// 2: a より後方 (ONLINE_BACK)、-2: b より前方 (ONLINE_FRONT)
// 0: 線分 ab 上 (端点を含む、ON_SEGMENT)
template<class T>
int ccw(const Point2<T>& a, const Point2<T>& b, const Point2<T>& c) {
    assert(a != b);
    const int side = orientation(a, b, c);
    if (side != 0) return side;
    // 共線なら座標の辞書順も直線に沿って単調。積や距離の2乗は不要。
    if (a < b) {
        if (c < a) return 2;
        if (b < c) return -2;
    } else {
        if (a < c) return 2;
        if (c < b) return -2;
    }
    return 0;
}

// p が線分 ab 上にあるか (端点を含む)。a == b なら p == a のときだけ true。
// O(1)。共線判定に加え、両座標の範囲を調べる。
template<class T>
bool on_segment(const Point2<T>& a, const Point2<T>& b, const Point2<T>& p) {
    return orientation(a, b, p) == 0
        && std::min(a.x, b.x) <= p.x && p.x <= std::max(a.x, b.x)
        && std::min(a.y, b.y) <= p.y && p.y <= std::max(a.y, b.y);
}

enum class PointLocation {
    Outside,
    Boundary,
    Inside,
};

// p と三角形 abc の位置関係。頂点の時計回り・反時計回りの両方に対応する。
// 共線・頂点重複の退化三角形では、辺上なら Boundary、それ以外は Outside。
// O(1)。実数の判定も厳密比較で行う (EPS の自動適用なし)。
template<class T>
PointLocation point_in_triangle(const Point2<T>& a, const Point2<T>& b,
                                const Point2<T>& c, const Point2<T>& p) {
    const int side = orientation(a, b, c);
    if (side == 0) {
        return on_segment(a, b, p) || on_segment(b, c, p) || on_segment(c, a, p)
            ? PointLocation::Boundary : PointLocation::Outside;
    }
    const int ab = orientation(a, b, p);
    const int bc = orientation(b, c, p);
    const int ca = orientation(c, a, p);
    if ((ab != 0 && ab != side) || (bc != 0 && bc != side) || (ca != 0 && ca != side)) {
        return PointLocation::Outside;
    }
    return ab == 0 || bc == 0 || ca == 0 ? PointLocation::Boundary : PointLocation::Inside;
}

// 長さの2乗。O(1)
template<class T>
typename Point2<T>::calc_type norm2(const Point2<T>& a) { return dot(a, a); }

// 長さ。整数型で2乗せず実数に変換して求める。O(1)
template<class T>
long double norm(const Point2<T>& a) {
    return std::hypot(static_cast<long double>(a.x), static_cast<long double>(a.y));
}

// p から直線 ab までの距離。a != b が必要 (線分への距離ではない)。O(1)
// 分子の外積は calc_type、除算・平方根は long double で計算する。
template<class T>
long double distance_to_line(const Point2<T>& a, const Point2<T>& b, const Point2<T>& p) {
    assert(a != b);
    const long double area = static_cast<long double>(cross(a, b, p));
    return std::abs(area) / norm(point_detail::difference(a, b));
}

// p の直線 ab への正射影。戻り値は実数座標。a != b が必要。O(1)
// 座標差を計算型で求めた後、long double で内積・除算を計算する。
template<class T>
Point2<long double> projection(const Point2<T>& a, const Point2<T>& b, const Point2<T>& p) {
    assert(a != b);
    const auto direction = point_detail::real_point(point_detail::difference(a, b));
    const auto offset = point_detail::real_point(point_detail::difference(a, p));
    const long double length = norm(direction);
    const Point2<long double> unit{direction.x / length, direction.y / length};
    return point_detail::real_point(a) + unit * dot(offset, unit);
}

// 直線 ab に関して p を反射した点。戻り値は実数座標。a != b が必要。O(1)
template<class T>
Point2<long double> reflection(const Point2<T>& a, const Point2<T>& b, const Point2<T>& p) {
    return projection(a, b, p) * 2.0L - point_detail::real_point(p);
}

// 使用例 (判定関数の座標型は全引数で揃える):
//   Point2<long long> a{0, 0}, b{4, 0}, c{0, 4}, p{1, 1};
//   int side = orientation(a, b, p);              // 1 (左側)
//   int relation = ccw(a, b, Point2<long long>{5, 0}); // -2 (前方)
//   bool on = on_segment(a, b, p);                // false
//   auto location = point_in_triangle(a, b, c, p); // PointLocation::Inside
//   long double distance = distance_to_line(a, b, p); // 1
//   auto foot = projection(a, b, p);              // (1, 0)
//   auto mirror = reflection(a, b, p);            // (1, -1)

// 原点を先頭に、正のx軸から反時計回りで比較する。
// 同じ偏角では原点に近い点を先にする。O(1)
template<class T>
bool cmp(const Point2<T>& a, const Point2<T>& b) {
    using C = typename Point2<T>::calc_type;
    const bool az = a.x == 0 && a.y == 0;
    const bool bz = b.x == 0 && b.y == 0;
    if (az != bz) return az;
    if (az) return false;
    const int ah = C(a.y) < 0 || (a.y == 0 && C(a.x) < 0);
    const int bh = C(b.y) < 0 || (b.y == 0 && C(b.x) < 0);
    if (ah != bh) return ah < bh;
    const C cr = cross(a, b);
    if (cr != 0) return cr > 0;
    return norm2(a) < norm2(b);
}

// points を偏角順にソートし、元の添字 -> ソート後の添字の対応を返す。
// 戻り値 position[i] は、呼び出し前の points[i] の移動先 (0始まり)。
// 同順位の要素は元の順序を保つ。同じ座標の点も別々に対応付ける。
// 時間 O(N log N)、追加空間 O(N)。戻り値が不要なら無視してよい。
// 例: points = {{0,1}, {-1,0}, {1,0}, {0,0}} のとき position = {2,3,1,0}。
template<class T>
std::vector<int> argument_sort(std::vector<Point2<T>>& points) {
    const int n = static_cast<int>(points.size());
    std::vector<int> order(n);
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int lhs, int rhs) {
        if (cmp(points[lhs], points[rhs])) return true;
        if (cmp(points[rhs], points[lhs])) return false;
        return lhs < rhs;
    });

    std::vector<int> position(n);
    std::vector<Point2<T>> sorted;
    sorted.reserve(n);
    for (int i = 0; i < n; ++i) {
        position[order[i]] = i;
        sorted.push_back(points[order[i]]);
    }
    points.swap(sorted);
    return position;
}

// a から b への有向角 [-pi, pi]。角度計算は long double で行う。O(1)
template<class T>
long double get_radian(const Point2<T>& a, const Point2<T>& b) {
    const Point2<long double> ar{static_cast<long double>(a.x), static_cast<long double>(a.y)};
    const Point2<long double> br{static_cast<long double>(b.x), static_cast<long double>(b.y)};
    return std::atan2(cross(ar, br), dot(ar, br));
}

// a から b への有向角 [-180, 180]。O(1)
template<class T>
long double get_degree(const Point2<T>& a, const Point2<T>& b) {
    return get_radian(a, b) * 180.0L / std::acos(-1.0L);
}

// 多角形の符号付き2倍面積 (反時計回りが正)。空なら0。O(N)
template<class T>
typename Point2<T>::calc_type signed_area2(const std::vector<Point2<T>>& polygon) {
    using C = typename Point2<T>::calc_type;
    C result = 0;
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        result += cross(polygon[i], polygon[(i + 1) % polygon.size()]);
    }
    return result;
}

// 多角形の2倍面積 (非負)。空なら0。O(N)
template<class T>
typename Point2<T>::calc_type polygon_area2(const std::vector<Point2<T>>& polygon) {
    const auto area = signed_area2(polygon);
    return area < 0 ? -area : area;
}

// 格子多角形の境界上の格子点数。整数座標専用。O(N log M)
// M は座標差の絶対値の最大値 (1以上として評価)。
template<class T>
typename Point2<T>::calc_type lattice_points_on_polygon(const std::vector<Point2<T>>& polygon) {
    static_assert(point_detail::is_integer_v<T>, "lattice_points_on_polygon: integer coordinates required");
    using C = typename Point2<T>::calc_type;
    C boundary = 0;
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const auto& a = polygon[i];
        const auto& b = polygon[(i + 1) % polygon.size()];
        boundary += point_detail::gcd(C(b.x) - C(a.x), C(b.y) - C(a.y));
    }
    return boundary;
}

// Pickの定理による内部の格子点数。退化していない単純な格子多角形に使う。
// 整数座標専用。O(N log M)
template<class T>
typename Point2<T>::calc_type lattice_points_inside_polygon(const std::vector<Point2<T>>& polygon) {
    static_assert(point_detail::is_integer_v<T>, "lattice_points_inside_polygon: integer coordinates required");
    return (polygon_area2(polygon) - lattice_points_on_polygon(polygon) + 2) / 2;
}

// Pickの定理による内部または境界上の格子点数。非退化な単純格子多角形用。
// 整数座標専用。O(N log M)
template<class T>
typename Point2<T>::calc_type lattice_points_on_or_inside_polygon(
    const std::vector<Point2<T>>& polygon) {
    static_assert(point_detail::is_integer_v<T>, "lattice_points_on_or_inside_polygon: integer coordinates required");
    return (polygon_area2(polygon) + lattice_points_on_polygon(polygon) + 2) / 2;
}

// 点集合の凸包を反時計回り順に返す。始点の重複なし、辞書順最小の点から開始。
// include_collinear=true なら辺上の全点を残す。全点共線なら辞書順で1回ずつ返す。
// O(N log N)、空間 O(N)
template<class T>
std::vector<Point2<T>> convex_hull(std::vector<Point2<T>> points, bool include_collinear = false) {
    std::sort(points.begin(), points.end());
    points.erase(std::unique(points.begin(), points.end()), points.end());
    if (points.size() <= 1) return points;
    if (include_collinear && std::all_of(points.begin(), points.end(), [&](const auto& p) {
        return cross(points.front(), points.back(), p) == 0;
    })) return points;

    std::vector<Point2<T>> lower, upper;
    for (const auto& p : points) {
        while (lower.size() >= 2) {
            const auto cr = cross(lower[lower.size() - 2], lower.back(), p);
            if (include_collinear ? cr < 0 : cr <= 0) lower.pop_back();
            else break;
        }
        lower.push_back(p);
    }
    for (auto it = points.rbegin(); it != points.rend(); ++it) {
        while (upper.size() >= 2) {
            const auto cr = cross(upper[upper.size() - 2], upper.back(), *it);
            if (include_collinear ? cr < 0 : cr <= 0) upper.pop_back();
            else break;
        }
        upper.push_back(*it);
    }
    lower.pop_back();
    upper.pop_back();
    lower.insert(lower.end(), upper.begin(), upper.end());
    return lower;
}
