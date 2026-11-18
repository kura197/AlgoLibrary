#pragma once

#include <cstddef>
#include <string_view>
#include <utility>
#include <vector>

namespace sparse_trie_detail {

// 一般の列はそのまま参照する。O(1)
template<class Sequence>
const Sequence& sequence_range(const Sequence& word) { return word; }

// 文字列リテラルなどの末尾の終端文字は列に含めない。途中の '\0' は保持する。
// 終端文字のない char 配列は全要素を扱う。O(1)
template<std::size_t N>
std::string_view sequence_range(const char (&word)[N]) {
    return {word, N > 0 && word[N - 1] == '\0' ? N - 1 : N};
}

struct Edge {
    int to;
    int count = 0;  // この辺を通る登録列の個数
};

// Children が辺の保存方法を担当する。辞書順のAPIは OrderedTrie で追加する。
// L := 列長、D := 最大確保出次数、V := 確保ノード数、N := 登録列数、K := 出力ID数。
// 以下の B は辺の検索・追加・重み更新の計算量 (hash: 平均償却 O(1)、
// treap: 期待 O(log(D+1)))。キーの操作は O(1) とする。
// 削除済みの辺・ノードも再利用のため保持する。空間 O(V + N)。
template<class Key, class Children>
struct BasicTrie {
    struct Node {
        Children next;
        std::vector<int> accept;
        int common = 0;

        // 空の辺コンテナの設定をコピーする。O(1)
        explicit Node(const Children& prototype) : next(prototype) {}
    };

    std::vector<Node> nodes;
    static constexpr int root = 0;
    int next_word_id = 0;

    // O(1)。比較関数・ハッシュ関数の設定は prototype に保持する。
    explicit BasicTrie(Children children = Children{}) : prototype(std::move(children)) {
        nodes.emplace_back(prototype);
    }

    // ID とともに列を登録し、その ID を返す。重複・空列も登録できる。
    // O((L+1)B)。自動IDのカウンタは明示IDの値によらず登録ごとに1増える。
    template<class Sequence = std::vector<Key>>
    int insert(const Sequence& word, int word_id) {
        int v = root;
        ++nodes[v].common;
        for (const auto& element : sequence_range(word)) {
            const Key key = element;
            int to = nodes[v].next.find(key);
            if (to == -1) {
                to = size();
                nodes[v].next.insert(key, to);
                // nodes の再確保をまたいでノードへの参照を保持しない。
                nodes.emplace_back(prototype);
            }
            nodes[v].next.add(key, 1);
            v = to;
            ++nodes[v].common;
        }
        nodes[v].accept.push_back(word_id);
        ++next_word_id;
        return word_id;
    }

    // 挿入順 (0始まり) の ID で登録する。O((L+1)B)
    // 明示IDと併用する場合、自動IDと重複しないよう利用側で管理すること。
    template<class Sequence = std::vector<Key>>
    int insert(const Sequence& word) {
        return insert(word, next_word_id);
    }

    // 列に対応するノード番号。存在しなければ -1。O((L+1)B)
    // 登録数0の削除済みノードも返す。root は常に存在する。
    template<class Sequence = std::vector<Key>>
    int find_node(const Sequence& word) const {
        int v = root;
        for (const auto& element : sequence_range(word)) {
            v = nodes[v].next.find(Key(element));
            if (v == -1) return -1;
        }
        return v;
    }

    // root から、一致した各 prefix のノード番号を返す。O((L+1)B)
    // 存在しない辺で打ち切る。削除済みノードも返し、必ず root を含む。
    template<class Sequence = std::vector<Key>>
    std::vector<int> get_prefix_nodes(const Sequence& word) const {
        std::vector<int> result{root};
        int v = root;
        for (const auto& element : sequence_range(word)) {
            v = nodes[v].next.find(Key(element));
            if (v == -1) break;
            result.push_back(v);
        }
        return result;
    }

    // 完全一致。prefix=true なら前方一致。O((L+1)B)
    template<class Sequence = std::vector<Key>>
    bool search(const Sequence& word, bool prefix = false) const {
        const int v = find_node(word);
        return v != -1 && (prefix ? nodes[v].common > 0 : !nodes[v].accept.empty());
    }

    // 指定した prefix の登録列があるか。O((L+1)B)
    template<class Sequence = std::vector<Key>>
    bool start_with(const Sequence& prefix) const { return search(prefix, true); }

    // start_with と同じ。O((L+1)B)
    template<class Sequence = std::vector<Key>>
    bool starts_with(const Sequence& prefix) const { return start_with(prefix); }

    // 完全一致の登録個数。O((L+1)B)
    template<class Sequence = std::vector<Key>>
    int count(const Sequence& word) const {
        const int v = find_node(word);
        return v == -1 ? 0 : static_cast<int>(nodes[v].accept.size());
    }

    // prefix を持つ登録列の個数。O((L+1)B)
    template<class Sequence = std::vector<Key>>
    int prefix_count(const Sequence& prefix) const {
        const int v = find_node(prefix);
        return v == -1 ? 0 : nodes[v].common;
    }

    // 一致する列を1つ削除する (同じ列では最後の登録から削除)。
    // 存在しなければ false。辺・ノード番号を保持する。O((L+1)B)
    template<class Sequence = std::vector<Key>>
    bool erase(const Sequence& word) {
        std::vector<int> path{root};
        int v = root;
        for (const auto& element : sequence_range(word)) {
            v = nodes[v].next.find(Key(element));
            if (v == -1) return false;
            path.push_back(v);
        }
        if (nodes[v].accept.empty()) return false;
        nodes[v].accept.pop_back();
        for (int id : path) --nodes[id].common;
        int i = 0;
        for (const auto& element : sequence_range(word)) {
            nodes[path[i++]].next.add(Key(element), -1);
        }
        return true;
    }

    // query の prefix として登録された全列の ID を返す。
    // 空列から短い prefix 順、同じ列では登録順。O((L+1)B + K)
    template<class Sequence = std::vector<Key>>
    std::vector<int> common_prefix_search(const Sequence& query) const {
        std::vector<int> result = nodes[root].accept;
        int v = root;
        for (const auto& element : sequence_range(query)) {
            v = nodes[v].next.find(Key(element));
            if (v == -1 || nodes[v].common == 0) break;
            result.insert(result.end(), nodes[v].accept.begin(), nodes[v].accept.end());
        }
        return result;
    }

    // 現在の登録列数 (重複を含む)。O(1)
    int count() const { return nodes[root].common; }

    // 登録列がないか。O(1)
    bool empty() const { return count() == 0; }

    // 確保ノード数 (root と削除済みノードを含む)。O(1)
    int size() const { return static_cast<int>(nodes.size()); }

    // 全登録・ノードを削除し、自動IDを0に戻す。設定は保持する。O(V + N)
    void clear() {
        nodes.clear();
        nodes.emplace_back(prototype);
        next_word_id = 0;
    }

private:
    Children prototype;  // 常に空。各ノードに同じ設定を渡すために保持する。
};

template<class Key, class Children>
struct OrderedTrie : BasicTrie<Key, Children> {
    using BasicTrie<Key, Children>::BasicTrie;

    // Compare の辞書順で value より小さい登録列数。重複も数える。
    // treap: 期待 O((L+1)log(D+1))。真の prefix は元の列より小さい。
    template<class Sequence = std::vector<Key>>
    int count_less(const Sequence& value) const {
        int result = 0;
        int v = this->root;
        for (const auto& element : sequence_range(value)) {
            const Key key = element;
            result += static_cast<int>(this->nodes[v].accept.size());
            result += this->nodes[v].next.count_less(key);
            v = this->nodes[v].next.find(key);
            if (v == -1) return result;
        }
        return result;
    }

    // Compare の辞書順で value 以下の登録列数。計算量は count_less と同じ。
    template<class Sequence = std::vector<Key>>
    int count_less_equal(const Sequence& value) const {
        return count_less(value) + this->count(value);
    }
};

}  // namespace sparse_trie_detail
