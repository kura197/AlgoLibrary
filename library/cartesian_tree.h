#pragma once
// https://github.com/kura197/AlgoLibrary/blob/main/library/cartesian_tree.h

#include <cassert>
#include <functional>
#include <utility>
#include <vector>

#include "graph.h"

// 配列の添字を頂点番号とする Cartesian Tree。
// 中間順巡回が 0, 1, ..., N-1 となり、親が子より Compare の順序で優先される。
// デフォルトは最小値が根。同値 (比較で区別できない値) は左の添字を優先する。
// Compare は狭義弱順序を満たすこと。比較を O(1) として構築 O(N)、空間 O(N)。
// 入力配列は保持しない。構築に再帰を使わないため、単調列でもスタックを消費しない。
// 親・子・区間などの配列は参照用。変更時は init() で再構築する。
//
// 使用例: 配列の区間最小値を木の構造として表現する。
//   std::vector<long long> a{3, 1, 4, 1, 5};
//   CartesianTree<long long> tree(a);
//   // tree.root == 1。同値の最小値では左側を選ぶ。
//   auto [l, r] = tree.subtree_range(3);  // [2, 5)
//   CartesianTree<long long, std::greater<long long>> max_tree(a);
//   Graph graph = tree.to_graph();  // 無向木。既存の LCA(graph, tree.root) などに渡せる。
//   // u <= v のとき、LCA(u, v) は a[u..v] の最小値の左端の添字に等しい。
//   // 空の木では root == -1。LCA の構築は空でない場合に行うこと。
template<class T, class Compare = std::less<T>>
struct CartesianTree {
    int root = -1;
    std::vector<int> parent;       // 根の親は -1
    std::vector<int> left, right;  // 左右の子。存在しなければ -1
    std::vector<int> depth;        // 根からの辺数
    std::vector<int> subtree_l, subtree_r;  // 部分木の添字区間 [l, r)
    // 根・左部分木・右部分木の順の先行順巡回。
    // 逆順に処理すると、全ての子を親より先に処理できる (木DP用)。
    std::vector<int> order;
    Compare compare;

    // 空の木を作る。O(1) (Compare の構築を除く)
    CartesianTree() = default;

    // 配列から構築する。状態を持つ比較関数も指定できる。O(N)
    explicit CartesianTree(const std::vector<T>& values, Compare comp = Compare{})
        : compare(std::move(comp)) {
        init(values);
    }

    // 現在の比較関数を使って再構築する。O(N)
    void init(const std::vector<T>& values) {
        const int n = static_cast<int>(values.size());
        root = -1;
        parent.assign(n, -1);
        left.assign(n, -1);
        right.assign(n, -1);
        depth.assign(n, 0);
        subtree_l.resize(n);
        subtree_r.resize(n);
        order.clear();
        order.reserve(n);
        if (n == 0) return;

        // スタックには根から最も右の頂点までの経路を保持する。
        // 各頂点の push/pop は高々1回なので、全体で O(N)。
        std::vector<int> stack;
        stack.reserve(n);
        for (int v = 0; v < n; ++v) {
            int last = -1;
            while (!stack.empty() && compare(values[v], values[stack.back()])) {
                last = stack.back();
                stack.pop_back();
            }
            if (!stack.empty()) {
                parent[v] = stack.back();
                right[stack.back()] = v;
            }
            if (last != -1) {
                left[v] = last;
                parent[last] = v;
            }
            stack.push_back(v);
        }
        root = stack.front();

        // 明示的なスタックで深さと先行順巡回を求める。
        stack.clear();
        stack.push_back(root);
        while (!stack.empty()) {
            const int v = stack.back();
            stack.pop_back();
            order.push_back(v);
            if (right[v] != -1) {
                depth[right[v]] = depth[v] + 1;
                stack.push_back(right[v]);
            }
            if (left[v] != -1) {
                depth[left[v]] = depth[v] + 1;
                stack.push_back(left[v]);
            }
        }
        for (int i = n - 1; i >= 0; --i) {
            const int v = order[i];
            subtree_l[v] = left[v] == -1 ? v : subtree_l[left[v]];
            subtree_r[v] = right[v] == -1 ? v + 1 : subtree_r[right[v]];
        }
    }

    // 頂点数。O(1)
    int size() const { return static_cast<int>(parent.size()); }

    // 空の木か。O(1)
    bool empty() const { return parent.empty(); }

    // v を根とする部分木の添字区間 [l, r)。O(1)
    std::pair<int, int> subtree_range(int v) const {
        check_vertex(v);
        return {subtree_l[v], subtree_r[v]};
    }

    // v を根とする部分木の頂点数 (v 自身を含む)。O(1)
    int subtree_size(int v) const {
        check_vertex(v);
        return subtree_r[v] - subtree_l[v];
    }

    // u が v の祖先か。u == v も true。O(1)
    bool is_ancestor(int u, int v) const {
        check_vertex(u);
        check_vertex(v);
        return subtree_l[u] <= v && v < subtree_r[u];
    }

    // 辺重み1の Graph に変換する。デフォルトは無向木。
    // directed=true なら親から子への有向辺だけを張る。O(N)
    Graph to_graph(bool directed = false) const {
        Graph graph(size());
        for (int v = 0; v < size(); ++v) {
            if (parent[v] == -1) continue;
            if (directed) graph.add_directed_edge(parent[v], v);
            else graph.add_edge(parent[v], v);
        }
        return graph;
    }

private:
    // 頂点番号を検査する。O(1)
    void check_vertex(int v) const {
        assert(0 <= v && v < size());
        (void)v;
    }
};
