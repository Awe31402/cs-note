# 第 22 章：Single-Source Shortest Paths（單源最短路徑）

> 對應原書 PDF p.785–837｜**完整版**

## 這章在幹嘛

第 20 章的 BFS 只能在**無權圖**（每條邊權重皆為 1）找到最少邊數的路徑；一旦現實問題的每條邊都附帶不同代價（道路里程、通行時間、成本或懲罰），就需要本章的**單源最短路徑（Single-Source Shortest Paths, SSSP）**演算法，求從起點 $s$ 到圖中每個頂點 $v$ 的最小總權重路徑。

全章所有演算法都共用同一個核心原語——**鬆弛（Relaxation）**，並沿著「限制越強、速度越快」的脈絡分為五段展開：

1. **問題基礎與鬆弛框架（開頭）**：定義路徑權重、最優子結構、負權環效應、最短路徑樹與 `RELAX`
2. **Bellman-Ford 演算法（22.1）**：最通用，允許負權邊並能偵測可達負權環，時間 $O(V^2 + VE)$
3. **DAG 最短路徑（22.2）**：限制圖無環，依拓撲序鬆弛一輪即達線性時間 $\Theta(V + E)$，並應用於 PERT 關鍵路徑
4. **Dijkstra 演算法（22.3）**：限制所有邊權重非負，用 Min-Priority Queue 貪婪擴張，三種佇列實作從 $O(V^2)$ 優化至 $O(V \lg V + E)$
5. **差分約束與形式化證明（22.4–22.5）**：將線性規劃特例化約為 Bellman-Ford，並完整證明支撐全章的六大鬆弛性質

---

## 重點 1：問題定義、常見變體與最優子結構（Lemma 22.1）

輸入為加權有向圖 $G = (V, E)$ 與實數權重函數 $w : E \to \mathbb{R}$。路徑 $p = \langle v_0, v_1, \dots, v_k \rangle$ 的權重為沿途邊權總和 $w(p) = \sum_{i=1}^k w(v_{i-1}, v_i)$；從 $u$ 到 $v$ 的**最短路徑權重（shortest-path weight）** $\delta(u, v)$ 定義為所有 $u \leadsto v$ 路徑權重的下確界（若不可達則為 $\infty$）。

> **原文引用（PDF p.786）**
> "Edge weights can represent metrics other than distances, such as time, cost, penalties, loss, or any other quantity that accumulates linearly along a path and that you want to minimize."

**單源問題可統一涵蓋三種常見變體**（PDF p.786–787）：
- **單終點（Single-destination）**：求所有點到固定終點 $t$ 的最短路徑 → 把圖中**所有邊反向**即化約為單源問題。
- **單點對（Single-pair）**：求固定 $u$ 到 $v$ 的最短路徑 → 執行以 $u$ 為源的單源演算法即可；目前已知所有單點對演算法的最壞漸近時間，都與最佳單源演算法相同。
- **全點對（All-pairs）**：求所有點對間的最短路徑 → 可對每個點各跑一次單源演算法，但第 23 章有更專精的演算法。

**最優子結構（Optimal Substructure, Lemma 22.1）**（PDF p.787）：最短路徑上的任意子路徑，也必然是其兩端點之間的最短路徑。證明採經典的**剪貼反證法（cut-and-paste）**：若子路徑 $p_{ij}$ 存在更短的替代路徑 $p'_{ij}$，把 $p_{ij}$ 換成 $p'_{ij}$ 就會拼出一條總權重更小的 $v_0 \leadsto v_k$ 路徑，與原路徑最短矛盾。

> **原文引用（PDF p.787）**
> "Shortest-paths algorithms typically rely on the property that a shortest path between two vertices contains other shortest paths within it. (The Edmonds-Karp maximum-flow algorithm in Chapter 24 also relies on this property.) Recall that optimal substructure is one of the key indicators that dynamic programming (Chapter 14) and the greedy method (Chapter 15) might apply."

**要記住的觀點**：最短路徑滿足最優子結構，這正是第 22 章貪婪法（Dijkstra）與第 23 章動態規劃（Floyd-Warshall）能夠成立的共同地基。

---

## 重點 2：負權邊、負權環、無環假設與最短路徑樹

邊權可以是負數，但必須嚴格區分「**負權邊**」與「**從源點 $s$ 可達的負權環（negative-weight cycle）**」（Fig. 22.1，PDF p.788–789）：
- **有負權邊、但無從 $s$ 可達的負權環**：所有 $\delta(s, v)$ 依然有良好定義（即使答案是負值）。
- **存在從 $s$ 可達的負權環**：任何經過該環（或可由環上頂點抵達）的頂點 $v$ 都可以無限次繞圈讓路徑權重趨近負無窮，因此最短路徑不存在，定義 $\delta(s, v) = -\infty$。
- **不可達的負權環**：若負權環根本無法從 $s$ 抵達，環上頂點的 $\delta(s, v) = \infty$，**不影響**問題有解性。

> **原文引用（PDF p.788）**
> "If the graph G = (V, E) contains no negative-weight cycles reachable from the source s, then for all v ∈ V, the shortest-path weight δ(s, v) remains well defined, even if it has a negative value. If the graph contains a negative-weight cycle reachable from s, however, shortest-path weights are not well defined."

**為什麼可以假設最短路徑最多只有 $|V| - 1$ 條邊？**（PDF p.789–790）
- 最短路徑不可能含負權環（否則無定義），也不可能含正權環（刪掉該環路徑會更短）。
- 若含總權重為 $0$ 的環，反覆移除它也不會改變路徑權重。
- 因此不失一般性，可假設所有最短路徑都是**簡單路徑（simple path）**，最多包含 $|V|$ 個相異頂點、亦即**最多 $|V| - 1$ 條邊**。

> **原文引用（PDF p.790）**
> "Therefore, without loss of generality, assume that shortest paths have no cycles, that is, they are simple paths. Since any acyclic path in a graph G = (V, E) contains at most |V| distinct vertices, it also contains at most |V| − 1 edges. Assume, therefore, that any shortest path contains at most |V| − 1 edges."

**最短路徑樹（Shortest-Paths Tree）**（PDF p.790–791）：每個頂點維護前驅指標 $v.\pi$，誘導出前驅子圖 $G_\pi = (V_\pi, E_\pi)$（其中 $V_\pi = \{v \in V : v.\pi \ne \text{NIL}\} \cup \{s\}$）。演算法結束時，$G_\pi$ 滿足三個條件成為以 $s$ 為根的**最短路徑樹**：(1) $V_\pi$ 恰為所有從 $s$ 可達的頂點；(2) $G_\pi$ 是以 $s$ 為根的有根樹；(3) 樹中從 $s$ 到每個 $v \in V_\pi$ 的唯一簡單路徑就是 $G$ 中的最短路徑（注意：最短路徑與最短路徑樹都**不一定唯一**，見 Fig. 22.2）。

**要記住的觀點**：只要沒有可達負權環，最短路徑必然可簡化為至多 $|V| - 1$ 條邊的簡單路徑，且全圖最短路徑能壓縮成一棵以 $s$ 為根的前驅樹 $G_\pi$。

---

## 重點 3：鬆弛操作（Relaxation）與全章演算法的統一視角

全章所有演算法皆假設圖以**鄰接串列（adjacency list）**儲存，且邊權隨邊存放在串列節點中（查詢 $O(1)$）；並約定無窮大運算：$a \ne -\infty$ 時 $a + \infty = \infty$，$a \ne \infty$ 時 $a + (-\infty) = -\infty$（PDF p.794）。

每個頂點維護一個最短路徑估計值 $v.d$（代表 $\delta(s, v)$ 的**上界**）。所有演算法開場都先呼叫 $\Theta(V)$ 的初始化，之後**唯一修改 $v.d$ 與 $v.\pi$ 的手段就是 $O(1)$ 的 `RELAX`**（PDF p.791–793）：

```text
INITIALIZE-SINGLE-SOURCE(G, s)          RELAX(u, v, w)
1  for each vertex v in G.V             1  if v.d > u.d + w(u, v)
2      v.d = +infinity                  2      v.d = u.d + w(u, v)
3      v.pi = NIL                       3      v.pi = u
4  s.d = 0
```

為什麼把「壓低上界」叫做**鬆弛（relaxation）**？書末註腳 1（PDF p.837）解釋這是歷史術語：當三角不等式條件 $v.d \le u.d + w(u, v)$ 尚未滿足時，約束處於「緊繃受壓」狀態；執行更新使不等式成立後，該約束的壓力就被「放鬆」了。

> **原文引用（PDF p.793）**
> "The algorithms in this chapter differ in how many times they relax each edge and the order in which they relax edges. Dijkstra’s algorithm and the shortest-paths algorithm for directed acyclic graphs relax each edge exactly once. The Bellman-Ford algorithm relaxes each edge |V| − 1 times."

![單源最短路徑核心機制：鬆弛操作、負權環與三大演算法比較](images/ch22-relaxation-and-algorithms.png)

**要記住的觀點**：Bellman-Ford、DAG 最短路徑、Dijkstra 三大演算法沒有本質不同的操作，差異只在「每條邊要鬆弛幾次」與「怎麼決定鬆弛順序」。

---

## 重點 4：Bellman-Ford 演算法與負環偵測（22.1）

**Bellman-Ford** 是最通用的單源最短路徑演算法：允許負權邊，並回傳布林值指出是否存在從 $s$ 可達的負權環（PDF p.794–799）。做法極為簡潔——對全圖所有邊做 $|V| - 1$ 輪鬆弛，最後再掃全圖所有邊檢查是否還能再變短：

```text
BELLMAN-FORD(G, w, s)
1  INITIALIZE-SINGLE-SOURCE(G, s)
2  for i = 1 to |G.V| - 1
3      for each edge (u, v) in G.E
4          RELAX(u, v, w)
5  for each edge (u, v) in G.E
6      if v.d > u.d + w(u, v)
7          return FALSE
8  return TRUE
```

> **原文引用（PDF p.795）**
> "The procedure BELLMAN-FORD relaxes edges, progressively decreasing an estimate v.d on the weight of a shortest path from the source s to each vertex v ∈ V until it achieves the actual shortest-path weight δ(s, v). The algorithm returns TRUE if and only if the graph contains no negative-weight cycles that are reachable from the source."

**複雜度細節（CLRS 4e 的精確寫法）**（PDF p.796）：在鄰接串列表示下，每輪掃描所有邊必須走遍 $|V|$ 條串列，耗時 $\Theta(V + E)$，做 $|V| - 1$ 輪合計 **$O(V^2 + VE)$**（寫 $O$ 而非 $\Theta$ 是因為實作上常可提早收斂結束）；在常見的 $|E| = \Omega(V)$ 情況下簡記為 **$O(VE)$**（Exercise 22.1-5 則示範如何以邊串列讓一般情況也達 $O(VE)$）。

**正確性證明的兩個關鍵一步（Lemma 22.2 & Theorem 22.4）**（PDF p.797–799）：
1. **無可達負權環時**：任一可達頂點 $v$ 的最短路徑 $p = \langle v_0, v_1, \dots, v_k \rangle$ 至多 $k \le |V| - 1$ 條邊。第 $i$ 輪鬆弛了所有邊，故必然包含 $(v_{i-1}, v_i)$；依**路徑鬆弛性質（Lemma 22.15）**，$|V| - 1$ 輪後所有點都已達 $v.d = \delta(s, v)$。此時對每條邊依三角不等式必有 $v.d \le u.d + w(u, v)$，第 5–7 行絕不觸發 `FALSE`，最終回傳 `TRUE` 且 $G_\pi$ 為最短路徑樹。
2. **有可達負權環 $c = \langle v_0, v_1, \dots, v_k \rangle$（$v_0 = v_k$）時**：反證假設回傳 `TRUE`，代表環上每條邊都滿足 $v_i.d \le v_{i-1}.d + w(v_{i-1}, v_i)$。把這 $k$ 條不等式**沿環加總**，且由 Corollary 22.3 知可達點的 $v_i.d$ 皆有限，左右兩邊的 $\sum v_i.d$ 完美消掉，只剩 $0 \le \sum w(v_{i-1}, v_i) = w(c) < 0$，產生矛盾！故必回傳 `FALSE`。

**要記住的觀點**：Bellman-Ford 用 $|V| - 1$ 輪全圖鬆弛「暴力保證」任何簡單最短路徑的邊都按順序被鬆弛過；第 $|V|$ 輪若還能鬆弛，就用沿環加總的反證法鎖定必有可達負環。

---

## 重點 5：DAG 單源最短路徑與 PERT 關鍵路徑（22.2）

當圖是**有向無環圖（Directed Acyclic Graph, DAG）**時，即使邊權為負也絕不可能有負權環，最短路徑永遠有良好定義。先執行第 20.4 節的**拓撲排序（topological sort）**，再依拓撲順序由左到右掃描每個頂點，把它的出邊鬆弛一次即可（PDF p.800–801）：

```text
DAG-SHORTEST-PATHS(G, w, s)
1  topologically sort the vertices of G
2  INITIALIZE-SINGLE-SOURCE(G, s)
3  for each vertex u in G.V, taken in topologically sorted order
4      for each vertex v in G.Adj[u]
5          RELAX(u, v, w)
```

> **原文引用（PDF p.800）**
> "Shortest paths are always well defined in a dag, since even if there are negative-weight edges, no negative-weight cycles can exist. We’ll see that if the edges of a weighted dag G = (V, E) are relaxed according to a topological sort of its vertices, it takes only Θ(V + E) time to compute shortest paths from a single source."

- **時間複雜度**：拓撲排序 $\Theta(V + E)$ + 初始化 $\Theta(V)$ + 聚合分析下每條邊恰被鬆弛一次 $\Theta(E)$ = 總計線性時間 **$\Theta(V + E)$**。
- **正確性（Theorem 22.5）**：依拓撲序的定義，任何最短路徑 $p = \langle v_0, v_1, \dots, v_k \rangle$ 的頂點必嚴格由前而後排列，因此演算法恰好依序鬆弛 $(v_0, v_1), \dots, (v_{k-1}, v_k)$，直接套用**路徑鬆弛性質**即證完畢。

**經典應用——PERT 圖的關鍵路徑（Critical Path）**（PDF p.801–802）：在專案排程的 PERT（Program Evaluation and Review Technique）圖中，**邊代表任務**（權重為工時）、**頂點代表里程碑**（所有入邊任務完成才達成）。**關鍵路徑**就是 DAG 中的**最長路徑**，決定了即使盡可能平行施工也無法壓縮的總工期下界。求法有兩種等價變形：
1. 把所有邊權**取負號**，直接跑 `DAG-SHORTEST-PATHS`；或
2. 改寫演算法：將初始化的 $\infty$ 改為 $-\infty$，並把 `RELAX` 的 `>` 改為 `<`。

> **原文引用（PDF p.802）**
> "A critical path is a longest path through the dag, corresponding to the longest time to perform any sequence of tasks. Thus, the weight of a critical path provides a lower bound on the total time to perform all the tasks, even if as many tasks as possible are performed simultaneously."

**要記住的觀點**：DAG 沒有環，讓「拓撲序」成為天然的最佳鬆弛順序——每條邊只需鬆弛一次就能在 $\Theta(V + E)$ 線性時間解決最短路徑與 PERT 最長路徑。

---

## 重點 6：Dijkstra 演算法與波前貪婪直覺（22.3）

**Dijkstra 演算法**處理一般有環有向圖，但要求**所有邊權重非負**（$w(u, v) \ge 0$）。書中給了一個極生動的物理直覺：把 BFS 的「波前擴散」推廣到加權圖——在無權圖中波經過每條邊花單位時間 1，所以用 FIFO Queue 即可；在加權圖中波通過邊的時間等於邊權，因此把 FIFO Queue 換成以 $v.d$ 為鍵值的**最小優先佇列（min-priority queue）$Q$**（PDF p.804–806）。

> **原文引用（PDF p.804）**
> "You can think of Dijkstra’s algorithm as generalizing breadth-first search to weighted graphs. A wave emanates from the source, and the first time that a wave arrives at a vertex, a new wave emanates from that vertex. Whereas breadth-first search operates as if each wave takes unit time to traverse an edge, in a weighted graph, the time for a wave to traverse an edge is given by the edge’s weight."

演算法維護兩個互補集合——已完成最短路徑定案的集合 $S$，以及仍待決定的 $Q = V - S$。每回合貪婪地從 $Q$ 取出 $u.d$ 最小的頂點加入 $S$，並鬆弛其所有出邊（若 $v.d$ 變小就呼叫 `DECREASE-KEY` 更新 $Q$）：

```text
DIJKSTRA(G, w, s)
 1  INITIALIZE-SINGLE-SOURCE(G, s)
 2  S = empty;  Q = empty
 3  for each vertex u in G.V
 4      INSERT(Q, u)
 5  while Q != empty
 6      u = EXTRACT-MIN(Q)
 7      S = S union {u}
 8      for each vertex v in G.Adj[u]
 9          RELAX(u, v, w)
10          if the call of RELAX decreased v.d
11              DECREASE-KEY(Q, v, v.d)
```

書末並點出 Dijkstra 與前面兩大圖演算法的結構親緣（PDF p.809–810）：它像 **BFS**（集合 $S$ 對應 BFS 中距離已定案的黑色頂點），也像 **Prim MST**（兩者都用 min-priority queue 反覆挑選集合外「最輕」的頂點納入集合並更新鄰居鍵值）。

**要記住的觀點**：Dijkstra 是 BFS 的加權進化版，每次用 Min-PQ 挑出 $V - S$ 中距離估計最小的頂點定案，並將其出邊各鬆弛恰好一次。

---

## 重點 7：Dijkstra 正確性證明與非負權重的關鍵角色（Theorem 22.6）

貪婪選擇不一定總是對的，Dijkstra 正確性的核心是要證明迴圈不變量：**每次進入 `while` 迴圈前，所有已在 $S$ 中的頂點皆滿足 $v.d = \delta(s, v)$**（PDF p.807–808）。

**歸納法最關鍵的一步（四步夾逼，Fig. 22.7）**：
- 基底：$|S| = 0$（空集合）與 $|S| = 1$（$S = \{s\}$ 且 $s.d = 0 = \delta(s, s)$）顯然成立。
- 歸納步驟：假設 $S$ 內所有點都已達真實最短距離。現在 `EXTRACT-MIN` 從 $V - S$ 選出頂點 $u$（若 $u$ 不可達則由無路徑性質直接成立）。若 $u$ 可達，沿著從 $s$ 到 $u$ 的某條最短路徑走，令 **$y$ 是這條路徑上第一個落在 $V - S$ 的頂點**，$x \in S$ 是 $y$ 的前驅（可能 $x = s$ 或 $y = u$）。則同時滿足四個關係：
  1. **$\delta(s, y) \le \delta(s, u)$**：因為 $y$ 在 $s \leadsto u$ 最短路徑上，且**所有邊權重非負**，後面從 $y$ 走到 $u$ 只會越走越長或持平。
  2. **$\delta(s, u) \le u.d$**：由**上界性質（Lemma 22.11）**。
  3. **$u.d \le y.d$**：因為 $u, y$ 都在 $V - S$，而 `EXTRACT-MIN` 選了最小的 $u$。
  4. **$y.d = \delta(s, y)$**：因為 $x$ 早就在 $S$ 中，由歸納假設 $x.d = \delta(s, x)$，且 $x$ 入 $S$ 時已經鬆弛了邊 $(x, y)$，依**收斂性質（Lemma 22.14）**，$y.d$ 在那時就已鎖定為 $\delta(s, y)$！

把四式串成一條夾逼鏈：$\delta(s, y) \le \delta(s, u) \le u.d \le y.d = \delta(s, y)$，左右兩端相等，迫使中間全部相等——因此 **$u.d = \delta(s, u)$**，且依上界性質永遠不再改變！

> **原文引用（PDF p.807）**
> "Because y appears no later than u on the shortest path and all edge weights are nonnegative, we have δ(s, y) ≤ δ(s, u). Because the call of EXTRACT-MIN in line 7 returned u as having the minimum d value in V − S, we also have u.d ≤ y.d, and the upper-bound property gives δ(s, u) ≤ u.d."

![第 22 章理論骨幹：Dijkstra 夾逼證明與六大鬆弛性質依賴鏈](images/ch22-dijkstra-proof-and-properties.png)

**為何負權邊會讓 Dijkstra 失敗？** 問題就出在夾逼鏈的第 ① 步：若有負權邊，從 $y$ 到 $u$ 的後段路徑總權重可能為負，導致 $\delta(s, y) > \delta(s, u)$，夾逼失效；演算法可能過早把尚未獲得真正最短距離的 $u$ 鎖進 $S$。

**要記住的觀點**：Dijkstra 的正確性全靠「非負邊權 + 收斂性質 + `EXTRACT-MIN`」三者合力夾逼出 $u.d = \delta(s, u)$；只要出現負權邊，$\delta(s, y) \le \delta(s, u)$ 就會斷裂。

---

## 重點 8：Dijkstra 的三種優先佇列實作與複雜度權衡（22.3 Analysis）

透過聚合分析統計三個優先佇列操作的總呼叫次數（PDF p.808–809）：`INSERT` 共 $|V|$ 次、`EXTRACT-MIN` 共 $|V|$ 次、`DECREASE-KEY` 至多 $|E|$ 次（每條出邊最多鬆弛成功一次）。與第 21 章 Prim 演算法完全相同，總執行時間取決於 Min-Priority Queue $Q$ 的底層實作：

| $Q$ 的資料結構實作 | 建堆／`INSERT` | `EXTRACT-MIN`（$|V|$ 次） | `DECREASE-KEY`（至多 $|E|$ 次） | 總時間複雜度 | 適用場景 |
|---|---|---|---|---|---|
| 陣列直接索引（Array） | $O(V)$ | $O(V)$ | $O(1)$ | $O(V^2 + E) = O(V^2)$ | 稠密圖（$|E| = \Theta(V^2)$） |
| 二元最小堆（Binary Min-Heap） | $O(V)$ | $O(\lg V)$ | $O(\lg V)$ | $O((V + E)\lg V)$ | 稀疏圖，當 $|E| = o(V^2 / \lg V)$ 勝過陣列 |
| 費氏堆積（Fibonacci Heap） | $O(V)$ | 攤還 $O(\lg V)$ | 攤還 $O(1)$ | $O(V \lg V + E)$ | 理論最優（適合 $|E| \gg |V|$） |

（注意：二元最小堆版須搭配第 6.5 節的頂點與陣列索引雙向映射，才能在 $O(\lg V)$ 內完成 `DECREASE-KEY`；且如第 21.2 節所述，一開始所有非源點鍵值皆 $\infty$、源點為 $0$，甚至不需呼叫 `BUILD-MIN-HEAP` 即可在 $O(V)$ 建妥初始堆。）

> **原文引用（PDF p.809）**
> "Historically, the development of Fibonacci heaps was motivated by the observation that Dijkstra’s algorithm typically makes many more DECREASE-KEY calls than EXTRACT-MIN calls, so that any method of reducing the amortized time of each DECREASE-KEY operation to o(lg V) without increasing the amortized time of EXTRACT-MIN would yield an asymptotically faster implementation than with binary heaps."

**要記住的觀點**：因為 `DECREASE-KEY` 次數（$|E|$）通常遠多於 `EXTRACT-MIN`（$|V|$），壓低 `DECREASE-KEY` 的成本正是催生 Fibonacci Heap 的歷史動機。

---

## 重點 9：差分約束系統與線性規劃可行解（22.4）

第 29 章討論一般**線性規劃（Linear Programming）** $Ax \le b$；本節展示一個極實用的特例——只求任意一組**可行解（feasible solution）**，且矩陣 $A$ 每列恰含一個 $1$、一個 $-1$、其餘皆為 $0$，也就是由 $m$ 條**差分約束（difference constraints）**組成的系統（PDF p.812–818）：

$$x_j - x_i \le b_k \quad (1 \le i, j \le n,\; i \ne j,\; 1 \le k \le m)$$

這在實務排程中極常見：例如某黏著劑在時間 $x_1$ 塗抹後至少要等 2 小時才能在時間 $x_2$ 組裝零件，即 $x_2 \ge x_1 + 2 \iff x_1 - x_2 \le -2$。另外，解具有**平移不變性（Lemma 22.8）**：若 $x$ 是解，對任意常數 $d$，$x + d$ 也是解（因為相減後 $d$ 抵銷）；而若所有 $b_k \ge 0$，令所有未知數相等就是平凡解，因此只有至少一個 $b_k < 0$ 時問題才有挑戰性。

**化約為約束圖（Constraint Graph）**（PDF p.815–816）：
- 頂點集 $V = \{v_0, v_1, \dots, v_n\}$：每個未知數 $x_i$ 對應頂點 $v_i$，外加一個**虛擬超級源點 $v_0$**。
- 邊集 $E$：每條不等式 $x_j - x_i \le b_k$ 畫一條有向邊 $(v_i, v_j)$，權重 $w(v_i, v_j) = b_k$；並從 $v_0$ 連向每個 $v_i$ 一條權重為 $0$ 的邊 $(v_0, v_i)$，確保圖中所有頂點與環都能從 $v_0$ 抵達。

> **原文引用（PDF p.815）**
> "The constraint graph includes the additional vertex v0, as we shall see shortly, to guarantee that the graph has some vertex that can reach all other vertices. Thus, the vertex set V consists of a vertex vi for each unknown xi, plus an additional vertex v0. The edge set E contains an edge for each difference constraint, plus an edge (v0, vi) for each unknown xi."

**核心定理（Theorem 22.9）**（PDF p.816–817）：
- **無負權環**：令 $x_i = \delta(v_0, v_i)$ 即為一組可行解！證明只需一行——依三角不等式，對每條邊 $(v_i, v_j)$ 有 $\delta(v_0, v_j) \le \delta(v_0, v_i) + w(v_i, v_j)$，移項恰好就是 $x_j - x_i \le b_k$！
- **有負權環**：把環上所有不等式相加，左側每個 $x_i$ 一加一減全部消為 $0$，右側得到環重 $w(c) < 0$，矛盾 $0 \le w(c) < 0$，故**無任何可行解**。

因為約束圖含 $n + 1$ 點與 $n + m$ 邊（且可能有負權邊），以 $v_0$ 為源執行一次 Bellman-Ford 即可在 $O((n+1)(n+m)) = O(n^2 + nm)$ 時間判定有解性並求出一組解（Exercise 22.4-5 可再優化至 $O(nm)$）。

**要記住的觀點**：差分約束 $x_j - x_i \le b_k$ 在代數形式上與最短路徑的三角不等式完全同構；加一個零權超級源點 $v_0$ 跑 Bellman-Ford，就能同時求解並判定無解。

---

## 重點 10：六大最短路徑與鬆弛性質的完整證明脈絡（22.5）

前面所有演算法的正確性都引用了六大性質，第 22.5 節（PDF p.820–828）將它們嚴格串成一條邏輯推演鏈（對照重點 7 的右圖）：

| 性質名稱 | 原書編號 | 核心陳述 | 證明關鍵一步 |
|---|---|---|---|
| **三角不等式**（Triangle inequality） | Lemma 22.10 | $\forall (u, v) \in E,\; \delta(s, v) \le \delta(s, u) + w(u, v)$ | 最短路徑權重不大於「先到 $u$ 最短再走 $(u, v)$」 |
| **上界性質**（Upper-bound） | Lemma 22.11 | 恆有 $v.d \ge \delta(s, v)$；一旦達標永不再變 | 對鬆弛次數歸納 + 三角不等式；鬆弛只減不增 |
| **無路徑性質**（No-path） | Corollary 22.12 | 若 $s$ 不可達 $v$，恆有 $v.d = \delta(s, v) = \infty$ | 直接由上界性質 $\infty = \delta(s, v) \le v.d$ 得證 |
| **收斂性質**（Convergence） | Lemma 22.14 | 若 $s \leadsto u \to v$ 最短且鬆弛 $(u,v)$ 前 $u.d = \delta(s, u)$，之後恆有 $v.d = \delta(s, v)$ | 鬆弛後 $v.d \le u.d + w(u,v) = \delta(s,v)$（Lemma 22.13 + 22.1），再配上下界 $v.d \ge \delta(s,v)$ 夾出等號 |
| **路徑鬆弛性質**（Path-relaxation） | Lemma 22.15 | 若最短路徑 $p$ 的邊依序被鬆弛，即使中間穿插任意其他鬆弛，終點必達 $v_k.d = \delta(s, v_k)$ | 對路徑步數 $i$ 歸納：基底 $s.d = 0$，每步用收斂性質把正確值往後傳一格 |
| **前驅子圖性質**（Predecessor-subgraph） | Lemma 22.16–22.17 | 無可達負環時，鬆弛全程 $G_\pi$ 皆是以 $s$ 為根的樹；若全體 $v.d = \delta(s,v)$ 則必為最短路徑樹 | 見下方兩步核心拆解 |

> **原文引用（PDF p.823）**
> "If G is initialized by INITIALIZE-SINGLE-SOURCE(G, s) and then a sequence of relaxation steps occurs that includes, in order, relaxing the edges (v0, v1), (v1, v2), … , (vk−1, vk), then vk.d = δ(s, vk) after these relaxations and at all times afterward. This property holds no matter what other edge relaxations occur, including relaxations that are intermixed with relaxations of the edges of p."

（勘誤備註：原書 PDF p.823 Lemma 22.14 證明倒數第三行印作 `= δ(s, u) (by Lemma 22.1 on page 606)`，依上下文應為 `= δ(s, v)`。）

**前驅子圖性質（Lemma 22.16 & 22.17）最精妙的兩步證明直覺**（PDF p.824–828）：
1. **為何 $G_\pi$ 絕不會長出環（Lemma 22.16）？** 假設某次 `RELAX(v_{k-1}, v_k, w)` 在 $G_\pi$ 中造出環 $c = \langle v_0, \dots, v_k \rangle$。對環上前 $k-1$ 條既有樹邊，上次更新後起點估計值只減不增，故有 $v_i.d \ge v_{i-1}.d + w(v_{i-1}, v_i)$；再加上剛造成更新的那條邊滿足**嚴格不等式** $v_k.d > v_{k-1}.d + w(v_{k-1}, v_k)$。沿環加總消去所有 $v_i.d$，立得 $0 > w(c)$，矛盾於「無可達負權環」！又每個點最多一個前驅 $z.\pi$，不可能有兩條路徑匯入同一點（Fig. 22.9），因此 $G_\pi$ 必為以 $s$ 為根的樹。
2. **為何全部 $v.d = \delta(s, v)$ 時，$G_\pi$ 中的路徑就是最短路徑（Lemma 22.17）？** 沿樹中路徑 $p = \langle v_0, \dots, v_k \rangle$ 的每條邊都有 $w(v_{i-1}, v_i) \le v_i.d - v_{i-1}.d = \delta(s, v_i) - \delta(s, v_{i-1})$。把 $i = 1 \dots k$ 全部加起來，右側形成**伸縮級數（telescoping sum）**，中間項全消，剩下 $w(p) \le \delta(s, v_k) - \delta(s, s) = \delta(s, v_k)$；又 $\delta(s, v_k)$ 是下界，故 $w(p) = \delta(s, v_k)$！

**要記住的觀點**：整章證明體系的魔法在於「上界只減不增」與「沿環／沿路徑加總消項」——靠這兩招就把數值收斂與樹狀結構一次證透。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 22 章末的 *Chapter Notes*（PDF p.835–837）梳理了最短路徑演算法從 1950 年代到現代理論界與導航系統的演進：

- **經典起源**：Schrijver 將反覆執行邊鬆弛的一般思想歸功於 **Ford**；**Dijkstra** 演算法發表於 1959 年（當年原文並未提及優先佇列）；**Bellman-Ford** 結合了 Bellman、Ford 與 Moore 的獨立成果，Bellman 同時揭示了最短路徑與差分約束的關聯；DAG 線性時間演算法由 Lawler 記載並視為學界常識（folklore）。
- **整數權重與單調優先佇列突破**：當邊權為非負整數且最大值為 $W$ 時，利用 Dijkstra 的 `EXTRACT-MIN` 輸出單調遞增特性，出現了 Ahuja–Mehlhorn–Orlin–Tarjan、**Thorup**（$O(E \lg \lg V)$）與 **Raman** 的更快界線；對於**無向圖整數權重**，Thorup 更給出 **$O(V + E)$ 線性時間**演算法（不再依賴單調取出，故不屬於 Dijkstra 實作）；Pettie 與 Ramachandran 則將無向圖推廣至任意實數權重。
- **負權圖與現代前沿**：除了 Gabow–Tarjan 與 Goldberg 的經典改進，近年更引入**連續最佳化與電流（electrical flows）**技術（Cohen 等人給出隨機期望時間 $\tilde{O}(E^{10/7} \lg W)$），以及基於快速矩陣乘法的偽多項式時間演算法（Sankowski；Yuster & Zwick 的 $\tilde{O}(W V^\omega)$）。
- **實務工程**：即時導航與路線規劃系統（見 Bast 等人綜述）大多以 Dijkstra 為核心骨架，結合各種預處理巧思，在數百萬點與邊的路網中於不到一秒內完成查詢。

> **原文引用（PDF p.835）**
> "He credits the general idea of repeatedly executing edge relaxations to Ford [148]. Dijkstra’s algorithm [116] appeared in 1959, but it contained no mention of a priority queue. The Bellman-Ford algorithm is based on separate algorithms by Bellman [45] and Ford [149]. The same algorithm is also attributed to Moore [334]."

---

## 精選習題／思考題

- **Exercise 22.1-3 & 22.1-4**（PDF p.799）：如何微調 Bellman-Ford 讓它在最短路徑最多 $m$ 條邊時於 $m + 1$ 輪內**提早終止**？以及如何修改演算法，將所有受負權環影響的頂點正確標記為 $v.d = -\infty$？
- **Exercise 22.3-6 & 22.3-7**（PDF p.811）：構造反例推翻「Dijkstra 會依序鬆弛每條最短路徑上的邊」的常見誤解；並將「尋找最高可靠度通訊路徑（邊機率 $r(u, v) \in [0, 1]$ 相乘最大）」轉化為單源最短路徑問題。
- **Exercise 22.3-9 & 22.3-11**（PDF p.811–812）：當邊權僅取小整數 $\{0, 1, \dots, W\}$ 時如何將 Dijkstra 壓至 $O(WV + E)$；並論證當**只有從源點 $s$ 出發的邊可能為負**（其餘皆非負、無負環）時，Dijkstra 依然正確。
- **Problem 22-1（Yen's improvement to Bellman-Ford）**（PDF p.829–830）：將邊依任意頂點順序分為前向 DAG $E_f$ 與後向 DAG $E_b$，每輪先正向掃 $E_f$ 再反向掃 $E_b$，證明只需 $\lceil |V|/2 \rceil$ 輪即收斂（常數減半但不改漸近複雜度）。
- **Problem 22-3（Arbitrage，匯率套利）**（PDF p.831）：給定 $n \times n$ 匯率表 $R$，利用取負對數將連乘 $> 1$ 的套利循環化約為負權環偵測問題，並設計輸出套利貨幣序列的演算法。

---

## 我的整理：本章帶走的 5 句話

1. **鬆弛是唯一引擎，差別只在順序與次數**：所有單源最短路徑演算法都只靠 `RELAX` 壓低上界 $v.d$；無假設靠 Bellman-Ford 掃 $|V| - 1$ 輪、無環靠拓撲序掃 1 輪、非負靠 Min-PQ 貪婪掃 1 輪。
2. **「非負邊權」與「無負權環」不要混為一談**：負權邊本身完全合法，真正讓最短路徑不存在的是**從源點可達的負權環**；但 Dijkstra 的貪婪夾逼比 Bellman-Ford 更嚴格，連單一負權邊都不能容忍。
3. **看到 DAG 就要反射想到線性時間 $\Theta(V + E)$**：拓撲排序 + 單輪鬆弛同時解決 DAG 最短路徑與 PERT 關鍵路徑（最長路徑），而且完全不怕負權邊。
4. **Dijkstra 的瓶頸在 `DECREASE-KEY` 次數**：$|V|$ 次 `EXTRACT-MIN` 對應至多 $|E|$ 次 `DECREASE-KEY`；稀疏圖用二元堆 $O((V+E)\lg V)$，稠密圖直接用陣列 $O(V^2)$ 反而更乾脆。
5. **差分約束就是披著代數外衣的最短路徑**：任何 $x_j - x_i \le b_k$ 不等式系統都可轉成約束圖加超級源點 $v_0$，跑一次 Bellman-Ford 就能求可行解或靠負環判定無解。

---

## 知識樹定位與對應

- **知識樹位置**：`Ch.6 Heapsort（Priority Queue 與索引映射）` + `Ch.15 Greedy Algorithms` + `Ch.16 Amortized Analysis（聚合分析／Fibonacci Heap）` + `Ch.20 Elementary Graph Algorithms（BFS、拓撲排序）` + `Ch.21 MST（Prim 結構對照）` → **本章 `Ch.22 Single-Source Shortest Paths`** → `Ch.23 All-Pairs Shortest Paths`（Johnson 演算法複用 Bellman-Ford + Dijkstra）+ `Ch.24 Maximum Flow`（Edmonds-Karp 依賴最短增廣路徑）+ `Ch.29 Linear Programming`（一般線性規劃）
- **另一本書對應**：[Thareja 第 13 章 Graphs](../thareja/ch13-graphs.md)（其中 13.8.4 節介紹 Dijkstra 陣列版 $O(V^2)$ 並與 Prim 對照；Thareja 未涵蓋 Bellman-Ford、DAG 最短路徑、差分約束系統，亦無形式化正確性證明）
- **本專案實作對應**：
  - [24-dijkstra/README.md](../../24-dijkstra/README.md)（CSR 加權有向圖、二元堆 lazy 刪除版與陣列 $O(V^2)$ 版 C 實作、驗證 CLRS Fig. 22.6，附 4 題 LeetCode 題解）
  - [25-bellman-ford/README.md](../../25-bellman-ford/README.md)（Bellman-Ford 含提早結束與負環找出、DAG 最短路徑 C 實作、驗證 CLRS Fig. 22.4 與 Fig. 22.5，附 2 題 LeetCode 題解）
