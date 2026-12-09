#pragma once
// https://github.com/kura197/AlgoLibrary/blob/main/library/unique_list.h

#include <functional>
#include <iterator>
#include <list>
#include <memory>
#include <optional>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace internal_indexed_list {

template<class T, bool AllowDuplicates, class Hash, class KeyEqual>
class IndexedList {
public:
    // N は要素数。計算量では要素のコピー・破棄とハッシュ・等値比較を O(1) とする。
    // MultiList に渡すイテレータはこのリストの有効なイテレータ（end() を含む）とする。
    using const_iterator = typename std::list<T>::const_iterator;
    using iterator = const_iterator;
    using size_type = typename std::list<T>::size_type;

    // UniqueList は値で操作し、挿入の成否を返す。同じ値があれば挿入は失敗する。
    // MultiList はイテレータで操作し、挿入したイテレータを返す（失敗時は end()）。
    using position_type = std::conditional_t<AllowDuplicates, const_iterator, T>;
    using insert_result = std::conditional_t<AllowDuplicates, const_iterator, bool>;
    using neighbor_result = std::conditional_t<AllowDuplicates, const_iterator, std::optional<T>>;

    // 既定のハッシュ・等値比較で空のリストを作る。O(1)
    IndexedList() = default;

    // 指定したハッシュ・等値比較で空のリストを作る。O(1)
    explicit IndexedList(const Hash& hash, const KeyEqual& equal = KeyEqual{}) : index_(0, hash, equal) {}

    // 順序を保って other を複製する。平均 O(other.size())
    IndexedList(const IndexedList& other) : IndexedList(other.index_.hash_function(), other.index_.key_eq()) {
        reserve(other.index_.size());
        for (const auto& value : other) push_back(value);
    }

    // 現在の要素を other の複製に置き換える。平均 O(N + other.size())
    IndexedList& operator=(const IndexedList& other) {
        if (this != &other) {
            IndexedList copy(other);
            swap_contents(copy);
        }
        return *this;
    }

    // other の要素を引き継ぎ、other を空にする。O(1)
    IndexedList(IndexedList&& other) : IndexedList(other.index_.hash_function(), other.index_.key_eq()) {
        swap_contents(other);
    }

    // 現在の要素を破棄して other の要素を引き継ぎ、other を空にする。O(N)
    // 自己ムーブ代入は何もしない。O(1)
    IndexedList& operator=(IndexedList&& other) {
        if (this != &other) {
            IndexedList moved(std::move(other));
            swap_contents(moved);
        }
        return *this;
    }

    // 先頭のイテレータを返す。空なら end()。O(1)
    const_iterator begin() const { return values_.begin(); }

    // 末尾の次を指すイテレータを返す。O(1)
    const_iterator end() const { return values_.end(); }

    // 要素がなければ true を返す。O(1)
    bool empty() const { return values_.empty(); }

    // 重複を含めた要素数を返す。O(1)
    size_type size() const { return values_.size(); }

    // 全要素を削除する。O(N)
    void clear() {
        index_.clear();
        values_.clear();
    }

    // 異なる値を distinct_values 個登録できるように値の索引を予約する。
    // 再ハッシュ時は平均 O(現在の異なる値の数 + 新しいバケット数)。
    void reserve(size_type distinct_values) { index_.reserve(distinct_values); }

    // value のイテレータを返す。複数なら任意の1個、なければ end()。平均 O(1)
    const_iterator find(const T& value) const {
        const auto found = index_.find(value);
        if (found == index_.end()) return end();
        if constexpr (AllowDuplicates) return found->second.begin()->second;
        else return found->second;
    }

    // value の全イテレータを返す。順序は未規定。該当数を k として平均 O(1 + k)
    std::vector<const_iterator> find_all(const T& value) const {
        const auto found = index_.find(value);
        if (found == index_.end()) return {};
        if constexpr (AllowDuplicates) {
            std::vector<const_iterator> result;
            result.reserve(found->second.size());
            for (const auto& entry : found->second) result.push_back(entry.second);
            return result;
        } else {
            return {found->second};
        }
    }

    // value が1個以上あれば true を返す。平均 O(1)
    bool contains(const T& value) const { return index_.find(value) != index_.end(); }

    // value の出現回数を返す。平均 O(1)
    size_type count(const T& value) const {
        const auto found = index_.find(value);
        if (found == index_.end()) return 0;
        if constexpr (AllowDuplicates) return found->second.size();
        else return 1;
    }

    // 先頭に value を挿入する。平均償却 O(1)
    insert_result push_front(const T& value) { return insertion_result(insert_at(begin(), value)); }

    // 末尾に value を挿入する。平均償却 O(1)
    insert_result push_back(const T& value) { return insertion_result(insert_at(end(), value)); }

    // anchor の直前に value を挿入する。anchor がなければ挿入は失敗する。平均償却 O(1)
    insert_result insert_before(const position_type& anchor, const T& value) {
        const auto pos = position(anchor);
        return insertion_result(pos == end() ? end() : insert_at(pos, value));
    }

    // anchor の直後に value を挿入する。anchor がなければ挿入は失敗する。平均償却 O(1)
    insert_result insert_after(const position_type& anchor, const T& value) {
        const auto pos = position(anchor);
        return insertion_result(pos == end() ? end() : insert_at(std::next(pos), value));
    }

    // element を1個削除する。存在しなければ false を返す。平均 O(1)
    bool erase(const position_type& element) {
        const auto pos = position(element);
        if (pos == end()) return false;
        const auto found = index_.find(*pos);
        if constexpr (AllowDuplicates) {
            found->second.erase(std::addressof(*pos));
            if (found->second.empty()) index_.erase(found);
        } else {
            index_.erase(found);
        }
        values_.erase(pos);
        return true;
    }

    // value をすべて削除し、削除数を返す。該当数を k として平均 O(1 + k)
    size_type erase_all(const T& value) {
        const auto found = index_.find(value);
        if (found == index_.end()) return 0;
        size_type removed = 1;
        if constexpr (AllowDuplicates) {
            removed = found->second.size();
            for (const auto& entry : found->second) values_.erase(entry.second);
        } else {
            values_.erase(found->second);
        }
        index_.erase(found);
        return removed;
    }

    // element の直前を返す。element や直前がなければ UniqueList は std::nullopt、MultiList は end()。
    // UniqueList は平均 O(1)、MultiList は O(1)。
    neighbor_result prev(const position_type& element) const {
        const auto pos = position(element);
        return neighbor(pos == begin() || pos == end() ? end() : std::prev(pos));
    }

    // element の直後を返す。element や直後がなければ UniqueList は std::nullopt、MultiList は end()。
    // UniqueList は平均 O(1)、MultiList は O(1)。
    neighbor_result next(const position_type& element) const {
        const auto pos = position(element);
        return neighbor(pos == end() ? end() : std::next(pos));
    }

    // element を anchor の直前へ移す。両方存在すれば true を返す。
    // UniqueList は平均 O(1)、MultiList は O(1)。
    bool move_before(const position_type& element, const position_type& anchor) {
        const auto from = position(element);
        const auto to = position(anchor);
        if (from == end() || to == end()) return false;
        values_.splice(to, values_, from);
        return true;
    }

    // element を anchor の直後へ移す。両方存在すれば true を返す。
    // UniqueList は平均 O(1)、MultiList は O(1)。
    bool move_after(const position_type& element, const position_type& anchor) {
        const auto from = position(element);
        const auto to = position(anchor);
        if (from == end() || to == end()) return false;
        values_.splice(std::next(to), values_, from);
        return true;
    }

private:
    // 要素のアドレスは挿入・移動で変わらない。同値の要素もアドレスで区別する。
    using Occurrences = std::unordered_map<const T*, const_iterator>;
    using IndexEntry = std::conditional_t<AllowDuplicates, Occurrences, const_iterator>;

    std::list<T> values_;
    std::unordered_map<T, IndexEntry, Hash, KeyEqual> index_;

    void swap_contents(IndexedList& other) {
        index_.swap(other.index_);
        values_.swap(other.values_);
    }

    const_iterator position(const position_type& element) const {
        if constexpr (AllowDuplicates) return element;
        else return find(element);
    }

    insert_result insertion_result(const_iterator pos) const {
        if constexpr (AllowDuplicates) return pos;
        else return pos != end();
    }

    neighbor_result neighbor(const_iterator pos) const {
        if constexpr (AllowDuplicates) return pos;
        else {
            if (pos == end()) return std::nullopt;
            return *pos;
        }
    }

    const_iterator insert_at(const_iterator pos, const T& value) {
        const auto [found, new_key] = index_.try_emplace(value);
        if constexpr (!AllowDuplicates) {
            if (!new_key) return end();
        }
        auto inserted = end();
        try {
            inserted = values_.insert(pos, value);
            if constexpr (AllowDuplicates) found->second.emplace(std::addressof(*inserted), inserted);
            else found->second = inserted;
        } catch (...) {
            if (inserted != end()) values_.erase(inserted);
            if (new_key) index_.erase(found);
            throw;
        }
        return inserted;
    }
};

}  // namespace internal_indexed_list

// 通常の更新と検索は平均 O(1)。挿入・移動で既存要素のイテレータは無効にならない。
template<class T, class Hash = std::hash<T>, class KeyEqual = std::equal_to<T>>
using UniqueList = internal_indexed_list::IndexedList<T, false, Hash, KeyEqual>;

template<class T, class Hash = std::hash<T>, class KeyEqual = std::equal_to<T>>
using MultiList = internal_indexed_list::IndexedList<T, true, Hash, KeyEqual>;
