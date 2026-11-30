# 第 23 章：All-Pairs Shortest Paths（全點對最短路徑）

> 對應原書 PDF p.838–868｜**完整版**

## 這章在幹嘛

第 22 章解決了「從單一起點到各點」的最短路徑；本章推進到**全點對最短路徑（All-Pairs Shortest Paths, APSP）**——一次求出有向加權圖 $G = (V, E)$ 中**任意兩頂點 $(u, v)$** 之間的最短路徑權重 $\delta(u, v)$ 與路徑結構（允許負權邊，但假設無負權環）。

如果只會暴力對每個頂點各跑一次單源演算法，在含負邊的稠密圖上跑 $|V|$ 次 Bellman–Ford 會慢到 $O(V^4)$。本章給出三條截然不同、層層遞進的演算法路線：

1. **矩陣乘法與重複平方（23.1）**：依「路徑最多含 $r$ 條邊」做動態規劃，揭示最短路徑與矩陣乘法的代數同構（熱帶半環），由 $\Theta(V^4)$ 加速到 **$\Theta(V^3 \lg V)$**
2. **Floyd–Warshall 與遞移閉包（23.2）**：換一個 DP 視角——改依「允許經過的中繼頂點集合 $\{1, \dots, k\}$」遞推，一舉去掉 $\lg V$ 因子達到 **$\Theta(V^3)$**；把 $(\min, +)$ 換成 $(\lor, \land)$ 即得有向圖**遞移閉包（Transitive Closure）**
3. **Johnson 演算法（23.3）**：針對大型**稀疏圖**，用一次 Bellman–Ford 算出頂點位能 $h(v)$ 做**重新加權（reweighting）**消除所有負邊，再跑 $|V|$ 次 Dijkstra，達到 **$O(V^2 \lg V + VE)$**

---

## 重點 1：問題定義、真實應用與「$|V|$ 次單源演算法」基準線

作者開場先破除一個教科書迷思：「計算地圖冊裡 100 座城市兩兩距離表」其實**不算**真正的 APSP 應用——因為道路圖的頂點是路口（美國約有 30 萬個號誌路口及更多無號誌路口），不會對全部路口求兩兩距離。真正典範的應用是求通訊網路的**直徑（diameter）**：所有最短路徑當中最長的那一條，代表訊息在網路中可能經歷的最長傳輸延遲（PDF p.838）。

> **原文引用（PDF p.838）**
> "A legitimate application of all-pairs shortest paths is to determine the diameter of a network: the longest of all shortest paths. If a directed graph models a communication network, with the weight of an edge indicating the time required for a message to traverse a communication link, then the diameter gives the longest possible transit time for a message in the network."

在介紹專屬演算法前，先建立「把第 22 章單源演算法跑 $|V|$ 次」的基準線（PDF p.839）：

| 基準作法 | 適用條件 | 優先佇列實作 | 總時間複雜度 |
|---|---|---|---|
| $|V|$ 次 Dijkstra | 邊權皆非負 | 線性陣列 | $O(V^3 + VE) = O(V^3)$ |
| $|V|$ 次 Dijkstra | 邊權皆非負 | Binary min-heap | $O(V(V+E)\lg V)$；若 $|E|=\Omega(V)$ 為 $O(VE\lg V)$ |
| $|V|$ 次 Dijkstra | 邊權皆非負 | Fibonacci heap | $O(V^2 \lg V + VE)$ |
| $|V|$ 次 Bellman–Ford | 允許負權邊 | — | $O(V^2 E)$；稠密圖上為 $O(V^4)$ |

與第 22 章不同，本章多數演算法以**鄰接矩陣（adjacency matrix）** $W = (w_{ij})$ 表示 $n = |V|$ 個頂點的圖（唯有 23.3 的 Johnson 演算法使用鄰接串列），其中式 (23.1) 定義：

$$w_{ij} = \begin{cases} 0 & \text{if } i = j, \\ \text{directed edge } (i, j) \text{ 的權重} & \text{if } i \ne j \text{ and } (i, j) \in E, \\ \infty & \text{if } i \ne j \text{ and } (i, j) \notin E. \end{cases}$$

> **原文引用（PDF p.839）**
> "Unlike the single-source algorithms, which assume an adjacency-list representation of the graph, most of the algorithms in this chapter represent the graph by an adjacency matrix. (Johnson’s algorithm for sparse graphs, in Section 23.3, uses adjacency lists.)"

**要記住的觀點**：有負權邊時，暴力跑 $|V|$ 次 Bellman–Ford 在稠密圖要 $O(V^4)$；全章的目標就是用更聰明的 DP 與重新加權大幅突破這個瓶頸。

---

## 重點 2：前驅矩陣 $\Pi$ 與最短路徑重建

完整的 APSP 解答除了輸出距離矩陣 $D = (\delta(i, j))$，還應包含**前驅矩陣（predecessor matrix）** $\Pi = (\pi_{ij})$：當 $i = j$ 或從 $i$ 到 $j$ 無路徑時 $\pi_{ij} = \text{NIL}$；否則 $\pi_{ij}$ 是某條 $i \leadsto j$ 最短路徑上 $j$ 的前驅頂點（PDF p.840）。

> **原文引用（PDF p.840）**
> "A full solution to the all-pairs shortest-paths problem includes not only the shortest-path weights but also a predecessor matrix Π = (πij), where πij is NIL if either i = j or there is no path from i to j, and otherwise πij is the predecessor of j on some shortest path from i. Just as the predecessor subgraph Gπ from Chapter 22 is a shortest-paths tree for a given source vertex, the subgraph induced by the ith row of the Π matrix should be a shortest-paths tree with root i."

矩陣 $\Pi$ 的第 $i$ 列誘發的前驅子圖 $G_{\pi, i} = (V_{\pi, i}, E_{\pi, i})$ 即是以 $i$ 為根的**最短路徑樹**。只要 $G_{\pi, i}$ 確實是樹，就能用遞迴程序印出 $i$ 到 $j$ 的路徑（PDF p.840）：

```text
PRINT-ALL-PAIRS-SHORTEST-PATH(Π, i, j)
1  if i == j
2      print i
3  elseif π_ij == NIL
4      print "no path from" i "to" j "exists"
5  else PRINT-ALL-PAIRS-SHORTEST-PATH(Π, i, π_ij)
6      print j
```

本章矩陣記號慣例（PDF p.841）：大寫字母（$W, L, D$）表矩陣、小寫下標（$w_{ij}, l_{ij}, d_{ij}$）表元素、括號上標（如 $L^{(r)}, D^{(k)}$）表迭代次序而非冪次。

---

## 重點 3：矩陣乘法視角的 DP——以「邊數上限 $r$」遞推（23.1）

23.1 節套用第 14 章動態規劃前三步（刻畫最優結構 → 定義遞迴式 → 由下而上計算）。

**步驟 1（最優子結構）**：假設圖中無負權環，考慮從 $i$ 到 $j$、**最多包含 $r$ 條邊**的最短路徑 $p$。若 $i \ne j$，把最後一條邊拆出來：$p = i \stackrel{p'}{\leadsto} k \to j$，其中 $p'$ 最多含 $r - 1$ 條邊。依 **Lemma 22.1**（最短路徑的子路徑必為最短路徑），$p'$ 必是從 $i$ 到 $k$ 最多含 $r - 1$ 條邊的最短路徑（PDF p.842）。

**步驟 2（遞迴式）**：定義 $l_{ij}^{(r)}$ 為從 $i$ 到 $j$、最多含 $r$ 條邊的最短路徑權重（PDF p.842–843）：

- 基底 $r = 0$（式 23.2）：$l_{ij}^{(0)} = 0$（若 $i = j$），否則 $\infty$。
- 遞推 $r \ge 1$（式 23.3）：因為對所有 $j$ 都有 $w_{jj} = 0$，「維持原路徑（最多 $r-1$ 條邊）」其實已經被 $k = j$ 那一項涵蓋，因此可化簡成單一 $\min$：
  $$l_{ij}^{(r)} = \min\!\left(l_{ij}^{(r-1)},\ \min_{1 \le k \le n}\left\{l_{ik}^{(r-1)} + w_{kj}\right\}\right) = \min_{1 \le k \le n}\left\{l_{ik}^{(r-1)} + w_{kj}\right\}$$
- **何時停止（式 23.4）**：無負權環時，任何非簡單路徑的環權重皆 $\ge 0$，刪去所有環可得不更重的**簡單路徑（simple path）**，而 $n$ 個頂點的簡單路徑最多只有 $n - 1$ 條邊，因此：
  $$\delta(i, j) = l_{ij}^{(n-1)} = l_{ij}^{(n)} = l_{ij}^{(n+1)} = \cdots$$

> **原文引用（PDF p.842）**
> "If the graph contains no negative-weight cycles, then whenever δ(i, j) < ∞, there is a shortest path from vertex i to vertex j that is simple. (A path p from i to j that is not simple contains a cycle. Since each cycle’s weight is nonnegative, removing all cycles from the path leaves a simple path with weight no greater than p’s weight.)"

**要記住的觀點**：無負權環保證最優解必可在 $n - 1$ 條邊以內達成，且超過 $n - 1$ 之後矩陣永遠停在定點 $L^{(n-1)}$——這正是後面「重複平方」敢放心乘過頭的數學根基。

---

## 重點 4：`EXTEND-SHORTEST-PATHS`、熱帶半環與 `SLOW-APSP`（23.1）

由下而上計算 $L^{(0)}, L^{(1)}, \dots, L^{(n-1)}$ 的核心是每次「把所有路徑多延伸一條邊」的 `EXTEND-SHORTEST-PATHS`（三層迴圈耗時 $\Theta(n^3)$，呼叫前輸出矩陣 $L^{(r)}$ 先全填 $\infty$，PDF p.843）：

```text
EXTEND-SHORTEST-PATHS(L^(r-1), W, L^(r), n)
1  // Assume that the elements of L^(r) are initialized to ∞.
2  for i = 1 to n
3      for j = 1 to n
4          for k = 1 to n
5              l^(r)_ij = min(l^(r)_ij, l^(r-1)_ik + w_kj)
```

把它與第 4 章標準矩陣乘法 $c_{ij} = \sum_{k=1}^{n} a_{ik} \cdot b_{kj}$（式 23.5）對照，竟只是把代數運算換掉而已（PDF p.844 與註腳 2 PDF p.868）：

| 角色 | 標準矩陣乘法 `MATRIX-MULTIPLY` | 最短路徑 `EXTEND-SHORTEST-PATHS`（**Tropical Semiring 熱帶半環**） |
|---|---|---|
| 匯總運算 $\oplus$ | $+$（單位元 $0$） | $\min$（單位元 $\infty$） |
| 結合運算 $\otimes$ | $\cdot$（單位元 $1$） | $+$（單位元 $0$） |
| 矩陣「乘積」意義 | $C = A \cdot B$ | $L^{(r)} = L^{(r-1)} \cdot W = W^r$ |

> **原文引用（PDF p.844）**
> "Making these changes to EXTEND-SHORTEST-PATHS, and also replacing ∞ (the identity for min) by 0 (the identity for +), yields the procedure MATRIX-MULTIPLY."

`SLOW-APSP(W, L^(0), n)` 用雙矩陣 `L`、`M` 依序計算 $W^1, W^2, \dots, W^{n-1}$（PDF p.845–846）：呼叫 $n - 1$ 次 $\Theta(n^3)$ 的 `EXTEND-SHORTEST-PATHS`，總時間為 **$\Theta(n^4)$**（矩陣指派與歸 $\infty$ 各為 $\Theta(n^2)$，不影響主導項）——這跟稠密圖上跑 $|V|$ 次 Bellman–Ford 一樣慢，真正威力在下一節的重複平方。

---

## 重點 5：重複平方法 `FASTER-APSP`——壓至 $\Theta(V^3 \lg V)$（23.1）

我們其實根本不需要中間的 $L^{(1)}, L^{(2)}, \dots, L^{(n-2)}$，只要最後的 $L^{(n-1)}$！結合兩個關鍵性質（PDF p.846）：
1. **定點性質**：對所有 $r \ge n - 1$ 皆有 $L^{(r)} = L^{(n-1)}$（多乘不會把結果乘壞）。
2. **結合律（Associativity）**：`EXTEND-SHORTEST-PATHS` 定義的矩陣乘法滿足結合律（Exercise 23.1-4）。

> **原文引用（PDF p.846）**
> "Bear in mind that the goal is not to compute all the L(r) matrices: only the matrix L(n−1) matters. Recall that in the absence of negative-weight cycles, equation (23.4) implies L(r) = L(n−1) for all integers r ≥ n − 1. Just as traditional matrix multiplication is associative, so is matrix multiplication defined by the EXTEND-SHORTEST-PATHS procedure (see Exercise 23.1-4)."

因此可以用**重複平方法（repeated squaring）**，每次把矩陣自乘：$W^1 \to W^2 \to W^4 \to \dots \to W^{2^{\lceil \lg(n-1) \rceil}} = L^{(n-1)}$（PDF p.847）：

```text
FASTER-APSP(W, n)
1  let L and M be new n × n matrices
2  L = W
3  r = 1
4  while r < n - 1
5      M = ∞
6      EXTEND-SHORTEST-PATHS(L, L, M, n)   // compute M = L^2
7      r = 2r
8      L = M
9  return L
```

迴圈只執行 $\lceil \lg(n - 1) \rceil$ 次，每次呼叫 $\Theta(n^3)$，總時間降為 **$\Theta(n^3 \lg n)$**。作者特別指出：這段程式非常精簡、不含複雜資料結構，因此 $\Theta$ 符號隱藏的常數因子極小（PDF p.847）。

**要記住的觀點**：靠「結合律 + $r \ge n-1$ 後結果收斂不變」，重複平方把 $n - 1$ 次矩陣乘法砍到 $\lceil \lg(n - 1) \rceil$ 次，實現 $\Theta(V^3 \lg V)$。

---

## 重點 6：Floyd–Warshall 核心——以「中繼頂點 $\{1, \dots, k\}$」作 DP（23.2）

23.2 節換了一種刻畫路徑結構的方式，一舉消掉 $\lg V$ 因子。對於簡單路徑 $p = \langle v_1, v_2, \dots, v_l \rangle$，除了起點 $v_1$ 與終點 $v_l$ 之外的頂點 $\{v_2, \dots, v_{l-1}\}$ 稱為**中繼頂點（intermediate vertices）**（PDF p.849）。

> **原文引用（PDF p.849）**
> "In the Floyd-Warshall algorithm, we characterize the structure of a shortest path differently from how we characterized it in Section 23.1. The Floyd-Warshall algorithm considers the intermediate vertices of a shortest path, where an intermediate vertex of a simple path p = 〈v1, v2, … , vl〉 is any vertex of p other than v1 or vl, that is, any vertex in the set {v2, v3, … , vl−1}."

**最優子結構（CLRS Fig. 23.3，PDF p.850–851）**：考慮從 $i$ 到 $j$、所有中繼頂點都取自 $\{1, 2, \dots, k\}$ 的最短（簡單）路徑 $p$，只需對頂點 $k$ 做二分討論：
- **情形 1（不經過 $k$）**：$p$ 的中繼頂點其實全在 $\{1, \dots, k-1\}$ 裡，權重即 $d_{ij}^{(k-1)}$。
- **情形 2（經過 $k$）**：把 $p$ 拆成 $i \stackrel{p_1}{\leadsto} k \stackrel{p_2}{\leadsto} j$。因為 $p$ 是簡單路徑，$k$ 只出現一次，因此 $p_1$ 與 $p_2$ 皆**不以 $k$ 為中繼頂點**——兩者的中繼頂點都落在 $\{1, \dots, k-1\}$，且由 Lemma 22.1 各自是最短路徑！總權重為 $d_{ik}^{(k-1)} + d_{kj}^{(k-1)}$。

![全點對最短路徑的兩種 DP 結構對照：邊數擴展 (23.1) vs. 中繼頂點擴展 (23.2)](images/ch23-dp-substructure-comparison.png)

由此得到遞推式 (23.6)（PDF p.851）：當 $k = 0$ 時不允許任何中繼點，故 $d_{ij}^{(0)} = w_{ij}$；當 $k \ge 1$ 時：

$$d_{ij}^{(k)} = \min\!\left(d_{ij}^{(k-1)},\ d_{ik}^{(k-1)} + d_{kj}^{(k-1)}\right)$$

全部 $n$ 個頂點開放完畢後的 $D^{(n)}$ 即為最終距離矩陣（$\delta(i, j) = d_{ij}^{(n)}$）。偽代碼骨架（PDF p.851）：

```text
FLOYD-WARSHALL(W, n)
1  D^(0) = W
2  for k = 1 to n
3      let D^(k) = (d^(k)_ij) be a new n × n matrix
4      for i = 1 to n
5          for j = 1 to n
6              d^(k)_ij = min(d^(k-1)_ij, d^(k-1)_ik + d^(k-1)_kj)
7  return D^(n)
```

> **原文引用（PDF p.852）**
> "The running time of the Floyd-Warshall algorithm is determined by the triply nested for loops of lines 2–6. Because each execution of line 6 takes O(1) time, the algorithm runs in Θ(n³) time. As in the final algorithm in Section 23.1, the code is tight, with no elaborate data structures, and so the constant hidden in the Θ-notation is small. Thus, the Floyd-Warshall algorithm is quite practical for even moderate-sized input graphs."

**空間優化（Exercise 23.2-4，PDF p.856–857）**：原始版本保留全部 $D^{(k)}$ 需 $\Theta(n^3)$ 空間；實際上可以直接拿掉所有上標、在同一張矩陣 $D$ 上原地更新（`FLOYD-WARSHALL'`），空間降為 **$\Theta(n^2)$**（白話直覺：在無負權環前提下，第 $k$ 階段讀取到的 $d_{ik}$ 與 $d_{kj}$ 的值都不會因為先被同階段更新而變小，因為繞回 $k$ 自己只會加非負環權重）。

**要記住的觀點**：Floyd–Warshall 的神來之筆在於改用「中繼點編號上限 $k$」作階段變數——每個階段對每對 $(i, j)$ 只需 $O(1)$ 二選一，因此總時間精準壓在 $\Theta(V^3)$，且最外層迴圈必定是 `k`。

---

## 重點 7：Floyd–Warshall 的路徑重建——前驅矩陣 $\Pi^{(k)}$（23.2）

要在 Floyd–Warshall 中還原實際路徑，書中列出兩種作法（PDF p.852–854）：
1. **事後反推**：先算完距離矩陣 $D$，再花 $O(n^3)$ 從 $D$ 與 $W$ 反推 $\Pi$（Exercise 23.1-7）。
2. **同步維護 $\Pi^{(0)}, \Pi^{(1)}, \dots, \Pi^{(n)}$**：$\pi_{ij}^{(k)}$ 定義為「中繼點全在 $\{1, \dots, k\}$ 的 $i \leadsto j$ 最短路徑上，$j$ 的前驅頂點」。

> **原文引用（PDF p.853）**
> "For k ≥ 1, if the path has k as an intermediate vertex, so that it is i ⇝ k ⇝ j where k ≠ j, then choose as the predecessor of j on this path the same vertex as the predecessor of j chosen on a shortest path from k with all intermediate vertices in the set {1, 2, … , k − 1}."

遞推公式如下（式 23.7 與 23.8，PDF p.853–854）：
- **$k = 0$**：若 $i = j$ 或 $w_{ij} = \infty$，則 $\pi_{ij}^{(0)} = \text{NIL}$；否則 $\pi_{ij}^{(0)} = i$。
- **$k \ge 1$**：
  $$\pi_{ij}^{(k)} = \begin{cases} \pi_{ij}^{(k-1)} & \text{if } d_{ij}^{(k-1)} \le d_{ik}^{(k-1)} + d_{kj}^{(k-1)}, \\ \pi_{kj}^{(k-1)} & \text{if } d_{ij}^{(k-1)} > d_{ik}^{(k-1)} + d_{kj}^{(k-1)}. \end{cases}$$

注意等號條件放在**不改動**那一支（$\le$）：只有在嚴格變短時才改採 $\pi_{kj}^{(k-1)}$。若像 Exercise 23.2-5 改成 $\ge$ 時覆寫，圖中存在 $0$ 權環時可能在前驅子圖中製造出環，破壞最短路徑樹性質。

**要記住的觀點**：同步維護 $\Pi^{(k)}$ 時，繞道 $k$ 嚴格變短就把 $j$ 的前驅換成「$k \leadsto j$ 路徑上 $j$ 的前驅 $\pi_{kj}^{(k-1)}$」，等長時保持原狀以保樹無環。

---

## 重點 8：有向圖的遞移閉包（Transitive Closure）（23.2）

若不關心邊權重，只想知道任意兩點 $(i, j)$ 之間**有沒有路徑可達**，這就是求有向圖 $G = (V, E)$ 的**遞移閉包（transitive closure）** $G^* = (V, E^*)$，其中 $E^* = \{(i, j) : G \text{ 中存在從 } i \text{ 到 } j \text{ 的路徑}\}$（PDF p.854）。

做法一：把每條邊設權重 $1$ 直接跑 Floyd–Warshall（$d_{ij} < n$ 即代表可達），耗時 $\Theta(n^3)$。  
做法二（`TRANSITIVE-CLOSURE`，PDF p.854–855）：把 Floyd–Warshall 裡的算術運算 $(\min, +)$ 直接換成布林邏輯運算 $(\lor, \land)$，定義布林值 $t_{ij}^{(k)} \in \{0, 1\}$ 表示是否存在中繼點全在 $\{1, \dots, k\}$ 的 $i \leadsto j$ 路徑：
- $t_{ij}^{(0)} = 1$ 若 $i = j$ 或 $(i, j) \in E$，否則 $0$（式 23.9）。
- $t_{ij}^{(k)} = t_{ij}^{(k-1)} \lor \left(t_{ik}^{(k-1)} \land t_{kj}^{(k-1)}\right)$（$k \ge 1$）。

```text
TRANSITIVE-CLOSURE(G, n)
1  initialize T^(0): t^(0)_ij = 1 if i == j or (i, j) ∈ G.E else 0
2  for k = 1 to n
3      let T^(k) be a new n × n matrix
4      for i = 1 to n
5          for j = 1 to n
6              t^(k)_ij = t^(k-1)_ij ∨ (t^(k-1)_ik ∧ t^(k-1)_kj)
7  return T^(n)
```

> **原文引用（PDF p.856）**
> "The TRANSITIVE-CLOSURE procedure, like the Floyd-Warshall algorithm, runs in Θ(n³) time. On some computers, though, logical operations on single-bit values execute faster than arithmetic operations on integer words of data. Moreover, because the direct transitive-closure algorithm uses only boolean values rather than integer values, its space requirement is less than the Floyd-Warshall algorithm’s by a factor corresponding to the size of a word of computer storage."

**要記住的觀點**：布林版 `TRANSITIVE-CLOSURE` 漸近時間雖與 Floyd–Warshall 同為 $\Theta(n^3)$，但單 bit 邏輯運算實務上更快，且空間省下一個機器字組（word size）倍率。

---

## 重點 9：Johnson 演算法核心——重新加權與 Lemma 23.1（23.3）

對於大型**稀疏圖**（$|E| \ll |V|^2$），$\Theta(V^3)$ 的 Floyd–Warshall 顯得太重。如果邊權全非負，跑 $|V|$ 次 Dijkstra（搭配 Fibonacci heap）只要 $O(V^2 \lg V + VE)$；但如果圖裡**有負權邊**怎麼辦？**Johnson 演算法**用**重新加權（reweighting）**把負邊「洗成」非負邊，同時不改變任何最短路徑（PDF p.858）。

> **原文引用（PDF p.858）**
> "Johnson’s algorithm uses the technique of reweighting, which works as follows. If all edge weights w in a graph G = (V, E) are nonnegative, Dijkstra’s algorithm can find shortest paths between all pairs of vertices by running it once from each vertex. With the Fibonacci-heap min-priority queue, the running time of this all-pairs algorithm is O(V² lg V + VE). If G has negative-weight edges but no negative-weight cycles, first compute a new set of nonnegative edge weights so that Dijkstra’s algorithm applies."

新權重函數 $\hat{w}$ 必須同時滿足兩大條件（PDF p.858）：
1. **保留最短路徑**：對所有 $u, v \in V$，路徑 $p$ 在 $w$ 下是最短路徑 $\iff$ $p$ 在 $\hat{w}$ 下也是最短路徑。
2. **全面非負**：對所有邊 $(u, v) \in E$，皆有 $\hat{w}(u, v) \ge 0$。

**如何滿足條件 1？——Lemma 23.1 與伸縮和（PDF p.859–860）**：
對任意頂點函數（可直覺理解為頂點的「位能」或「高度」）$h : V \to \mathbb{R}$，定義新邊權（式 23.10）：
$$\hat{w}(u, v) = w(u, v) + h(u) - h(v)$$

證明最關鍵的一步是**伸縮和（telescoping sum）**：對任意路徑 $p = \langle v_0, v_1, \dots, v_k \rangle$ 加總，所有中間頂點的 $-h(v_i)$ 與 $+h(v_i)$ **成對完全抵消**，只剩下頭尾兩端（式 23.11）：
$$\hat{w}(p) = \sum_{i=1}^{k} \bigl(w(v_{i-1}, v_i) + h(v_{i-1}) - h(v_i)\bigr) = w(p) + h(v_0) - h(v_k)$$

> **原文引用（PDF p.860）**
> "Therefore, any path p from v0 to vk has ŵ(p) = w(p) + h(v0) − h(vk). Because h(v0) and h(vk) do not depend on the path, if one path from v0 to vk is shorter than another using weight function w, then it is also shorter using ŵ."

因為平移量 $h(v_0) - h(v_k)$ **只跟起終點有關、完全不依賴路徑怎麼走或有幾條邊**，所有從 $v_0$ 到 $v_k$ 的路徑長度同步平移相同常數，排名完全不動！同理，對任何環 $c$（$v_0 = v_k$），$\hat{w}(c) = w(c) + h(v_0) - h(v_k) = w(c)$，故原圖有負權環 $\iff$ 新圖有負權環。（勘誤備註：PDF p.860 倒數第二式把 $\hat{w}(c) = w(c) + h(v_0) - h(v_k)$ 誤印成 `+ h(vk)`，由式 23.11 應為 `- h(vk)` 才能抵消為 $w(c)$。）

**如何滿足條件 2？——加入虛擬源點 $s$ + 三角不等式（PDF p.860–861）**：
1. 建構擴增圖 $G' = (V', E')$：新增虛擬頂點 $s \notin V$，並對每個 $v \in V$ 連一條權重 $w(s, v) = 0$ 的有向邊。因沒有邊指向 $s$，$s$ 不會出現在原圖任兩點的最短路徑中，且 $G'$ 無負權環 $\iff$ $G$ 無負權環。
2. 從 $s$ 在 $G'$ 上跑一次 Bellman–Ford（$O(VE)$），設 $h(v) = \delta(s, v)$。
3. 依據第 22 章**三角不等式（Lemma 22.10）**：對所有邊 $(u, v) \in E'$ 必有 $h(v) \le h(u) + w(u, v)$，移項立刻保證 $\hat{w}(u, v) = w(u, v) + h(u) - h(v) \ge 0$！

![Johnson 演算法（23.3）：虛擬源點、位能重新加權與伸縮和證明](images/ch23-johnson-reweighting.png)

**要記住的觀點**：Johnson 演算法的靈魂就是兩步神配合——「位能差伸縮和」保住最短路徑順序，「虛擬源點 + 三角不等式」保證新邊權全非負。

---

## 重點 10：`JOHNSON` 演算法流程、複雜度與全章總比較（23.3）

把上述步驟組合起來，即得完整的 `JOHNSON(G, w)`（輸入以鄰接串列儲存，PDF p.862–863）：

```text
JOHNSON(G, w)
 1  compute G', where G'.V = G.V ∪ {s},
        G'.E = G.E ∪ {(s, v) : v ∈ G.V}, and w(s, v) = 0 for all v ∈ G.V
 2  if BELLMAN-FORD(G', w, s) == FALSE
 3      print "the input graph contains a negative-weight cycle"
 4  else for each vertex v ∈ G'.V
 5          set h(v) = δ(s, v) computed by Bellman-Ford
 6      for each edge (u, v) ∈ G'.E
 7          ŵ(u, v) = w(u, v) + h(u) - h(v)
 8      let D = (d_uv) be a new n × n matrix
 9      for each vertex u ∈ G.V
10          run DIJKSTRA(G, ŵ, u) to compute δ̂(u, v) for all v ∈ G.V
11          for each vertex v ∈ G.V
12              d_uv = δ̂(u, v) + h(v) - h(u)
13      return D
```

最後第 12 行由式 (23.11) 反解出原圖真實最短距離：$d_{uv} = \hat{\delta}(u, v) + h(v) - h(u)$。

> **原文引用（PDF p.863）**
> "If the min-priority queue in Dijkstra’s algorithm is implemented by a Fibonacci heap, Johnson’s algorithm runs in O(V² lg V + VE) time. The simpler binary min-heap implementation yields a running time of O(VE lg V), which is still asymptotically faster than the Floyd-Warshall algorithm if the graph is sparse."

最後總結本章四種主要 APSP 演算法的取捨：

| 演算法 | 圖表示法 | 允許負權邊 | 偵測負權環 | 時間複雜度 | 適用場景 |
|---|---|---|---|---|---|
| `SLOW-APSP`（23.1） | 鄰接矩陣 | 是 | 可擴充 | $\Theta(V^4)$ | 教學過渡（展示矩陣乘法同構） |
| `FASTER-APSP`（23.1） | 鄰接矩陣 | 是 | 可擴充（Ex. 23.1-9） | $\Theta(V^3 \lg V)$ | 展示重複平方與熱帶半環威力 |
| **Floyd–Warshall**（23.2） | 鄰接矩陣 | 是 | 可偵測（Ex. 23.2-6） | **$\Theta(V^3)$** | 稠密圖、中小型圖、程式碼極簡（原地 $\Theta(V^2)$ 空間） |
| **Johnson**（23.3） | 鄰接串列 | 是 | 內建（Bellman–Ford） | **$O(V^2 \lg V + VE)$**（Fib. Heap）<br>**$O(VE \lg V)$**（Binary Heap） | 大型**稀疏圖**（漸近嚴格優於 Floyd–Warshall） |

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 23 章末的 *Chapter Notes*（PDF p.866–868）梳理了 APSP 的歷史起源、突破立方界線的進展與代數統一框架：

- **經典演算法起源**：Lawler 將矩陣乘法法歸於民間共識（folklore）；**Floyd** 基於 **Warshall** 的布林矩陣遞移閉包定理提出 Floyd–Warshall；**Johnson** 提出稀疏圖重新加權法。
- **突破 $O(V^3)$ 與快速矩陣乘法路線**：
  - **Fredman** 以 $O(V^{5/2})$ 次邊權和比較給出略快於立方時間的演算法；後續多次改進，目前最快者為 **Williams** 的亞立方（sub-cubic）演算法。
  - 另一支路線借重快速矩陣乘法 $O(n^\omega)$：Galil & Margalit 與 Seidel 對無向無權圖給出 $O(V^\omega p(V))$（$p$ 為多對數函數）；Shoshan & Zwick 對邊權為 $\{1, \dots, W\}$ 的無向圖做到 $O(W V^\omega p(VW))$；Zwick 對有向圖做到 $\tilde{O}(W^{1/(4-\omega)} V^{2 + 1/(4-\omega)})$。
- **稀疏圖與動態圖研究**：Karger、Koller & Phillips 與 McGeoch 提出與「參與最短路徑的邊集合 $E^*$」相關的 $O(VE^* + V^2 \lg V)$ 界線；Pettie 與 Hagerup 藉分量階層做到 $O(VE + V^2 \lg\lg V)$。動態圖方面，Baswana、Hariharan & Sen 研究遞減式（decremental，支援刪邊與查詢）隨機演算法，Demetrescu & Italiano 則在邊權有界時支援同時增刪邊（全動態）。
- **代數大統一——閉半環（Closed Semiring）**：Aho、Hopcroft 與 Ullman 提出 closed semiring 框架，將 Floyd–Warshall 與遞移閉包統一為同一套演算法的不同實例；Maggs 與 Plotkin 甚至用來求 MST。

> **原文引用（PDF p.866）**
> "Lawler [276] has a good discussion of the all-pairs shortest-paths problem. He attributes the matrix-multiplication algorithm to the folklore. The Floyd-Warshall algorithm is due to Floyd [144], who based it on a theorem of Warshall [450] that describes how to compute the transitive closure of boolean matrices. Johnson’s algorithm is taken from [238]."

> **原文引用（PDF p.867）**
> "Aho, Hopcroft, and Ullman [5] defined an algebraic structure known as a “closed semiring,” which serves as a general framework for solving path problems in directed graphs. Both the Floyd-Warshall algorithm and the transitive-closure algorithm from Section 23.2 are instantiations of an all-pairs algorithm based on closed semirings."

---

## 精選習題／思考題

- **Exercise 23.1-5**（PDF p.848）：如何將單源最短路徑問題表達成「矩陣與向量的乘積」，並說明其計算過程為何對應到類似 Bellman–Ford 的演算法？（打通第 22 章與 23.1 節的代數連結。）
- **Exercise 23.2-4 & 23.2-6**（PDF p.856–857）：證明拿掉所有上標、原地更新的 `FLOYD-WARSHALL'` 依然正確（空間由 $\Theta(n^3)$ 降至 $\Theta(n^2)$），並說明如何直接從 Floyd–Warshall 的輸出判斷負權環（檢查主對角線是否出現負值）。
- **Exercise 23.3-4 & 23.3-6**（PDF p.864）：拆解兩個經典錯誤直覺——為何不能把全部邊同減最小權重 $w^*$ 來消除負邊（Greenstreet 教授的陷阱），以及為何不能省去虛擬源點 $s$ 直接拿原圖某頂點當起點（Michener 教授的陷阱：非強連通圖會冒出 $\infty - \infty$，強連通圖才行）。
- **Problem 23-1（Transitive closure of a dynamic graph）**（PDF p.865）：當有向圖從空邊開始逐次**插入邊**時，如何單次 $O(V^2)$ 更新遞移閉包、證明最壞單次必達 $\Omega(V^2)$，並設計一個讓任意 $r$ 次插入總時間受控於 $O(V^3)$ 的增量演算法。
- **Problem 23-2（Shortest paths in $\epsilon$-dense graphs）**（PDF p.865–866）：在邊數 $|E| = \Theta(V^{1+\epsilon})$（$0 < \epsilon \le 1$）的 $\epsilon$-稠密圖上，用較簡單的 $d$-ary min-heap（對應 Problem 6-2）選取適當的 $d$，無需 Fibonacci heap 即可讓單源達到 $O(E)$、全點對（含負權邊）達到 $O(VE)$。（勘誤備註：PDF p.865 題 (a) 誤印 `d = Θ(nπ)`，由後文 `0 < α ≤ 1` 可知應為 $d = \Theta(n^\alpha)$。）

---

## 我的整理：本章帶走的 5 句話

1. **同一條最優子結構，換個 DP 狀態參數就能省一個 $\lg V$**：按「最多 $r$ 條邊」遞推得矩陣乘法與重複平方 $\Theta(V^3 \lg V)$；改按「允許中繼點 $\{1, \dots, k\}$」遞推得 Floyd–Warshall $\Theta(V^3)$。
2. **最短路徑與矩陣乘法是同一個代數骨架**：把標準乘法的 $(+, \cdot)$ 換成熱帶半環 $(\min, +)$ 就是路徑延伸；把 Floyd–Warshall 的 $(\min, +)$ 換成 $(\lor, \land)$ 就是遞移閉包。
3. **Floyd–Warshall 工程口訣：`k` 必在外層、可原地 $\Theta(V^2)$、對角線負值抓負環**：三層迴圈常數極小，是中小型與稠密圖的最短路徑首選。
4. **Johnson 演算法靠「位能差伸縮和 + 虛擬源點」為稀疏負權圖解鎖 Dijkstra**：$\hat{w}(u, v) = w(u, v) + h(u) - h(v)$ 讓中間點全部抵消而不變最短路，Bellman–Ford 的三角不等式保證 $\hat{w} \ge 0$；千萬別誤以為「每條邊同加常數」能達到同樣效果。
5. **選型一眼決策**：稠密圖或圖小選 **Floyd–Warshall（$\Theta(V^3)$）**；大型稀疏圖含負邊選 **Johnson（$O(V^2 \lg V + VE)$ 或 $O(VE \lg V)$）**；稀疏且全非負權直接跑 **$|V|$ 次 Dijkstra**。

---

## 知識樹定位與對應

- **知識樹位置**：`Ch.4 Divide-and-Conquer（矩陣乘法）` + `Ch.14 Dynamic Programming` + `Ch.22 Single-Source Shortest Paths（Bellman–Ford、Dijkstra、三角不等式與 Lemma 22.1）` → **本章 `Ch.23 All-Pairs Shortest Paths`** → `Ch.24 Maximum Flow`（後續網路流問題）+ `Ch.28 Matrix Operations`（快速矩陣乘法與代數背景）
- **另一本書對應**：[Thareja 第 13 章 Graphs（13.8.3–13.8.6）](../thareja/ch13-graphs.md)
  - **關鍵差異**：Thareja 13.8.5–13.8.6 以教學範例介紹 **Warshall 演算法**（遞移閉包）與 **Modified Warshall 演算法**（即 Floyd–Warshall，且把主對角線 `0` 一併替換為 $\infty$ 以求最短非空迴路），未涵蓋矩陣乘法重複平方（23.1）、前驅矩陣 $\Pi^{(k)}$ 建構與稀疏圖的 **Johnson 演算法**（23.3）；CLRS 完整展開三大家族的嚴格數學推導、熱帶半環同構與複雜度比較。
- **本專案實作對應**：[26-floyd-warshall/README.md](../../26-floyd-warshall/README.md)（含 C 語言原地版 Floyd–Warshall、`next` 路徑還原、主對角線負環偵測、Warshall 遞移閉包、以 CLRS Fig. 23.4 與 1,000 張隨機位能負權圖對照 $|V|$ 次 Bellman–Ford 驗證之 `test_floyd.c`，以及 3 題 LeetCode 題解）
