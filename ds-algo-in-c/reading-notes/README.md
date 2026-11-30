# 雙書逐章導讀筆記：總地圖

> Thareja《Data Structures Using C》2nd ed.（16 章＋附錄）× CLRS《Introduction to Algorithms》4th ed.（35 章＋附錄）
> 共 **51 章＋2 份附錄摘要＝53 份導讀**，全部完成。製作規格見 [NOTES-BRIEF.md](NOTES-BRIEF.md)。

## 這套筆記是什麼

用來**總複習、建立資料結構與演算法的完整知識樹**，目標是**取代逐頁翻讀原書**。每章一份獨立導讀，讀完應該能說出：這章解決什麼問題、核心觀念與定理、各結構／演算法的取捨與複雜度，以及它在知識樹上的前後位置和本專案哪份 C 實作對應。

- **Thareja**：偏 C 語言實作、記憶體配置圖解、逐步範例。頁碼用**書本印刷頁** `p.XX`（`PDF 頁 = 書頁 + 14`）。
- **CLRS**：偏設計典範、漸近與攤還分析、正確性證明、數學推導。頁碼一律用 `PDF p.XXX`。
- 正文只取自原書，英文引用逐字照抄；書中沒寫的標「書中未提」。跨書對照與本專案連結統一放在每章最後的「知識樹定位與對應」。

### 每章固定結構

1. `# 第 N 章：英文標題（中文）`＋頁碼與詳略（**完整版** 8–14 個重點／**精簡版** 4–7 個重點）
2. **這章在幹嘛**：動機與整章骨架
3. **重點 N**：白話說明＋`原文引用`＋必要時的演算法骨架、圖、表、證明直覺＋「要記住的觀點」
4. **本章總結（原書收尾）**：Thareja 的 *Points to Remember*／CLRS 的 *Chapter Notes*
5. **精選習題／思考題**：3–5 題代表性題目（題號＋頁碼）
6. **我的整理：本章帶走的 N 句話**
7. **知識樹定位與對應**：前置 → 本章 → 延伸、另一本書、本專案 `../../NN-topic/`

---

## 知識樹總地圖

![雙書知識樹總地圖](images/knowledge-tree.png)

圖中 **T** = Thareja 章號、**C** = CLRS 章號、**P** = 本專案資料夾編號（`../NN-topic/`）。四層由下往上堆：

| 層 | 主題群 | 一句話 |
|---|---|---|
| 0 基礎 | C 語言基礎、分析工具 | 會寫 C、會用 $O/\Theta/\Omega$、會解遞迴式、會做機率分析 |
| 1 資料結構 | 線性結構、雜湊、樹與平衡樹、堆積、多路樹、並查集 | 「資料怎麼放」決定「操作多快」 |
| 2 演算法 | 排序與選擇、設計典範、圖論、網路流、字串比對 | 分治／DP／貪婪三大典範＋攤還分析，套到排序、圖、字串 |
| 3 進階與極限 | 選讀專題（平行、線上、矩陣、LP、FFT、數論、ML）、NP 完全與近似 | 知道哪些問題很難，以及難的時候怎麼退而求其次 |

---

## 閱讀路線

### 路線 A：C 實作優先（先 Thareja、再 CLRS 補理論）

適合想先把資料結構「寫得出來」的人。

1. **C 與入門**：[T1](thareja/ch01-introduction-to-c.md) → [T2](thareja/ch02-intro-ds-algo.md) → [T5](thareja/ch05-structures-and-unions.md)
2. **線性結構**：[T3](thareja/ch03-arrays.md) → [T4](thareja/ch04-strings.md) → [T6](thareja/ch06-linked-lists.md) → [T7](thareja/ch07-stacks.md) → [T8](thareja/ch08-queues.md)
3. **樹與堆積**：[T9](thareja/ch09-trees.md) → [T10](thareja/ch10-efficient-binary-trees.md) → [T11](thareja/ch11-multiway-search-trees.md) → [T12](thareja/ch12-heaps.md)
4. **雜湊、排序、圖、檔案**：[T15](thareja/ch15-hashing-and-collision.md) → [T14](thareja/ch14-searching-and-sorting.md) → [T13](thareja/ch13-graphs.md) → [T16](thareja/ch16-files.md) → [附錄](thareja/appendices.md)
5. 之後照路線 C 讀 CLRS，每章對照「另一本書對應」看理論補了什麼。

### 路線 B：雙書並讀（依主題一次讀兩本）

適合總複習：同一個主題先讀 Thareja 的實作與圖解，再讀 CLRS 的證明與分析。見下方[主題對照表](#主題對照表)，由上往下一列一列讀。

### 路線 C：演算法理論主幹（CLRS 依篇章）

1. **Part I 基礎**：[C1](clrs/ch01-role-of-algorithms.md) → [C2](clrs/ch02-getting-started.md) → [C3](clrs/ch03-characterizing-running-times.md) → [C4](clrs/ch04-divide-and-conquer.md) → [C5](clrs/ch05-probabilistic-analysis.md)（數學工具隨時查 [附錄 A–D](clrs/appendices.md)）
2. **Part II 排序**：[C6](clrs/ch06-heapsort.md) → [C7](clrs/ch07-quicksort.md) → [C8](clrs/ch08-sorting-in-linear-time.md) → [C9](clrs/ch09-medians-and-order-statistics.md)
3. **Part III 資料結構**：[C10](clrs/ch10-elementary-data-structures.md) → [C11](clrs/ch11-hash-tables.md) → [C12](clrs/ch12-binary-search-trees.md) → [C13](clrs/ch13-red-black-trees.md)
4. **Part IV 設計與分析技巧**：[C14](clrs/ch14-dynamic-programming.md) → [C15](clrs/ch15-greedy-algorithms.md) → [C16](clrs/ch16-amortized-analysis.md)
5. **Part V 進階資料結構**：[C17](clrs/ch17-augmenting-data-structures.md) → [C18](clrs/ch18-b-trees.md) → [C19](clrs/ch19-disjoint-sets.md)
6. **Part VI 圖論**：[C20](clrs/ch20-elementary-graph-algorithms.md) → [C21](clrs/ch21-minimum-spanning-trees.md) → [C22](clrs/ch22-single-source-shortest-paths.md) → [C23](clrs/ch23-all-pairs-shortest-paths.md) → [C24](clrs/ch24-maximum-flow.md) →（選讀 [C25](clrs/ch25-bipartite-matchings.md)）
7. **Part VII 必讀三章**：[C32](clrs/ch32-string-matching.md) → [C34](clrs/ch34-np-completeness.md) → [C35](clrs/ch35-approximation-algorithms.md)
8. **Part VII 選讀**：[C26](clrs/ch26-parallel-algorithms.md)、[C27](clrs/ch27-online-algorithms.md)、[C28](clrs/ch28-matrix-operations.md)、[C29](clrs/ch29-linear-programming.md)、[C30](clrs/ch30-polynomials-and-fft.md)、[C31](clrs/ch31-number-theoretic-algorithms.md)、[C33](clrs/ch33-machine-learning-algorithms.md)

### 路線 D：一週速複習（只讀完整版的「這章在幹嘛」＋「帶走的 N 句話」）

每章前後兩個區塊各只有幾句話。依路線 B 的順序只讀這兩塊，約 40 份完整版可在一週內掃完，卡住的章再回頭讀重點。

---

## 主題對照表

| 主題 | Thareja | CLRS | 本專案 | 兩書差異一句話 |
|---|---|---|---|---|
| C 語言基礎 | [T1](thareja/ch01-introduction-to-c.md)、[T5](thareja/ch05-structures-and-unions.md) | — | — | CLRS 用偽代碼，不教程式語言 |
| 複雜度與漸近記號 | [T2](thareja/ch02-intro-ds-algo.md) | [C1](clrs/ch01-role-of-algorithms.md)、[C2](clrs/ch02-getting-started.md)、[C3](clrs/ch03-characterizing-running-times.md) | [01](../01-complexity/README.md) | Thareja 給定義與直覺；CLRS 給嚴格定義、迴圈不變量與證明 |
| 遞迴與分治 | [T7](thareja/ch07-stacks.md)（遞迴） | [C4](clrs/ch04-divide-and-conquer.md) | [02](../02-recursion/README.md)、[27](../27-divide-and-conquer/README.md) | CLRS 有代入法、遞迴樹、Master Theorem、Akra-Bazzi |
| 機率分析 | — | [C5](clrs/ch05-probabilistic-analysis.md)、[附錄 C](clrs/appendices.md) | — | Thareja 未涵蓋 |
| 陣列與字串 | [T3](thareja/ch03-arrays.md)、[T4](thareja/ch04-strings.md) | [C10](clrs/ch10-elementary-data-structures.md) | [03](../03-array/README.md)、[04](../04-string/README.md) | Thareja 著重記憶體位址計算與 C 字串操作 |
| 鏈結串列、堆疊、佇列 | [T6](thareja/ch06-linked-lists.md)、[T7](thareja/ch07-stacks.md)、[T8](thareja/ch08-queues.md) | [C10](clrs/ch10-elementary-data-structures.md) | [05](../05-linked-list/README.md)、[06](../06-stack/README.md)、[07](../07-queue/README.md) | Thareja 逐步圖解所有變體；CLRS 一章帶過、重視哨兵與不變量 |
| 雜湊 | [T15](thareja/ch15-hashing-and-collision.md) | [C11](clrs/ch11-hash-tables.md) | [08](../08-hash-table/README.md) | CLRS 有均勻雜湊假設下的期望分析與通用雜湊 |
| 樹與 BST | [T9](thareja/ch09-trees.md)、[T10](thareja/ch10-efficient-binary-trees.md) | [C12](clrs/ch12-binary-search-trees.md) | [15](../15-binary-tree/README.md)、[16](../16-bst/README.md) | Thareja 另含線索樹、表達式樹；CLRS 證明隨機 BST 期望高度 |
| 平衡搜尋樹 | [T10](thareja/ch10-efficient-binary-trees.md)（AVL、紅黑、splay） | [C13](clrs/ch13-red-black-trees.md)、[C17](clrs/ch17-augmenting-data-structures.md) | [17](../17-avl-tree/README.md)、[18](../18-red-black-tree/README.md)、[32](../32-segment-tree/README.md) | CLRS 只講紅黑樹但給完整修復證明，另有擴充（順序統計樹、區間樹） |
| 堆積與堆積排序 | [T12](thareja/ch12-heaps.md) | [C6](clrs/ch06-heapsort.md) | [13](../13-heap/README.md) | Thareja 逐個插入建堆 $O(n \lg n)$；CLRS 由下往上建堆證明 $O(n)$ |
| 多路樹、B 樹、Trie | [T11](thareja/ch11-multiway-search-trees.md) | [C18](clrs/ch18-b-trees.md) | [31](../31-b-tree/README.md)、[19](../19-trie/README.md) | CLRS 以磁碟存取次數分析 B 樹；Trie 只在 Thareja |
| 並查集 | — | [C19](clrs/ch19-disjoint-sets.md) | [22](../22-union-find/README.md) | Thareja 未涵蓋；CLRS 證明 $O(m\,\alpha(n))$ |
| 搜尋與排序 | [T14](thareja/ch14-searching-and-sorting.md) | [C2](clrs/ch02-getting-started.md)、[C7](clrs/ch07-quicksort.md)、[C8](clrs/ch08-sorting-in-linear-time.md)、[C9](clrs/ch09-medians-and-order-statistics.md) | [09](../09-binary-search/README.md)–[12](../12-quick-sort/README.md)、[14](../14-linear-sort/README.md) | CLRS 多了比較排序下界與線性時間選擇 |
| 動態規劃、貪婪、攤還 | — | [C14](clrs/ch14-dynamic-programming.md)、[C15](clrs/ch15-greedy-algorithms.md)、[C16](clrs/ch16-amortized-analysis.md) | [28](../28-dynamic-programming/README.md)、[29](../29-greedy/README.md) | Thareja 未涵蓋設計典範 |
| 圖論 | [T13](thareja/ch13-graphs.md) | [C20](clrs/ch20-elementary-graph-algorithms.md)–[C23](clrs/ch23-all-pairs-shortest-paths.md) | [20](../20-bfs-dfs/README.md)–[26](../26-floyd-warshall/README.md) | Thareja 一章涵蓋表示法、走訪、MST、最短路徑；CLRS 四章附完整正確性證明 |
| 網路流與匹配 | — | [C24](clrs/ch24-maximum-flow.md)、[C25](clrs/ch25-bipartite-matchings.md) | [33](../33-max-flow/README.md) | Thareja 未涵蓋 |
| 字串比對 | [T4](thareja/ch04-strings.md)（暴力） | [C32](clrs/ch32-string-matching.md) | [30](../30-kmp/README.md) | CLRS 推到 Rabin-Karp、自動機、KMP、後綴陣列 |
| 檔案與外部儲存 | [T16](thareja/ch16-files.md) | [C18](clrs/ch18-b-trees.md) | — | Thareja 講檔案組織與索引；CLRS 從 B 樹角度談磁碟 |
| NP 完全與近似 | — | [C34](clrs/ch34-np-completeness.md)、[C35](clrs/ch35-approximation-algorithms.md) | [34](../34-np/README.md) | Thareja 未涵蓋 |
| 選讀專題 | — | [C26](clrs/ch26-parallel-algorithms.md)–[C31](clrs/ch31-number-theoretic-algorithms.md)、[C33](clrs/ch33-machine-learning-algorithms.md) | — | 本專案未實作 |
| 附錄 | [T 附錄 A–F](thareja/appendices.md) | [C 附錄 A–D](clrs/appendices.md) | — | Thareja：C 實務專題；CLRS：數學工具 |

---

## 全章節進度

### Thareja 2nd ed.（PDF 頁 = 書頁 + 14）

| 章 | 導讀 | 書頁 | 檔級 | 圖 | 本專案 |
|---|---|---|---|---|---|
| 01 | [Introduction to C](thareja/ch01-introduction-to-c.md) | p.1–42 | 精簡 | 1 | — |
| 02 | [Introduction to Data Structures and Algorithms](thareja/ch02-intro-ds-algo.md) | p.43–65 | 完整 | 2 | [01](../01-complexity/README.md) |
| 03 | [Arrays](thareja/ch03-arrays.md) | p.66–114 | 完整 | 2 | [03](../03-array/README.md) |
| 04 | [Strings](thareja/ch04-strings.md) | p.115–137 | 完整 | 2 | [04](../04-string/README.md) |
| 05 | [Structures and Unions](thareja/ch05-structures-and-unions.md) | p.138–161 | 精簡 | 1 | — |
| 06 | [Linked Lists](thareja/ch06-linked-lists.md) | p.162–218 | 完整 | 2 | [05](../05-linked-list/README.md) |
| 07 | [Stacks](thareja/ch07-stacks.md) | p.219–252 | 完整 | 2 | [06](../06-stack/README.md)、[02](../02-recursion/README.md) |
| 08 | [Queues](thareja/ch08-queues.md) | p.253–278 | 完整 | 2 | [07](../07-queue/README.md) |
| 09 | [Trees](thareja/ch09-trees.md) | p.279–297 | 完整 | 2 | [15](../15-binary-tree/README.md) |
| 10 | [Efficient Binary Trees](thareja/ch10-efficient-binary-trees.md) | p.298–343 | 完整 | 2 | [16](../16-bst/README.md)、[17](../17-avl-tree/README.md)、[18](../18-red-black-tree/README.md) |
| 11 | [Multi-way Search Trees](thareja/ch11-multiway-search-trees.md) | p.344–360 | 完整 | 2 | [31](../31-b-tree/README.md)、[19](../19-trie/README.md) |
| 12 | [Heaps](thareja/ch12-heaps.md) | p.361–382 | 完整 | 2 | [13](../13-heap/README.md) |
| 13 | [Graphs](thareja/ch13-graphs.md) | p.383–423 | 完整 | 2 | [20](../20-bfs-dfs/README.md)–[26](../26-floyd-warshall/README.md) |
| 14 | [Searching and Sorting](thareja/ch14-searching-and-sorting.md) | p.424–463 | 完整 | 2 | [09](../09-binary-search/README.md)–[14](../14-linear-sort/README.md) |
| 15 | [Hashing and Collision](thareja/ch15-hashing-and-collision.md) | p.464–488 | 完整 | 2 | [08](../08-hash-table/README.md) |
| 16 | [Files and Their Organization](thareja/ch16-files.md) | p.489–504 | 精簡 | 1 | — |
| App | [附錄 A–F](thareja/appendices.md) | p.505–521 | 精簡 | 1 | — |

### CLRS 4th ed.（全採 PDF 頁碼）

| Part | 章 | 導讀 | PDF 頁 | 檔級 | 圖 | 本專案 |
|---|---|---|---|---|---|---|
| I | 01 | [The Role of Algorithms in Computing](clrs/ch01-role-of-algorithms.md) | p.28–43 | 完整 | 2 | — |
| I | 02 | [Getting Started](clrs/ch02-getting-started.md) | p.44–84 | 完整 | 2 | [10](../10-insertion-sort/README.md)、[11](../11-merge-sort/README.md)、[09](../09-binary-search/README.md) |
| I | 03 | [Characterizing Running Times](clrs/ch03-characterizing-running-times.md) | p.85–118 | 完整 | 2 | [01](../01-complexity/README.md) |
| I | 04 | [Divide-and-Conquer](clrs/ch04-divide-and-conquer.md) | p.119–183 | 完整 | 2 | [02](../02-recursion/README.md)、[27](../27-divide-and-conquer/README.md) |
| I | 05 | [Probabilistic Analysis and Randomized Algorithms](clrs/ch05-probabilistic-analysis.md) | p.184–222 | 完整 | 2 | — |
| II | 06 | [Heapsort](clrs/ch06-heapsort.md) | p.229–254 | 完整 | 2 | [13](../13-heap/README.md) |
| II | 07 | [Quicksort](clrs/ch07-quicksort.md) | p.255–283 | 完整 | 2 | [12](../12-quick-sort/README.md) |
| II | 08 | [Sorting in Linear Time](clrs/ch08-sorting-in-linear-time.md) | p.284–311 | 完整 | 2 | [14](../14-linear-sort/README.md) |
| II | 09 | [Medians and Order Statistics](clrs/ch09-medians-and-order-statistics.md) | p.312–338 | 完整 | 2 | — |
| III | 10 | [Elementary Data Structures](clrs/ch10-elementary-data-structures.md) | p.344–367 | 完整 | 2 | [03](../03-array/README.md)、[05](../05-linked-list/README.md)、[06](../06-stack/README.md)、[07](../07-queue/README.md)、[15](../15-binary-tree/README.md) |
| III | 11 | [Hash Tables](clrs/ch11-hash-tables.md) | p.368–417 | 完整 | 2 | [08](../08-hash-table/README.md) |
| III | 12 | [Binary Search Trees](clrs/ch12-binary-search-trees.md) | p.418–441 | 完整 | 2 | [16](../16-bst/README.md)、[19](../19-trie/README.md) |
| III | 13 | [Red-Black Trees](clrs/ch13-red-black-trees.md) | p.442–477 | 完整 | 2 | [17](../17-avl-tree/README.md)、[18](../18-red-black-tree/README.md) |
| IV | 14 | [Dynamic Programming](clrs/ch14-dynamic-programming.md) | p.481–551 | 完整 | 2 | [28](../28-dynamic-programming/README.md) |
| IV | 15 | [Greedy Algorithms](clrs/ch15-greedy-algorithms.md) | p.552–592 | 完整 | 2 | [29](../29-greedy/README.md) |
| IV | 16 | [Amortized Analysis](clrs/ch16-amortized-analysis.md) | p.593–628 | 完整 | 2 | — |
| V | 17 | [Augmenting Data Structures](clrs/ch17-augmenting-data-structures.md) | p.633–654 | 完整 | 2 | [32](../32-segment-tree/README.md)（相關） |
| V | 18 | [B-Trees](clrs/ch18-b-trees.md) | p.655–682 | 完整 | 2 | [31](../31-b-tree/README.md) |
| V | 19 | [Data Structures for Disjoint Sets](clrs/ch19-disjoint-sets.md) | p.683–714 | 完整 | 2 | [22](../22-union-find/README.md) |
| VI | 20 | [Elementary Graph Algorithms](clrs/ch20-elementary-graph-algorithms.md) | p.718–761 | 完整 | 2 | [20](../20-bfs-dfs/README.md)、[21](../21-topological-sort/README.md) |
| VI | 21 | [Minimum Spanning Trees](clrs/ch21-minimum-spanning-trees.md) | p.762–784 | 完整 | 2 | [23](../23-mst/README.md) |
| VI | 22 | [Single-Source Shortest Paths](clrs/ch22-single-source-shortest-paths.md) | p.785–837 | 完整 | 2 | [24](../24-dijkstra/README.md)、[25](../25-bellman-ford/README.md) |
| VI | 23 | [All-Pairs Shortest Paths](clrs/ch23-all-pairs-shortest-paths.md) | p.838–868 | 完整 | 2 | [26](../26-floyd-warshall/README.md) |
| VI | 24 | [Maximum Flow](clrs/ch24-maximum-flow.md) | p.869–910 | 完整 | 2 | [33](../33-max-flow/README.md) |
| VI | 25 | [Matchings in Bipartite Graphs](clrs/ch25-bipartite-matchings.md) | p.911–963 | 精簡 | 1 | — |
| VII | 26 | [Parallel Algorithms](clrs/ch26-parallel-algorithms.md) | p.969–1024 | 精簡 | 1 | — |
| VII | 27 | [Online Algorithms](clrs/ch27-online-algorithms.md) | p.1025–1059 | 精簡 | 1 | — |
| VII | 28 | [Matrix Operations](clrs/ch28-matrix-operations.md) | p.1060–1097 | 精簡 | 1 | — |
| VII | 29 | [Linear Programming](clrs/ch29-linear-programming.md) | p.1098–1131 | 精簡 | 1 | — |
| VII | 30 | [Polynomials and the FFT](clrs/ch30-polynomials-and-fft.md) | p.1132–1163 | 精簡 | 1 | — |
| VII | 31 | [Number-Theoretic Algorithms](clrs/ch31-number-theoretic-algorithms.md) | p.1164–1233 | 精簡 | 1 | — |
| VII | 32 | [String Matching](clrs/ch32-string-matching.md) | p.1234–1292 | 完整 | 2 | [30](../30-kmp/README.md) |
| VII | 33 | [Machine-Learning Algorithms](clrs/ch33-machine-learning-algorithms.md) | p.1293–1342 | 精簡 | 0 | — |
| VII | 34 | [NP-Completeness](clrs/ch34-np-completeness.md) | p.1343–1422 | 完整 | 2 | [34](../34-np/README.md) |
| VII | 35 | [Approximation Algorithms](clrs/ch35-approximation-algorithms.md) | p.1423–1465 | 精簡 | 0 | — |
| VIII | App | [附錄 A–D](clrs/appendices.md) | p.1466–1572 | 精簡 | 0 | — |

---

## 驗收紀錄

- **份數**：`thareja/` 17 份（16 章＋附錄）、`clrs/` 36 份（35 章＋附錄），共 53 份，完整版 39 份、精簡版 14 份。
- **連結**：所有筆記內的相對連結（跨書、本專案 `../../NN-topic/README.md`、圖片 `images/*.png`）都指向實際存在的檔案，檢查結果 0 個斷鏈。
- **圖**：每張 PNG 的源檔都保留在同層 `images/src/`（`.svg` 或 `.puml`）；總地圖源檔是 [`images/src/knowledge-tree.puml`](images/src/knowledge-tree.puml)。
- **圖數**：各章共 92 張 PNG（`thareja/images/`、`clrs/images/`）＋總地圖 1 張。
- **引用比對**：用 `pdftotext` 抽出兩本 PDF 全文，正規化斷行連字號、ligature 與上標（`²`→`2`）後，逐段比對每份筆記 `原文引用` 區塊的英文：
  - CLRS：486 段，484 段直接對上；剩 2 段只差在指數寫法（筆記寫 `n^(1 + sin n)`、`lg^(i) n`）。
  - Thareja：265 段，242 段直接對上；剩 23 段人工抽查，原因都是 PDF 文字層被圖中文字、項目符號（`•` 抽成 `∑`）或 `∞` 抽成 `•` 打斷，不是引文錯誤。
