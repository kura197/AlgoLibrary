# Trie

辺の管理方法が異なる3種類の Trie を用意しています。

| ヘッダ | 型 | 基本操作 | 辞書順の個数検索 |
|---|---|---|---|
| `array.h` | `Trie<char_size, base>` | O(L+1)。新規ノード生成は1個につき O(C) | O((L+1) C) |
| `unordered_map.h` | `UnorderedMapTrie<Key, Hash, Equal>` | 平均・償却 O(L+1) | 提供しない |
| `treap.h` | `TreapTrie<Key, Compare>` | 期待 O((L+1) log(D+1)) | 期待 O((L+1) log(D+1)) |

L は列長、C は配列版の文字種数、D は各ノードが過去に確保した最大出次数です。
キーの比較・コピー・ハッシュを O(1) とします。確保ノード数 V、現在の登録列数 N に対し、
空間は配列版が O(VC+N)、疎な2版が O(V+N) です。
ハッシュ版の計算量は衝突が偏らない場合の平均計算量です。

小さい固定文字集合には配列版、大きな整数などの登録・検索にはハッシュ版、
大きな整数などの辞書順の個数検索も必要なら Treap 版を使います。
配列版は従来の `#include "trie.h"` でも利用できます。

```cpp
#include "trie/array.h"

Trie<26, 'a'> trie;
trie.insert("abc");
int exact = trie.count("abc");  // 1
```

疎な2版は、ラベルの最大値に応じた配列確保を行いません。
列として `vector<Key>`、`string` などの繰り返し走査できる範囲を受け取ります。
`{1, 2, 3}` のような初期化リストや文字列リテラルも渡せます。
char 配列の末尾の終端文字は除き、途中にある `\0` は列の一部として扱います。

```cpp
#include "trie/treap.h"

TreapTrie<long long> trie;
int id = trie.insert({1LL << 60, -7, 42});
trie.insert({1LL << 60, -7, 42});  // 重複も別の登録として数える
trie.insert({});                  // 空列も扱える

int exact = trie.count({1LL << 60, -7, 42});  // 2
int prefix = trie.prefix_count({1LL << 60}); // 2
int less = trie.count_less({1LL << 60, 0});  // 3 (空列を含む)
auto path = trie.get_prefix_nodes({1LL << 60, -7}); // root を含む3ノード
trie.erase({1LL << 60, -7, 42});             // 同じ列の最後の登録を1つ削除
```

## 共通のAPI

- `insert(word)` / `insert(word, word_id)`：列を登録する。疎な2版はIDを返す (配列版は void)。
- `search(word, prefix=false)`：完全一致または前方一致の存在判定。
- `start_with(prefix)` / `starts_with(prefix)`：前方一致の存在判定。
- `count(word)` / `prefix_count(prefix)`：完全一致・前方一致の登録個数。
- `erase(word)`：一致する列を1つ削除する。存在しなければ false。
- `find_node(word)`：対応するノード番号。なければ -1。
- `get_prefix_nodes(word)`：存在する prefix のノード番号を root から順に返す。
- `common_prefix_search(query)`：query の prefix として登録されている列の全ID。
- `count()` / `empty()` / `size()` / `clear()`：登録数、空判定、確保ノード数、全削除。

各ノードの `accept` はその位置で終わる列のID、`common` はその位置を通る登録列数です。
`nodes` と辺コンテナは参照用とし、更新は Trie のAPIを通してください。
削除後も辺とノードは保持し、`find_node`・`get_prefix_nodes` は登録数0のノードも返します。
`clear()` では全てのノード番号を無効化し、IDカウンタも0に戻します。
明示IDと自動IDの扱いは既存の `Trie` と同じで、カウンタは登録ごとに1増加します。

## 辞書順のAPIと比較関数

配列版・Treap版は `count_less(word)` / `count_less_equal(word)` を提供します。
配列版は文字の昇順、Treap版は Compare が定める順序を辞書順に適用します。
真の prefix は長い列より小さいとします。
Treap版は Compare 上で同値のラベルを同じ辺として扱います。
ハッシュ版は Equal で同値を判定します。
全ての個数には重複登録を含みます。

```cpp
TreapTrie<long long, std::greater<long long>> descending;

// 状態を持つ比較関数もコンストラクタに渡せる。
// TreapTrie<Key, Compare> trie(compare);
// 独自ハッシュ関数を使う場合:
// UnorderedMapTrie<Key, CustomHash> trie(custom_hash);
```

各関数の計算量は配列版の `array.h`、疎な2版の共通実装 `detail/basic_trie.h` に記載しています。
