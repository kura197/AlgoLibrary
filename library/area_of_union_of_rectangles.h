#pragma once
// https://github.com/kura197/AlgoLibrary/blob/main/library/area_of_union_of_rectangles.h

#include <algorithm>
#include <cstddef>
#include <vector>

// x は右向き、y は下向きに増加する。top は上端、bottom は下端。
struct AxisAlignedRectangle {
    long long left, top, right, bottom;
};

namespace internal_rectangle_union {

inline unsigned long long span(long long left, long long right) {
    // left <= right。符号付き整数の差が表現範囲を超える場合も扱う。
    return static_cast<unsigned long long>(right) - static_cast<unsigned long long>(left);
}

class CoveredLengthTree {
public:
    explicit CoveredLengthTree(const std::vector<long long>& coordinates)
        : ys(coordinates), segment_count(static_cast<int>(ys.size()) - 1),
          cover(4 * static_cast<std::size_t>(segment_count)), length(cover.size()) {}

    void add(int top, int bottom, int delta) {
        add(1, 0, segment_count, top, bottom, delta);
    }

    unsigned long long covered_length() const { return length[1]; }

private:
    const std::vector<long long>& ys;
    int segment_count;
    std::vector<int> cover;
    std::vector<unsigned long long> length;

    void add(std::size_t node, int left, int right, int top, int bottom, int delta) {
        if (top <= left && right <= bottom) {
            cover[node] += delta;
        } else {
            const int mid = left + (right - left) / 2;
            if (top < mid) add(2 * node, left, mid, top, bottom, delta);
            if (mid < bottom) add(2 * node + 1, mid, right, top, bottom, delta);
        }

        // cover は、このノード全体を覆う区間のうち、このノードで更新された個数。
        if (cover[node] > 0) length[node] = span(ys[left], ys[right]);
        else if (right - left == 1) length[node] = 0;
        else length[node] = length[2 * node] + length[2 * node + 1];
    }
};

}  // namespace internal_rectangle_union

// [left, right) × [top, bottom) の和集合の面積。空の長方形は無視する。
// 面積は long long の範囲内とする。時間 O(N log N)、空間 O(N)。
inline long long area_of_union_of_rectangles(const std::vector<AxisAlignedRectangle>& rectangles) {
    struct Event {
        long long x;
        int top, bottom, delta;
    };

    std::vector<long long> ys;
    ys.reserve(2 * rectangles.size());
    for (const auto& [left, top, right, bottom] : rectangles) {
        if (left >= right || top >= bottom) continue;
        ys.push_back(top);
        ys.push_back(bottom);
    }
    if (ys.empty()) return 0;

    std::sort(ys.begin(), ys.end());
    ys.erase(std::unique(ys.begin(), ys.end()), ys.end());

    std::vector<Event> events;
    events.reserve(2 * rectangles.size());
    for (const auto& [left, top, right, bottom] : rectangles) {
        if (left >= right || top >= bottom) continue;
        const int top_index = static_cast<int>(std::lower_bound(ys.begin(), ys.end(), top) - ys.begin());
        const int bottom_index = static_cast<int>(std::lower_bound(ys.begin(), ys.end(), bottom) - ys.begin());
        events.push_back({left, top_index, bottom_index, 1});
        events.push_back({right, top_index, bottom_index, -1});
    }
    std::sort(events.begin(), events.end(), [](const Event& a, const Event& b) { return a.x < b.x; });

    internal_rectangle_union::CoveredLengthTree active(ys);
    unsigned long long area = 0;
    long long previous_x = events.front().x;
    for (const auto& event : events) {
        area += internal_rectangle_union::span(previous_x, event.x) * active.covered_length();
        active.add(event.top, event.bottom, event.delta);
        previous_x = event.x;
    }
    return static_cast<long long>(area);
}
