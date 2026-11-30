# 第 21 章：Minimum Spanning Trees（最小生成樹）

> 對應原書 PDF p.762–784｜**完整版**

## 這章在幹嘛

在連通、無向、帶權重的圖裡，如何挑出最省總成本的邊把所有頂點連起來（且不形成多餘的環）？這就是**最小生成樹（Minimum Spanning Tree, MST）**問題，也是第 15 章**貪婪演算法（Greedy Algorithms）**最經典的實戰舞台。

整章結構異常精練，只有兩節卻把「統一理論 → 雙演算法實作 → 複雜度優化」一氣呵成：

1. **通用建樹與安全邊理論（21.1）**：先寫出抽象框架 `GENERIC-MST`，用**割（Cut）**、**尊重（Respect）**與**輕邊（Light Edge）**證明核心的 **Theorem 21.1（安全邊定理）**，再導出直接驅動兩大演算法的 **Corollary 21.2**。
2. **兩大經典實作（21.2）**：
   - **Kruskal 演算法**：邊導向，維護一片森林，靠**排序 + Disjoint-Set（第 19 章）**合併連通分量，時間 $O(E \lg V)$。
   - **Prim 演算法**：頂點導向，從根節點長出單一棵樹，靠 **Min-Priority Queue（第 6 章）**維護樹外頂點的最小連樹邊權，Binary Heap 版 $O(E \lg V)$、Fibonacci Heap 版可壓到 $O(E + V \lg V)$。

---

## 重點 1：MST 問題建模與命名澄清（導言）

CLRS 以**電子電路佈線**開場：要讓 $n$ 根元件接腳等電位，只需 $n - 1$ 條導線，並希望總線長最短（PDF p.762）。形式化為：
- 輸入：連通（connected）、無向（undirected）圖 $G = (V, E)$，每條邊 $(u, v) \in E$ 附有實數權重 $w(u, v) \in \mathbb{R}$。
- 目標：找一個**無環（acyclic）**邊子集 $T \subseteq E$，連通所有頂點，且最小化總權重
  $$w(T) = \sum_{(u, v) \in T} w(u, v)$$

> **原文引用（PDF p.762）**
> "Since T is acyclic and connects all of the vertices, it must form a tree, which we call a spanning tree since it “spans” the graph G. We call the problem of determining the tree T the minimum-spanning-tree problem."

兩個容易忽略的細節：
1. **命名縮寫（Footnote 1，PDF p.784）**："minimum spanning tree" 其實是 *minimum-weight spanning tree* 的簡稱——並不是要「最小化邊數」，因為圖 $G$ 的任何生成樹都固定恰好有 $|V| - 1$ 條邊（Theorem B.2）。
2. **MST 不一定唯一（Fig. 21.1，PDF p.763）**：書中貫穿全章的 9 頂點範例圖總權重為 37，把樹邊 $(b, c)$（權重 8）換成 $(a, h)$（權重 8）會得到另一棵總權重同樣為 37 的 MST。

> **原文引用（PDF p.784）**
> "The phrase “minimum spanning tree” is a shortened form of the phrase “minimum-weight spanning tree.” There is no point in minimizing the number of edges in T, since all spanning trees have exactly |V| − 1 edges by Theorem B.2 on page 1169."

此外，本章專注於樹的「邊集」視角，因此用邊集 $T$ 代表樹時，預設其頂點就是與 $T$ 中某條邊相連的頂點（PDF p.763）。

**要記住的觀點**：MST 最小化的是「總邊權」而非邊數；只要邊權有平手，MST 就可能不只一棵，但最小總權重唯一。

---

## 重點 2：通用框架 `GENERIC-MST` 與安全邊迴圈不變量（21.1）

Kruskal 與 Prim 看起來作法截然不同，但 CLRS 用一個只有 5 行的抽象演算法 `GENERIC-MST` 將兩者收束為同一個貪婪框架——**每次往集合 $A$ 加一條邊**（PDF p.764）：

```text
GENERIC-MST(G, w)
1  A = Ø
2  while A does not form a spanning tree
3      find an edge (u, v) that is safe for A
4      A = A ∪ {(u, v)}
5  return A
```

它靠一條極簡的**迴圈不變量（Loop Invariant）**撐起正確性：

> **原文引用（PDF p.764）**
> "Prior to each iteration, A is a subset of some minimum spanning tree."

能維持這個不變量的邊稱為**安全邊（safe edge）**：

> **原文引用（PDF p.764）**
> "Each step determines an edge (u, v) that the procedure can add to A without violating this invariant, in the sense that A ∪ {(u, v)} is also a subset of a minimum spanning tree. We call such an edge a safe edge for A, since it can be added safely to A while maintaining the invariant."

三段式驗證（PDF p.764）：
- **Initialization（初始）**：$A = \emptyset$ 顯然是任何 MST 的子集。
- **Maintenance（維持）**：每輪只加入對 $A$ 安全的邊，不變量必然維持（且只要 $A$ 還不是完整生成樹，$A$ 就是某棵 MST $T$ 的真子集，故安全邊**必然存在**）。
- **Termination（終止）**：迴圈結束時 $A$ 已構成生成樹且仍為某棵 MST 的子集，因此 $A$ 本身就是 MST。

**幾何視角（PDF p.766–767）**：執行途中，$G_A = (V, A)$ 永遠是一片**森林（forest）**，每個連通分量都是一棵樹。起初 $A = \emptyset$ 時共有 $|V|$ 棵單點樹；因為加入安全邊不能成環，每條安全邊必定連接兩棵不同的樹、使樹數減 1，因此 `while` 迴圈固定執行 **$|V| - 1$ 次**。

**要記住的觀點**：整個 MST 問題的難點被濃縮成一句話——如何在第 3 行快速認出一條「安全邊」？

---

## 重點 3：割性質與 Theorem 21.1——剪貼證明（Cut-and-Paste）（21.1）

為了給出辨識安全邊的數學規則，CLRS 先定義四個圖論術語（PDF p.765）：
- **割（Cut）$(S, V - S)$**：將頂點集合 $V$ 劃分為兩個互斥子集 $S$ 與 $V - S$。
- **跨割（Crosses the cut）**：邊 $(u, v)$ 一端在 $S$、另一端在 $V - S$。
- **尊重集合 $A$（Respects $A$）**：目前邊集 $A$ 中**沒有任何邊**跨過割 $(S, V - S)$。
- **輕邊（Light edge）**：所有跨過該割的邊中權重最小者（平手時可不只一條）。

接著就是全章最重要的定理——**Theorem 21.1（安全邊判定規則）**：

> **原文引用（PDF p.765）**
> "Let G = (V, E) be a connected, undirected graph with a real-valued weight function w defined on E. Let A be a subset of E that is included in some minimum spanning tree for G, let (S, V – S) be any cut of G that respects A, and let (u, v) be a light edge crossing (S, V – S). Then, edge (u, v) is safe for A."

![安全邊定理（Theorem 21.1）：割性質與剪貼證明（Cut-and-Paste）](images/ch21-cut-property-proof.png)

**證明核心直覺——剪貼法（Cut-and-Paste，PDF p.765–767）**：
設 $T$ 是包含 $A$ 的某棵 MST。若 $(u, v)$ 已經在 $T$ 裡就證完了；假設 $(u, v) \notin T$，我們直接把 $T$ 改造成另一棵包含 $A \cup \{(u, v)\}$ 的 MST $T'$：
1. **找環與替代跨割邊**：在樹 $T$ 中，$u$ 到 $v$ 有唯一簡單路徑 $p$；把 $(u, v)$ 加進去會和 $p$ 構成一個環。因為 $u \in S$、$v \in V - S$，路徑 $p$ 必須從 $S$ 跨到 $V - S$，所以 $p$ 上**至少有一條邊 $(x, y) \in T$ 也跨過這個割**。
2. **確認不會傷到 $A$**：因為割 $(S, V - S)$ **尊重 $A$**，而 $(x, y)$ 跨過割，所以 **$(x, y) \notin A$**！
3. **剪掉 $(x, y)$、貼上 $(u, v)$**：拔掉環上的 $(x, y)$ 會把 $T$ 切成兩塊，再補上 $(u, v)$ 剛好重新接成一棵新生成樹 $T' = (T - \{(x, y)\}) \cup \{(u, v)\}$。
4. **比較總權重**：因為 $(u, v)$ 是跨割輕邊而 $(x, y)$ 也跨割，故 $w(u, v) \le w(x, y)$，於是：
   $$w(T') = w(T) - w(x, y) + w(u, v) \le w(T)$$
   但 $T$ 已經是 MST（$w(T) \le w(T')$），故 $w(T') = w(T)$——$T'$ 同樣是 MST！又因 $A \subseteq T$ 且 $(x, y) \notin A$，有 $A \cup \{(u, v)\} \subseteq T'$，證畢 $(u, v)$ 對 $A$ 安全。

**要記住的觀點**：Cut-and-Paste 證明只靠兩個支點——「割尊重 $A$」確保被剪掉的邊不在 $A$ 裡，「輕邊」確保換邊後總權重不增。

---

## 重點 4：Corollary 21.2——分化出 Kruskal 與 Prim 的統一橋樑（21.1–21.2）

實作演算法時，我們不會漫無目的地隨便切 $(S, V - S)$，而是直接把森林 $G_A = (V, A)$ 中的**某一棵樹（連通分量）$C = (V_C, E_C)$** 當作切割的一側，立刻得到 **Corollary 21.2**（PDF p.767）：

> **原文引用（PDF p.767）**
> "Let G = (V, E) be a connected, undirected graph with a real-valued weight function w defined on E. Let A be a subset of E that is included in some minimum spanning tree for G, and let C = (VC, EC) be a connected component (tree) in the forest GA = (V, A). If (u, v) is a light edge connecting C to some other component in GA, then (u, v) is safe for A."

**一句話證明**：取割 $(V_C, V - V_C)$——因為 $C$ 是 $G_A$ 的連通分量，$A$ 中沒有任何邊連到 $C$ 外面，所以該割天然尊重 $A$；直接套用 Theorem 21.1 即證畢！

從這條推論出發，21.2 節展開兩種截然不同的貪婪實作策略（兩者皆假設 $G$ 連通並以**鄰接串列 adjacency lists** 表示）：

> **原文引用（PDF p.769–770）**
> "In Kruskal’s algorithm, the set A is a forest whose vertices are all those of the given graph. The safe edge added to A is always a lowest-weight edge in the graph that connects two distinct components. In Prim’s algorithm, the set A forms a single tree. The safe edge added to A is always a lowest-weight edge connecting the tree to a vertex not in the tree."

**要記住的觀點**：Kruskal 讓「所有樹同時長大再合併（維護森林）」，Prim 讓「單一棵樹從根往外吞併孤立頂點」——兩者的安全邊保證都直接來自 Corollary 21.2。

---

## 重點 5：Kruskal 演算法——邊排序與 Disjoint-Set 森林合併（21.2）

**Kruskal 演算法**把視角放在**邊**：在所有連接森林裡「任意兩棵不同樹」的邊之中，永遠挑權重最小的一條 $(u, v)$。設它連接 $C_1$ 與 $C_2$，則 $(u, v)$ 顯然也是連接 $C_1$ 到其他分量的輕邊，依 Corollary 21.2 必然安全（PDF p.770–771）。

> **原文引用（PDF p.771）**
> "Kruskal’s algorithm qualifies as a greedy algorithm because at each step it adds to the forest an edge with the lowest possible weight."

實作上如何瞬間判斷「兩端點是不是已經在同一棵樹（加入會不會成環）」？CLRS 直接接上第 19 章的 **Disjoint-Set（不相交集合）** 資料結構（PDF p.771–772）：

> **原文引用（PDF p.771）**
> "Each set contains the vertices in one tree of the current forest. The operation FIND-SET(u) returns a representative element from the set that contains u. Thus, to determine whether two vertices u and v belong to the same tree, just test whether FIND-SET(u) equals FIND-SET(v). To combine trees, Kruskal’s algorithm calls the UNION procedure."

偽代碼骨架（PDF p.772）：

```text
MST-KRUSKAL(G, w)
 1  A = Ø
 2  for each vertex v ∈ G.V
 3      MAKE-SET(v)
 4  create a single list of the edges in G.E
 5  sort the list of edges into monotonically increasing order by weight w
 6  for each edge (u, v) taken from the sorted list in order
 7      if FIND-SET(u) ≠ FIND-SET(v)
 8          A = A ∪ {(u, v)}
 9          UNION(u, v)
10  return A
```

對照 Fig. 21.1 / Fig. 21.4 的執行過程：邊依權重由小到大掃描——先收下 `(h,g)=1`、`(i,c)=2`、`(g,f)=2`、`(a,b)=4`、`(c,f)=4`；遇到 `(i,g)=6` 時因 `i` 與 `g` 已在同一棵樹中而跳過（防止成環）；接著收下 `(c,d)=7`、跳過 `(h,i)=7`、收下 `(a,h)=8`（或 `(b,c)=8`）、跳過另一條權重 8 的邊，最後收下 `(d,e)=9` 完成全部 8 條邊（總權重 37）。

**要記住的觀點**：Kruskal 的本質就是「**全域邊排序 + Disjoint-Set 判環合併**」；每條邊只看一次，會成環就丟、跨樹就合併。

---

## 重點 6：Kruskal 的複雜度分析與 $O(E \lg V)$ 化簡（21.2）

採用第 19.3 節漸近最快的 **Disjoint-Set Forest（union-by-rank + path compression）**，逐行拆解 `MST-KRUSKAL` 耗時（PDF p.772–773）：

| 步驟 | 行號 | 時間複雜度 | 說明 |
|---|---|---|---|
| 初始化 $A$ | 1 | $O(1)$ | 空集合 |
| 收集邊串列 | 4 | $O(V + E) = O(E)$ | $G$ 連通，故 $|E| \ge |V| - 1$ |
| 依權重排序所有邊 | 5 | $O(E \lg E)$ | 比較排序瓶頸 |
| 並查集操作 | 2–3, 6–9 | $O((V + E)\alpha(V)) = O(E\alpha(V))$ | $|V|$ 次 `MAKE-SET` + $O(E)$ 次 `FIND-SET`/`UNION` |

接著做兩步關鍵化簡：
1. 反阿克曼函數 $\alpha(|V|)$ 成長極慢，遠小於對數（$\alpha(|V|) = O(\lg V) = O(\lg E)$），因此**排序項 $O(E \lg E)$ 主導總時間**。
2. 因為簡單無向圖最多只有 $\binom{|V|}{2}$ 條邊（$|E| < |V|^2$），取對數得 $\lg |E| < 2 \lg |V| = O(\lg V)$，故可改寫成統一形式 **$O(E \lg V)$**。

> **原文引用（PDF p.773）**
> "Moreover, since α(|V|) = O(lg V) = O(lg E), the total running time of Kruskal’s algorithm is O(E lg E). Observing that |E| < |V|², we have lg |E| = O(lg V), and so we can restate the running time of Kruskal’s algorithm as O(E lg V)."

**要記住的觀點**：Kruskal 真正的效能瓶頸不在 Disjoint-Set（幾乎線性），而在**排序邊**——如果邊權是小範圍整數改用計數排序（Exercise 21.2-4），總時間能壓近 $O(E \alpha(V))$。

---

## 重點 7：Prim 演算法——單樹擴張與三段式迴圈不變量（21.2）

**Prim 演算法**把視角換成**頂點**，行為結構極似第 22.3 節的 Dijkstra 演算法：集合 $A$ 始終維持**單一棵樹**，從任意指定根節點 $r$ 出發，每步挑選連接目前樹 $A$ 到某個「樹外孤立頂點」的最輕邊加入樹中（PDF p.773–775）。

> **原文引用（PDF p.773）**
> "Prim’s algorithm has the property that the edges in the set A always form a single tree. As Figure 21.5 shows, the tree starts from an arbitrary root vertex r and grows until it spans all the vertices in V. Each step adds to the tree A a light edge that connects A to an isolated vertex—one on which no edge of A is incident."

為了不用每輪重掃全圖找最輕跨割邊，Prim 維護一個**最小優先佇列（min-priority queue）$Q$**，存放**所有尚未入樹的頂點**，每個頂點 $v$ 帶兩個屬性：
- **`v.key`**：連接 $v$ 與「目前已在樹中某頂點」的所有邊之**最小權重**（若無相鄰樹點則為 $\infty$）。
- **`v.π`**：$v$ 在樹中的父節點。

樹邊集 $A$ 不必額外存，而是隱式定義為 $A = \{(v, v.\pi) : v \in V - \{r\} - Q\}$；當 $Q$ 清空時即得完整 MST $A = \{(v, v.\pi) : v \in V - \{r\}\}$。

偽代碼骨架（PDF p.775）：

```text
MST-PRIM(G, w, r)
 1  for each vertex u ∈ G.V
 2      u.key = ∞
 3      u.π = NIL
 4  r.key = 0
 5  Q = Ø
 6  for each vertex u ∈ G.V
 7      INSERT(Q, u)
 8  while Q ≠ Ø
 9      u = EXTRACT-MIN(Q)               // 將 u 加入樹中
10      for each vertex v in G.Adj[u]    // 更新 u 的樹外鄰居 key
11          if v ∈ Q and w(u, v) < v.key
12              v.π = u
13              v.key = w(u, v)
14              DECREASE-KEY(Q, v, w(u, v))
```

**三段式迴圈不變量（PDF p.775–776）**：每次進入 `while`（第 8–14 行）前，必同時成立：
1. $A = \{(v, v.\pi) : v \in V - \{r\} - Q\}$；
2. 已納入 MST 的頂點恰好是 $V - Q$；
3. 對所有仍在 $Q$ 內的頂點 $v$，若 $v.\pi \ne \text{NIL}$，則 $v.\text{key} < \infty$，且 $v.\text{key}$ 正是連接 $v$ 到某個已在樹中頂點的**輕邊 $(v, v.\pi)$** 之權重。

因此第 9 行 `EXTRACT-MIN(Q)` 取出的 $u$（首輪為 key = 0 的根 $r$），必定對應跨割 $(V - Q, Q)$ 的輕邊 $(u, u.\pi)$；將 $u$ 移出 $Q$ 納入 $V - Q$ 後，第 10–14 行立刻掃描 `G.Adj[u]`，把新出現的更輕跨割邊透過 `DECREASE-KEY` 更新進 $Q$，完美維護第 3 條不變量。

**要記住的觀點**：Prim 的 `v.key` 不是「從根出發的累積距離」（那是 Dijkstra），而是「**頂點 $v$ 連到整棵樹的最輕單邊權重**」。

---

## 重點 8：Prim 的實作細節與雙堆積複雜度比較（21.2）

Prim 的效率完全取決於**最小優先佇列 $Q$ 的底層資料結構**（PDF p.776–777）。在算總時間前，CLRS 點出三個關鍵工程細節：
1. **$O(V)$ 零成本建堆**：第 5–7 行甚至不需要呼叫 `BUILD-MIN-HEAP`——只要把根 $r$（key = 0）擺在堆頂，其餘所有頂點的 key 都是 $\infty$，隨意排在後面就已經天然滿足 min-heap 性質！
2. **$O(1)$ 判斷 `v ∈ Q`（第 11 行）**：為每個頂點多存 1 個 bit 記錄它是否仍在 $Q$ 中，並在 `EXTRACT-MIN` 時清掉即可。
3. **頂點 ↔ 堆積元素映射**：呼叫 `DECREASE-KEY(Q, v, w(u, v))` 需要能在 $O(1)$ 找到頂點 $v$ 在堆積中的位置（直接呼應第 6.5 節的 handles / hash table 設計）。

> **原文引用（PDF p.776）**
> "In fact, there is no need to call BUILD-MIN-HEAP. You can just put the key of r at the root of the min-heap, and because all other keys are ∞, they can go anywhere else in the min-heap."

因為 `while` 迴圈跑 $|V|$ 次、無向圖所有鄰接串列總長度為 $2|E|$，所以總計執行 $|V|$ 次 `EXTRACT-MIN` 與至多 $O(E)$ 次 `DECREASE-KEY`：

| 演算法／資料結構 | `EXTRACT-MIN`（$|V|$ 次） | `DECREASE-KEY`（至多 $2|E|$ 次） | 總時間複雜度 | 適用優勢 |
|---|---|---|---|---|
| **Kruskal**（排序 + Disjoint-Set） | — | — | $O(E \lg V)$ | 稀疏圖、邊已排序或需逐步加邊 |
| **Prim + Binary Min-Heap** | $O(V \lg V)$ | $O(E \lg V)$ | $O(E \lg V)$ | 實務簡潔、與 Kruskal 漸近同級 |
| **Prim + Fibonacci Heap** | 攤還 $O(V \lg V)$ | 攤還 $O(E)$ | **$O(E + V \lg V)$** | 只要 $|E|$ 漸近大於 $|V|$ 即勝出；當 $|E| = \Omega(V \lg V)$ 達線性 **$O(E)$** |
| **Prim + 鄰接矩陣**（Ex. 21.2-2） | 線性掃陣列 $O(V^2)$ | 直接更新 $O(1)$ | $O(V^2)$ | 稠密圖（$|E| = \Theta(V^2)$） |

> **原文引用（PDF p.777）**
> "If a Fibonacci heap holds |V| elements, an EXTRACT-MIN operation takes O(lg V) amortized time and each INSERT and DECREASE-KEY operation takes only O(1) amortized time. Therefore, by using a Fibonacci heap to implement the min-priority queue Q, the running time of Prim’s algorithm improves to O(E + V lg V)."

![Kruskal vs. Prim：同源 Corollary 21.2 的兩種貪婪建樹策略（CLRS Fig. 21.1）](images/ch21-kruskal-vs-prim.png)

**要記住的觀點**：Prim 的 `DECREASE-KEY` 次數是 $O(E)$ 而 `EXTRACT-MIN` 只有 $|V|$ 次；Fibonacci Heap 把 `DECREASE-KEY` 降成攤還 $O(1)$，剛好打中效能痛點，把時間壓到 $O(E + V \lg V)$。

---

## 重點 9：從習題與 Problems 提煉的 MST 結構性質與延伸變形

CLRS 第 21 章的 Exercises（PDF p.768–769, 777–778）與 Problems（PDF p.778–783）補齊了許多面試與理論常考的 MST 關鍵性質：

1. **安全邊 vs. 輕邊的邏輯方向（Ex. 21.1-2 & 21.1-3）**：
   - Theorem 21.1 的**逆命題不成立**（21.1-2）：某條邊對 $A$ 安全且跨過尊重 $A$ 的割，不代表它一定是該割的輕邊。
   - 但反過來說，**任何屬於某棵 MST 的邊 $(u, v)$，必定是「某個割」的輕邊**（21.1-3）——把該邊從 MST 拔掉分成兩塊，它就是跨過那個割的輕邊。
2. **環性質（Cycle Property，Ex. 21.1-5）與負權邊陷阱（Ex. 21.1-7）**：
   - 若 $e$ 是圖中某個環上的最大權重邊，則必然存在某棵 MST **不包含 $e$**（割性質的對偶面）。
   - 當所有邊權為正時，任何「連通全圖且總權重最小」的邊子集必為樹；但若允許**非正（零或負）權重邊**，最小總權重連通子圖可能多收負邊而成環、不再是樹（21.1-7）。
3. **唯一性與邊權多重集不變性（Ex. 21.1-6 & 21.1-8）**：
   - 若每個割都有唯一輕邊（例如所有邊權互異，Problem 21-1a），則 MST 唯一；但反之不成立（21.1-6）。
   - 即使 MST 不唯一，**同一張圖的所有 MST，其邊權由小到大排序後的列表完全相同**（21.1-8）！
4. **四大進階變形問題（Problems 21-1 ~ 21-4）**：
   - **次小生成樹（Second-best MST，21-1）**：邊權互異時，次小生成樹必可由唯一 MST 透過「**刪一條樹邊、換一條非樹邊**」一次交換得到，可先以 $O(V^2)$ 預算出任兩點在樹上路徑的最大邊權 `max[u, v]` 再枚舉非樹邊。
   - **稀疏圖縮點預處理（`MST-REDUCE`，21-2）**：為每個點挑最輕相連邊收進 MST 並把連通頂點**收縮（contract）**成超節點，每輪至少讓頂點數減半（$|G'.V| \le |V|/2$）且只花 $O(E)$；跑 $k$ 輪後再跑 Fibonacci-Heap Prim，適當取 $k$ 可把稀疏圖 MST 降到 **$O(E \lg \lg V)$**。
   - **三種替代演算法（21-3）**：`MAYBE-MST-A`（邊由大到小看，刪掉仍連通就刪，即逆向刪邊法）、`MAYBE-MST-B`（任意順序不構成環就加，只求任意生成樹）、`MAYBE-MST-C`（任意順序加邊，成環就刪環上最重邊）。
   - **瓶頸生成樹（Bottleneck Spanning Tree，21-4）**：最小化「樹中最大邊權」的生成樹。每一棵 MST 都必然是瓶頸生成樹，且瓶頸生成樹可在線性時間內求得。

**要記住的觀點**：割性質（輕邊必可選）與環性質（環上最重邊必可棄）是 MST 的一體兩面，幾乎所有 MST 變形題都繞著這兩把刀打轉。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 21 章末的 *Chapter Notes*（PDF p.783–784）梳理了 MST 演算法近百年的歷史與突破 $O(E \lg V)$ 的理論前沿：

- **三大經典起源**：
  - **O. Borůvka（1926）** 發表史上第一個 MST 演算法——本質正是連續跑 $O(\lg V)$ 輪 Problem 21-2 的 `MST-REDUCE`（每輪收縮點數減半）。
  - **V. Jarník（1930）** 最早提出後來以 **Prim** 聞名的單樹擴張演算法；**Kruskal（1956）** 發表森林合併演算法。
- **比較模型下的確定性加速**：當 $|E| = \Omega(V \lg V)$ 時，Fibonacci-Heap Prim 已達線性 $O(E)$。針對更稀疏的圖，結合 Prim、Kruskal、Borůvka 思想與進階資料結構，歷經 **Fredman & Tarjan** 的 $O(E \lg^* V)$、**Gabow 等人** 的 $O(E \lg \lg^* V)$，推進到 **Chazelle**（不再走純貪婪法）與 **Pettie & Ramachandran**（MST decision trees）的 **$O(E\,\alpha(E, V))$**。
- **線性時間突破**：
  - **驗證問題（Spanning-tree verification）**：**King** 承襲 Komlós 及 Dixon–Rauch–Tarjan 的研究，給出線性時間演算法檢查一棵樹是否為 MST。
  - **隨機線性時間**：**Karger, Klein & Tarjan** 結合 Borůvka 與 King 驗證演算法，給出比較模型下期望時間 **$O(V + E)$** 的隨機 MST 演算法（以遞迴先篩除不可能在 MST 中的重邊）。
  - **非比較模型確定性線性時間**：**Fredman & Willard** 在 $b$-bit 整數與字組定址假設下，達成確定性 **$O(V + E)$**。

> **原文引用（PDF p.783）**
> "Tarjan attributes the first minimum-spanning-tree algorithm to a 1926 paper by O. Borůvka. Borůvka’s algorithm consists of running O(lg V) iterations of the procedure MST-REDUCE described in Problem 21-2. Kruskal’s algorithm was reported by Kruskal [272] in 1956. The algorithm commonly known as Prim’s algorithm was indeed invented by Prim [367], but it was also invented earlier by V. Jarník in 1930."

> **原文引用（PDF p.784）**
> "Karger, Klein, and Tarjan [243] give a randomized minimum-spanning-tree algorithm that runs in O(V + E) expected time."

---

## 精選習題／思考題

- **Exercise 21.1-5 & 21.1-8**（PDF p.768–769）：證明環性質（環上最重邊可從某棵 MST 中剔除），以及同一張圖的所有 MST 排序後的邊權列表必完全一致。
- **Exercise 21.1-10 & ★ 21.1-11**（PDF p.769）：動態維護 MST——當「已在 MST 中的邊」權重變小，原樹依然是 MST；若「不在 MST 中的邊」權重變小，如何快速更新出新的 MST？
- **Exercise 21.2-2 & 21.2-3**（PDF p.777）：鄰接矩陣上 $O(V^2)$ 實作 Prim；並精確分析 $|E|$ 與 $|V|$ 滿足什麼關係時，Fibonacci Heap 版 Prim 才漸近勝過 Binary Heap 版。
- **Exercise 21.2-6**（PDF p.778）：剖析 Professor Borden 提出的「把頂點對半切、遞迴求兩側 MST 再用最輕跨割邊相連」分治法——為什麼這個直覺看似合理的作法其實是錯的？（構造反例。）
- **Problem 21-1 & 21-2**（PDF p.778–781）：以 $O(V^2)$ 預處理求「次小生成樹（Second-best MST）」，以及透徹理解 Borůvka 核心原語 `MST-REDUCE` 如何把稀疏圖 MST 壓到 $O(E \lg \lg V)$。

---

## 我的整理：本章帶走的 5 句話

1. **安全邊定理是全章唯一核心**：把圖切成尊重 $A$ 的兩半，跨過這一刀的最輕邊必安全——Cut-and-Paste 用它換掉原 MST 在同個環上的跨割邊，總權重只降不升。
2. **Kruskal 與 Prim 同源異形**：兩者都直接呼叫 Corollary 21.2；Kruskal 維護森林、按邊權排序＋Disjoint-Set 合併，Prim 維護單樹、按頂點 `key` 透過 Min-PQ 擴張。
3. **Kruskal 的瓶頸在排序、Prim 的瓶頸在 `DECREASE-KEY`**：Kruskal 靠並查集幾乎 $O(E \alpha(V))$，被 $O(E \lg E)$ 排序鎖定在 $O(E \lg V)$；Prim 換 Fibonacci Heap 把 $O(E)$ 次 `DECREASE-KEY` 變攤還 $O(1)$，降到 $O(E + V \lg V)$。
4. **稠密圖與稀疏圖各有首選**：稀疏圖用 Kruskal 或 Binary-Heap Prim（$O(E \lg V)$）；稠密圖（$|E| = \Theta(V^2)$）改用鄰接矩陣陣列掃描版 Prim（$O(V^2)$）反而避開排序與堆積開銷。
5. **別把 Prim 的 `v.key` 跟 Dijkstra 搞混**：Prim 存的是 $v$ 連回整棵樹的**單條最輕邊權**（求全局最省總線長），不是從起點累加的路徑距離。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.6 Heapsort（Min-Priority Queue）](ch06-heapsort.md) + [Ch.15 Greedy Algorithms](ch15-greedy-algorithms.md) + [Ch.16 Amortized Analysis（Fibonacci Heap 背景）](ch16-amortized-analysis.md) + [Ch.19 Disjoint-Set Data Structures](ch19-disjoint-sets.md) + [Ch.20 Elementary Graph Algorithms](ch20-elementary-graph-algorithms.md) → **本章 `Ch.21 Minimum Spanning Trees`** → [Ch.22 Single-Source Shortest Paths（Dijkstra 結構對照）](ch22-single-source-shortest-paths.md)
- **另一本書對應**：[Thareja 第 13 章 Graphs（13.8 節 Minimum Spanning Trees、Prim 與 Kruskal）](../thareja/ch13-graphs.md)
  - **關鍵差異**：Thareja 13.8 節以圖解範例與 `Tree / Fringe / Unseen` 三集合直覺介紹 Prim 與 Kruskal（並列出 MST 六大性質與環性質），未展開 Disjoint-Set 實作細節與嚴格證明；CLRS 第 21 章建立 `GENERIC-MST` 通用框架與 **Theorem 21.1 Cut-and-Paste 完整證明**，並精確分析 Disjoint-Set Forest（$\alpha(V)$）與 Binary / Fibonacci Heap 的漸近複雜度差異。
- **本專案實作對應**：[23-mst/README.md](../../23-mst/README.md)（包含 Kruskal 排序＋並查集、Prim heap 版與稠密圖 $O(V^2)$ 陣列版 C 實作、`test_mst.c` 驗證 CLRS Fig. 21.1 總權重 37 與 2000 張隨機圖暴力對拍，以及 3 題 LeetCode 題解）
