# 第 35 章：Approximation Algorithms（近似演算法）

> 對應原書 PDF p.1423–1465｜**精簡版**

## 這章在幹嘛

第 34 章說很多重要問題是 NP 完全，但它們太重要了，不能就此放棄。書中列出三條出路：輸入很小就直接跑指數演算法、找出可多項式解的特例、或者**在多項式時間內找「接近最佳」的解**——這就是**近似演算法（approximation algorithm）**（PDF p.1423）。本章先定義**近似比**與**近似方案**，再示範五種典型手法：**頂點覆蓋**用極大匹配當下界（35.1）→ **TSP** 用最小生成樹當下界，並證明沒有三角不等式就無法常數近似（35.2）→ **集合覆蓋**用貪婪法得到對數近似比（35.3）→ **隨機指派**解 MAX-3-CNF、**線性規劃鬆弛＋取整**解加權頂點覆蓋（35.4）→ **子集合和**的完全多項式時間近似方案（35.5）。

---

## 重點 1：近似比、近似方案（PTAS）與完全多項式近似方案（FPTAS）

**近似比（approximation ratio）** $\rho(n)$：對任何大小為 $n$ 的輸入，演算法解的成本 $C$ 與最佳解成本 $C^*$ 滿足 $\max(C/C^*, C^*/C) \le \rho(n)$（PDF p.1423–1424）。
- 最小化問題看 $C/C^*$，最大化問題看 $C^*/C$，所以近似比**永遠 $\ge 1$**；1-近似就是最佳解。
- 有些問題有常數近似比，有些只能做到隨 $n$ 成長的近似比（如集合覆蓋）。

| 名稱 | 定義 | 時間要求 | 例子（書中） |
|---|---|---|---|
| **近似方案（approximation scheme）** | 多吃一個參數 $\epsilon > 0$，對固定 $\epsilon$ 是 $(1+\epsilon)$-近似 | — | — |
| **PTAS**（polynomial-time approximation scheme） | 近似方案 | 對固定 $\epsilon$，是 $n$ 的多項式（例如 $O(n^{2/\epsilon})$） | 歐氏平面 TSP（Chapter Notes） |
| **FPTAS**（fully polynomial-time approximation scheme） | 近似方案 | 同時是 $1/\epsilon$ 與 $n$ 的多項式（例如 $O((1/\epsilon)^2 n^3)$） | 子集合和（35.5） |

> **原文引用（PDF p.1425）**
> "With such a scheme, any constant-factor decrease in ϵ comes with a corresponding constant-factor increase in the running time."

**要記住的觀點**：PTAS 允許 $\epsilon$ 跑到指數上，精度要求一高時間就爆；FPTAS 才是真正「精度與時間可以線性交換」。

---

## 重點 2：頂點覆蓋的 2-近似——不知道最佳解，也能證明離它不遠（35.1）

```text
APPROX-VERTEX-COVER(G)
1  C = Ø
2  E' = G.E
3  while E' ≠ Ø
4      let (u, v) be an arbitrary edge of E'
5      C = C ∪ {u, v}
6      remove from E' edge (u, v) and every edge incident on either u or v
7  return C
```

用鄰接串列實作是 $O(V + E)$（PDF p.1426–1427）。

**Theorem 35.1 證明的關鍵一步**：令 $A$ 為第 4 行挑過的邊集合。因為每挑一條邊就刪掉所有與它相鄰的邊，**$A$ 中任兩條邊沒有共同端點**（$A$ 是一個**極大匹配 maximal matching**）。任何頂點覆蓋（包括最佳的 $C^*$）都要涵蓋 $A$ 的每條邊，而且一個頂點最多只能涵蓋 $A$ 的一條，所以 $|C^*| \ge |A|$。另一方面演算法恰好放了 $|C| = 2|A|$ 個點。合起來 $|C| = 2|A| \le 2|C^*|$（PDF p.1427–1428）。

> **原文引用（PDF p.1428）**
> "Instead of requiring that you know the exact size of an optimal vertex cover, you find a lower bound on the size."

書中範例：7 個點 8 條邊的圖，演算法得到 6 個點 $\{b, c, d, e, f, g\}$，最佳解只要 3 個 $\{b, d, e\}$（Fig. 35.1）。

**要記住的觀點**：近似比的證明套路是「**找一個可計算的下界**，再證明你的解不超過下界的 $\rho$ 倍」，後面每一節都用這個方法。

---

## 重點 3：TSP——有三角不等式可 2-近似，沒有就連常數近似都不可能（35.2）

**三角不等式（triangle inequality）**：$c(u, w) \le c(u, v) + c(v, w)$，直接走不會比繞路貴（例如平面歐氏距離）。即使加上這個條件，TSP 仍是 NP 完全（Exercise 35.2-2，PDF p.1430）。

**APPROX-TSP-TOUR（Theorem 35.2）**（PDF p.1431–1434）：
1. 選根 $r$，用 `MST-PRIM` 算最小生成樹 $T$。
2. 依 $T$ 的**前序走訪（preorder walk）** 順序排列頂點，回傳這個 Hamiltonian cycle $H$。簡單實作 $\Theta(V^2)$。

證明三步：
- **下界**：最佳巡迴 $H^*$ 刪掉任一條邊就是生成樹，所以 $c(T) \le c(H^*)$。
- **完整走訪** $W$ 每條樹邊恰走兩次：$c(W) = 2c(T) \le 2c(H^*)$。
- **捷徑**：由三角不等式，把 $W$ 中重複造訪的點刪掉不會變貴，刪完正好是前序順序：$c(H) \le c(W)$。

書中例子：近似巡迴約 19.074，最佳約 14.715（Fig. 35.2）。作者也提醒：雖然有 2 的保證，**實務上它通常不是最好的選擇**。

**Theorem 35.3：沒有三角不等式時，若 P ≠ NP，對任何常數 $\rho \ge 1$ 都不存在多項式時間 $\rho$-近似**（PDF p.1434–1436）。證明是用假想的 $\rho$-近似演算法解 HAM-CYCLE：原圖有的邊成本 1、沒有的邊成本 $\rho|V| + 1$。有 Hamiltonian cycle 時最佳巡迴成本 $|V|$；沒有時任何巡迴成本 $\ge \rho|V| + |V| > \rho|V|$。中間這個**鴻溝（gap）** 讓近似演算法必須把 Hamiltonian cycle 找出來。

> **原文引用（PDF p.1436）**
> "This technique shows that, unless P = NP, there is no polynomial-time ρ-approximation algorithm for problem Y."

**要記住的觀點**：同一個問題，多一個「三角不等式」的結構就從「不可近似」變成「2-近似」；證明不可近似的標準手法是製造「是」與「否」實例之間超過 $\rho$ 倍的成本鴻溝。

---

## 重點 4：集合覆蓋的貪婪法——對數近似比（35.3）

**集合覆蓋（set-covering）**：有限集合 $X$ 與子集族 $\mathcal{F}$（聯集為 $X$），找最少的子集合把 $X$ 全部蓋住。例如組一個人數最少、但涵蓋所有必要技能的委員會。它推廣了頂點覆蓋，所以是 NP-hard；但 35.1 的方法不適用（PDF p.1438–1439）。

**GREEDY-SET-COVER**：每一步挑**蓋住最多尚未覆蓋元素**的子集合，直到全部蓋完。直接實作 $O(|X| \cdot |\mathcal{F}| \cdot (|X| + |\mathcal{F}|))$（Exercise 35.3-3 可做到線性）（PDF p.1439–1440）。

**Theorem 35.4（$O(\lg X)$-近似）證明核心**（PDF p.1440–1442）：設最佳解大小 $k = |C^*|$。剩下未覆蓋的 $U_i$ 仍可被那 $k$ 個集合蓋住，所以**其中至少一個集合能蓋住 $|U_i|/k$ 個新元素**，貪婪法挑到的只會更多：

$$|U_{i+1}| \le |U_i|(1 - 1/k) \quad\Rightarrow\quad |U_i| \le |X|(1 - 1/k)^i$$

用 $1 - 1/k \le e^{-1/k}$，每 $k$ 步剩餘量至少乘上 $1/e$，所以 $k\lceil \ln |X| \rceil$ 步內就蓋完：$|C| \le |C^*| \lceil \ln |X| \rceil$。

> **原文引用（PDF p.1438）**
> "Because the logarithm function grows rather slowly, however, this approximation algorithm may nonetheless give useful results."

**要記住的觀點**：「最佳解用 $k$ 個集合就能蓋完 ⇒ 最好的那一個至少蓋 $1/k$」，每步固定比例減少，所以步數只多一個 $\ln$ 因子。

---

## 重點 5：兩個新工具——隨機化與線性規劃鬆弛（35.4）

**隨機近似演算法**：近似比改成對**期望成本**而言（PDF p.1443）。

**MAX-3-CNF（Theorem 35.5）**：每個變數獨立以 1/2 機率設為 1。每個子句 3 個不同文字（且不含同變數的正反）——只有三個都是 0 才不滿足，機率 $(1/2)^3 = 1/8$。用指示隨機變數（第 5 章 Lemma 5.1）加總，期望滿足 $7m/8$ 個子句；而最多也只有 $m$ 個，所以是**隨機 8/7-近似**（PDF p.1444–1445）。

**加權頂點覆蓋（Theorem 35.6）**（PDF p.1445–1448）：
1. 寫成 **0-1 整數規劃**：每個頂點 $x(v) \in \{0, 1\}$，每條邊 $x(u) + x(v) \ge 1$，最小化 $\sum w(v)x(v)$。
2. **線性規劃鬆弛（linear-programming relaxation）**：把 $x(v) \in \{0,1\}$ 放寬成 $0 \le x(v) \le 1$。整數解都是鬆弛問題的可行解，所以鬆弛最佳值 $z^*$ **是下界**：$z^* \le w(C^*)$。
3. **取整（rounding）**：$x(v) \ge 1/2$ 就放進覆蓋。每條邊 $x(u) + x(v) \ge 1$ 保證至少一端 $\ge 1/2$，所以是合法覆蓋；而且每個被選的點權重最多被放大 2 倍，$w(C) \le 2z^* \le 2w(C^*)$。

```text
APPROX-MIN-WEIGHT-VC(G, w)
1  C = Ø
2  compute x, an optimal solution to the linear-programming relaxation
3  for each vertex v ∈ V
4      if x(v) ≥ 1/2
5          C = C ∪ {v}
6  return C
```

> **原文引用（PDF p.1446）**
> "Therefore, the value of an optimal solution to the linear-programming relaxation provides a lower bound on the value of an optimal solution to the 0-1 integer program, and hence a lower bound on the optimal weight in the minimum-weight vertex-cover problem."

**要記住的觀點**：LP 鬆弛是「下界的萬用產生器」——先解容易的連續版本當下界，再把小數解取整成整數解，取整的損失就是近似比。

---

## 重點 6：子集合和的 FPTAS——修剪清單（35.5）

**最佳化版本**：找和**不超過** $t$ 且盡量大的子集合（例如卡車載重上限 $t$）（PDF p.1449）。

**精確演算法 `EXACT-SUBSET-SUM`**：維護排好序的清單 $L_i$ = 前 $i$ 個數所有子集和中 $\le t$ 的值；$L_i$ = `MERGE-LISTS`$(L_{i-1}, L_{i-1} + x_i)$ 再刪掉 $> t$ 的。清單長度可達 $2^i$，所以一般是指數時間；只有 $t$ 或所有數都被 $|S|$ 的多項式界住時才是多項式（PDF p.1450–1451）。

**近似的關鍵——修剪（trimming）**：數值很接近的兩個和沒必要都留。用參數 $\delta$ 修剪：每個被刪的 $y$ 都要有留下的 $z$ 代表它，滿足 $y/(1+\delta) \le z \le y$（PDF p.1451–1452）。

```text
TRIM(L, δ)                      // L sorted increasingly
1  m = length of L
2  L' = <y1>;  last = y1
4  for i = 2 to m
5      if yi > last · (1 + δ)
6          append yi onto L';  last = yi
8  return L'

APPROX-SUBSET-SUM(S, n, t, ε)
1  L0 = <0>
2  for i = 1 to n
3      Li = MERGE-LISTS(L(i-1), L(i-1) + xi)
4      Li = TRIM(Li, ε/2n)
5      remove from Li every element that is greater than t
6  return the largest value z* in Ln
```

**Theorem 35.7（FPTAS）證明兩半**（PDF p.1454–1456）：
- **精度**：每輪用 $\epsilon/2n$ 修剪，誤差累積 $n$ 次最多 $(1 + \epsilon/2n)^n \le e^{\epsilon/2} \le 1 + \epsilon$。用 $\epsilon/2n$ 而不是 $\epsilon$，正是為了壓住**反覆修剪的複利誤差**。
- **時間**：修剪後相鄰元素至少差 $1 + \epsilon/2n$ 倍，所以每個清單長度最多約 $\log_{1+\epsilon/2n} t$，是 $\lg t$、$n$ 與 $1/\epsilon$ 的多項式。

書中例子：$S = \langle 104, 102, 201, 101 \rangle$、$t = 308$、$\epsilon = 0.40$，回傳 302，最佳是 307，實際誤差不到 2%。

> **原文引用（PDF p.1451）**
> "The key to devising a fully polynomial-time approximation scheme for the subset-sum problem is to “trim” each list Li after it is created."

**要記住的觀點**：把「數值相近的狀態合併」可以把指數個狀態壓成多項式個，代價是一個可控制的乘法誤差——這是 DP 類問題做 FPTAS 的典型手法。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 35 章 *Chapter Notes*（PDF p.1463–1465）：

1. **起源**：近似方法古已有之（例如近似 π），但**近似演算法**的概念很新。Hochbaum 認為多項式時間近似演算法的概念由 Garey、Graham、Ullman 與 Johnson 形式化，第一個這類演算法常歸功於 Graham。專書有 Ausiello 等人、Hochbaum、Vazirani、Williamson 與 Shmoys。
2. **各節演算法出處**：`APPROX-VERTEX-COVER` 歸功於 F. Gavril 與 M. Yannakakis；頂點覆蓋已知的近似比都至少 $2 - o(1)$。`APPROX-TSP-TOUR` 出自 Rosenkrantz、Stearns 與 Lewis；**Christofides** 改進為三角不等式下的 **3/2-近似**；Arora 與 Mitchell 證明歐氏平面上有 PTAS；Theorem 35.3 出自 Sahni 與 Gonzalez。`APPROX-SUBSET-SUM` 大致仿照 Ibarra 與 Kim 的背包演算法；MAX-3-CNF 隨機演算法隱含在 Johnson 的工作中；加權頂點覆蓋演算法出自 Hochbaum。
3. **更多技巧**：把隨機化與 LP 結合成**隨機取整（randomized rounding）**——解 LP 鬆弛後把變數值當機率（Raghavan 與 Thompson 首創）；另有原始-對偶法（primal-dual）、稀疏割、半正定規劃等。PCP 的結果則給出許多問題的**不可近似下界**。

> **原文引用（PDF p.1464）**
> "Christofides improved on this algorithm and gave a 3/2-approximation algorithm for the traveling-salesperson problem with the triangle inequality."

---

## 精選習題／思考題

- **Exercise 35.1-4 & 35.1-5**（PDF p.1429–1430）：在樹上用貪婪法線性時間找**最佳**頂點覆蓋；以及「頂點覆蓋是補圖最大團的補集」是否意味著 CLIQUE 也有常數近似？
- **Exercise 35.2-3**（PDF p.1437）：最近點插入（closest-point）啟發式在三角不等式下也是 2-近似。
- **Exercise 35.3-2**（PDF p.1442）：由頂點覆蓋歸約，證明集合覆蓋的判定版是 NP 完全。
- **Exercise 35.4-3**（PDF p.1449）：MAX-CUT 中每個點隨機丟到一邊，是隨機 2-近似。
- **Problem 35-1 & 35-7**（PDF p.1457–1463）：裝箱問題（bin packing）由子集合和歸約證 NP-hard，並證明 first-fit 是 2-近似；0-1 背包問題的近似演算法。

---

## 我的整理：本章帶走的 5 句話

1. **近似比的證明＝找下界**：極大匹配、最小生成樹、LP 鬆弛最佳值都是「可以算出來、又一定不大於最佳解」的下界，再證明自己的解不超過下界的 $\rho$ 倍。
2. **結構決定可近似性**：TSP 有三角不等式就能靠「生成樹走兩遍再抄捷徑」做到 2-近似；沒有它，用成本鴻溝就能證明任何常數近似都等於解 HAM-CYCLE。
3. **貪婪法在集合覆蓋拿到 $\ln |X|$**：最佳解用 $k$ 個集合蓋完，代表最好的那一個至少蓋 $1/k$，剩餘量按固定比例遞減。
4. **隨機化與 LP 是兩個萬用工具**：隨機指派讓每個 3-子句有 7/8 機率被滿足；LP 鬆弛＋以 1/2 為門檻取整，損失最多 2 倍。
5. **FPTAS 的精髓是修剪狀態**：把數值相近的子集和合併，指數個狀態縮成多項式個，修剪參數取 $\epsilon/2n$ 壓住複利誤差。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.34 NP-Completeness](ch34-np-completeness.md)（頂點覆蓋、TSP、子集合和的 NP 完全性）+ [Ch.21 Minimum Spanning Trees](ch21-minimum-spanning-trees.md)（MST-PRIM 當 TSP 下界）+ [Ch.15 Greedy Algorithms](ch15-greedy-algorithms.md)（貪婪選擇）+ [Ch.5 Probabilistic Analysis](ch05-probabilistic-analysis.md)（指示隨機變數）+ [Ch.29 Linear Programming](ch29-linear-programming.md)（LP 鬆弛）+ [Ch.25 Bipartite Matchings](ch25-bipartite-matchings.md)（匹配概念）→ **本章 `Ch.35 Approximation Algorithms`**（全書最後一章）；呼應 [Ch.14 Dynamic Programming](ch14-dynamic-programming.md)（子集合和清單法與背包 DP）、[Ch.33](ch33-machine-learning-algorithms.md)（k-means 的近似）
- **另一本書對應**：Thareja 無對應章節
- **本專案實作對應**：本專案未實作（[34-np/README.md](../../34-np/README.md) 有一小節「近似演算法的例子（CLRS 35.1）」作為延伸閱讀）
