# 附錄 A–D：Mathematical Background（數學基礎速查表）

> 對應原書 Part VIII，PDF p.1466–1572（A Summations、B Sets, Etc.、C Counting and Probability、D Matrices）｜**精簡版**

## 這章在幹嘛

分析演算法時常要用到一套數學工具，Part I 已經教了漸近記號與遞迴式，Part VIII 則把其餘工具收成一本**參考手冊**（PDF p.1467）：**附錄 A** 求和與求和上下界（迴圈的執行時間就是一個和）；**附錄 B** 集合、關係、函數、圖與樹的定義和基本性質；**附錄 C** 計數（排列組合）與機率（期望值、變異數、幾何／二項分布、二項分布的尾端界）；**附錄 D** 矩陣運算、秩、行列式與正定矩陣。這份筆記把它們整理成「**在第幾章會用到、最關鍵的那個式子是什麼**」的速查表。

> **原文引用（PDF p.1467）**
> "Hence, you should treat this appendix as reference material."

---

## 重點 1：附錄 A.1——必背的求和公式

迴圈的執行時間就是每輪成本的和；例如插入排序第 $i$ 輪最壞花 $\Theta(i)$，加總得 $\Theta(n^2)$（PDF p.1469）。

> **原文引用（PDF p.1469）**
> "This example illustrates why you should know how to manipulate and bound summations."

| 名稱 | 公式 | 在哪裡用到 |
|---|---|---|
| **線性性（linearity）** | $\sum (c a_k + b_k) = c\sum a_k + \sum b_k$；也可用在 $\sum \Theta(f(k)) = \Theta(\sum f(k))$ | 幾乎所有分析 |
| **算術級數（arithmetic series）** | $\sum_{k=1}^{n} k = n(n+1)/2 = \Theta(n^2)$ | 插入排序、選擇排序 |
| **平方和、立方和** | $\sum k^2 = n(n+1)(2n+1)/6$，$\sum k^3 = n^2(n+1)^2/4$ | 多項式型迴圈 |
| **幾何級數（geometric series）** | $\sum_{k=0}^{n} x^k = \dfrac{x^{n+1}-1}{x-1}$（$x \ne 1$）；$\lvert x\rvert<1$ 時 $\sum_{k=0}^{\infty} x^k = \dfrac{1}{1-x}$ | 建 heap、遞迴樹、動態表 |
| **調和級數（harmonic series）** | $H_n = \sum_{k=1}^{n} 1/k = \ln n + O(1)$ | 隨機快排、雜湊、coupon collector |
| **微分幾何級數** | $\sum_{k=0}^{\infty} k x^k = \dfrac{x}{(1-x)^2}$（$\lvert x\rvert<1$） | `BUILD-MAX-HEAP` 的 $O(n)$ |
| **望遠鏡級數（telescoping）** | $\sum_{k=1}^{n}(a_k - a_{k-1}) = a_n - a_0$ | 攤還分析的勢能法 |
| **乘積轉和** | $\lg \prod a_k = \sum \lg a_k$ | 階乘、$\lg(n!)$ |

其他技巧（PDF p.1472–1473）：**重新編號（reindexing）**——指標以負號出現時，令 $j = n - k$ 反轉求和順序常能化簡（例如 $\sum 1/(n-k+1)$ 其實就是 $H_n$）。

**要記住的觀點**：算術級數 → $\Theta(n^2)$、幾何級數 → 由最大項主導、調和級數 → $\Theta(\lg n)$，這三個是後面所有複雜度分析的基本單位。

---

## 重點 2：附錄 A.2——給求和找上下界的五種手法

書中列出五種最常用的方法（PDF p.1475–1482）：

1. **數學歸納法**：可以證明精確值，也可以只證上界（例如 $\sum 3^k \le c \cdot 3^n$，$c \ge 3/2$ 即可）。**陷阱**：用 $O$ 記號做歸納時，「常數」可能偷偷隨 $n$ 長大。
2. **用最大項界住每一項**：$\sum a_k \le n \cdot a_{\max}$，簡單但常常太鬆。
3. **用幾何級數界住**：若相鄰項比值 $a_{k+1}/a_k \le r$ 且 $r < 1$ 是**常數**，則 $\sum a_k \le a_0/(1-r)$。**陷阱**：只證明比值 $< 1$ 不夠——調和級數的比值 $k/(k+1) < 1$，但它發散。
4. **切段（splitting）**：把範圍切開分別估。例如把 $\sum k$ 的後半段每項都 $\ge n/2$，得 $\Omega(n^2)$ 下界；把調和級數切成 $\lfloor \lg n \rfloor + 1$ 段、每段 $\le 1$，得 $O(\lg n)$。前面常數項也可以直接丟掉。
5. **積分近似**：$f$ 單調遞增時 $\int_{m-1}^{n} f(x)\,dx \le \sum_{k=m}^{n} f(k) \le \int_{m}^{n+1} f(x)\,dx$；遞減時方向反過來。用它可得 $\ln(n+1) \le H_n \le \ln n + 1$。

> **原文引用（PDF p.1477–1478）**
> "To bound a series by a geometric series, you need to show that there is an r < 1, which is a constant, such that the ratio of all pairs of consecutive terms never exceeds r."

> **原文引用（PDF p.1476）**
> "The bug in the argument is that the “constant” hidden by the “big-oh” grows with n and thus is not constant."

**要記住的觀點**：估和時先試「最大項」與「幾何級數」，不夠緊再「切段」或「積分」；用歸納法時要寫出具體常數，不要在歸納步驟裡偷用 $O$。

---

## 重點 3：附錄 B.1–B.3——集合、關係、函數

**集合**（PDF p.1484–1490）：元素不重複、無順序；$\mathbb{N} = \{0, 1, 2, \dots\}$（本書的自然數**包含 0**）；有限集合 $S$ 的**冪集（power set）** $2^S$ 有 $2^{|S|}$ 個元素；與 $\mathbb{N}$ 一一對應的叫**可數無限（countably infinite）**。De Morgan 定律、分配律等集合恆等式都在這裡。

**關係**（PDF p.1490–1493）：

| 名稱 | 條件 | 例子 |
|---|---|---|
| **等價關係（equivalence relation）** | 自反、對稱、遞移 | 模 $n$ 同餘、「互相可達」 |
| **偏序（partial order）** | 自反、反對稱、遞移 | 子集合 $\subseteq$、「是…的後代」 |
| **全序（total / linear order）** | 偏序且任兩元素可比 | 實數的 $\le$ |

**Theorem B.1**：等價關係的等價類恰好構成一個**分割（partition）**；反過來，任何分割也定義一個等價關係。這正是第 19 章 disjoint-set 與第 20 章強連通分量的數學背景。

**函數**（PDF p.1493–1497）：**單射（injective）**、**滿射（surjective）**、**雙射（bijection）**。書中例子：$f(n) = (-1)^n \lceil n/2 \rceil$ 是 $\mathbb{N} \to \mathbb{Z}$ 的雙射。

> **原文引用（PDF p.1484）**
> "This appendix reviews the notations, definitions, and elementary properties of sets, relations, functions, graphs, and trees."

**要記住的觀點**：「等價關係 = 分割」是 union-find 與 SCC 的理論基礎；雙射是證明兩個集合一樣大的標準工具（第 31 章 CRT 就是一個雙射）。

---

## 重點 4：附錄 B.4–B.5——圖與樹的術語統一

**圖**（PDF p.1497–1503）：
- **有向圖**允許自迴圈；**無向圖**的邊 $(u, v)$ 與 $(v, u)$ 視為同一條，不允許自迴圈。
- 無向圖頂點的**度數（degree）**；有向圖分**入度（in-degree）**與**出度（out-degree）**，度數＝兩者相加。
- **連通（connected）**、**連通分量**；有向圖的**強連通（strongly connected）**分量＝「互相可達」這個等價關係的等價類。
- **完全圖、二分圖（bipartite）、森林（forest，無環無向圖）、樹（free tree，連通無環無向圖）、dag（directed acyclic graph）**；另有多重圖（multigraph）、超圖（hypergraph）、邊收縮（contraction）。

**Theorem B.2（自由樹的性質）**：對無向圖 $G = (V, E)$，以下六句等價（PDF p.1503–1504）：
1. $G$ 是自由樹；
2. 任兩點之間恰有一條簡單路徑；
3. $G$ 連通，但拿掉任何一條邊就不連通；
4. $G$ 連通且 $|E| = |V| - 1$；
5. $G$ 無環且 $|E| = |V| - 1$；
6. $G$ 無環，但加上任何一條邊就會產生環。

> **原文引用（PDF p.1503）**
> "As defined in Section B.4, a free tree is a connected, acyclic, undirected graph."

**有根樹與二元樹**（PDF p.1504–1511）：
- 節點的**深度（depth）** = 從根往下的路徑長；**高度（height）** = 往下到葉子的最長路徑長；樹高 = 根的高度 = 最大深度。
- **有序樹（ordered tree）** 在意孩子的先後順序；**二元樹（binary tree）** 更進一步區分「左孩子」與「右孩子」——只有一個孩子時，它是左還是右也算不同的樹。
- **完全二元樹（full binary tree）**：每個節點是葉子或恰有兩個孩子。**完全 $k$-元樹（complete k-ary tree）**：所有葉子同深度、內部節點都有 $k$ 個孩子；高度 $h$ 時有 $k^h$ 個葉子，所以 $n$ 個葉子的高度是 $\log_k n$。

**要記住的觀點**：Theorem B.2 的「$|E| = |V| - 1$」與「加一條邊必成環」是第 21 章 MST 正確性證明的核心；樹的高度定義（邊數）在全書一致。

---

## 重點 5：附錄 C.1–C.2——計數與機率的基本規則

**計數**（PDF p.1514–1522）：
- **加法原理（rule of sum）**與**乘法原理（rule of product）**。
- $n$ 個元素的**排列**有 $n!$ 種；**$k$-排列**有 $n!/(n-k)!$ 種；**$k$-組合**＝$k$-子集，個數是**二項式係數** $\binom{n}{k} = \dfrac{n!}{k!(n-k)!}$。
- **Stirling 近似**：$n! = \sqrt{2\pi n}\,(n/e)^n\,(1 + \Theta(1/n))$，由此得 $k! \ge (k/e)^k$ 以及 $\binom{n}{k} \le (en/k)^k$；另有下界 $\binom{n}{k} \ge (n/k)^k$。

**機率**（PDF p.1522–1529）：
- **樣本空間（sample space）** $S$、**事件（event）** = $S$ 的子集合；**機率公理**：$\Pr\{A\} \ge 0$、$\Pr\{S\} = 1$、互斥事件的機率可相加。
- **條件機率** $\Pr\{A \mid B\} = \Pr\{A \cap B\}/\Pr\{B\}$；**獨立** $\Pr\{A \cap B\} = \Pr\{A\}\Pr\{B\}$。書中提醒：**兩兩獨立（pairwise independent）不代表互相獨立（mutually independent）**。
- **貝氏定理（Bayes's theorem）** $\Pr\{A \mid B\} = \Pr\{A\}\Pr\{B \mid A\}/\Pr\{B\}$；**Boole 不等式**（union bound）$\Pr\{A_1 \cup A_2 \cup \cdots\} \le \sum \Pr\{A_i\}$（Exercise C.2-2）。

**要記住的觀點**：$\lg(n!) = \Theta(n \lg n)$ 來自 Stirling，是比較排序下界的關鍵；union bound 則是隨機演算法分析中「最壞也不會太糟」的萬用估計。

---

## 重點 6：附錄 C.3–C.5——期望值、分布與尾端界

**隨機變數與期望值**（PDF p.1529–1536）：
- **期望值的線性性（linearity of expectation）**：$E[X + Y] = E[X] + E[Y]$，**即使 $X, Y$ 不獨立也成立**，是指示隨機變數分析法（第 5 章）的基礎。
- 獨立時才有 $E[XY] = E[X]E[Y]$。
- **Jensen 不等式**：$f$ 凸時 $E[f(X)] \ge f(E[X])$；**Markov 不等式**：$X \ge 0$ 時 $\Pr\{X \ge t\} \le E[X]/t$（Exercise C.3-6）。
- **變異數** $\mathrm{Var}[X] = E[X^2] - E^2[X]$，$\mathrm{Var}[aX] = a^2\mathrm{Var}[X]$；兩兩獨立時變異數可相加。

> **原文引用（PDF p.1531）**
> "Linearity of expectation applies to a broad range of situations, holding even when X and Y are not independent."

**兩個由伯努利試驗（Bernoulli trial）產生的分布**（PDF p.1536–1541）：

| 分布 | 隨機變數 | 機率 | 期望值 | 變異數 |
|---|---|---|---|---|
| **幾何分布（geometric）** | 第一次成功前共試幾次 | $q^{k-1}p$ | $1/p$ | $q/p^2$ |
| **二項分布（binomial）** $b(k; n, p)$ | $n$ 次試驗中成功幾次 | $\binom{n}{k}p^k q^{n-k}$ | $np$ | $npq$ |

> **原文引用（PDF p.1537）**
> "Thus, on average, it takes 1/p trials before a success occurs, an intuitive result."

**★ 二項分布的尾端（C.5）**（PDF p.1543–1551）：遠離平均 $np$ 的機率很小。代表性結果：**Theorem C.2** $\Pr\{X \ge k\} \le \binom{n}{k}p^k$；**Theorem C.8**（每次成功率可不同、$\mu = E[X]$）$\Pr\{X - \mu \ge r\} \le (\mu e / r)^r$，證明用 $e^{\alpha X}$ 搭配 Markov 不等式（Chernoff 式的手法）。

**要記住的觀點**：期望值看線性性（不必獨立）、偏離程度看 Markov／變異數／尾端界；「平均 $1/p$ 次成功」與「二項分布集中在 $np$ 附近」是雜湊、隨機選擇、Miller-Rabin 等分析的共同工具。

---

## 重點 7：附錄 D——矩陣、秩、行列式與正定

**矩陣運算**（PDF p.1557–1563）：轉置、單位矩陣、三角矩陣、置換矩陣（permutation matrix）、對稱矩陣；矩陣乘法樸素做法 $\Theta(n^3)$（更快的 Strassen 演算法見第 4 章）；向量內積與歐氏範數。

**基本性質**（PDF p.1563–1567）：
- **反矩陣**：有反矩陣叫**非奇異（nonsingular）**，否則**奇異（singular）**；$(AB)^{-1} = B^{-1}A^{-1}$。
- **秩（rank）**：行秩恆等於列秩。**Theorem D.1**：方陣滿秩 ⟺ 非奇異。**Theorem D.2 & Corollary D.3**：滿行秩 ⟺ 沒有**零向量（null vector）**（$Ax = 0$ 的非零解）；方陣奇異 ⟺ 有零向量。
- **行列式**：**Theorem D.4** 列出性質（某列全 0 則為 0、轉置不變、交換兩列變號等，且 $\det(AB) = \det(A)\det(B)$）；**Theorem D.5**：方陣奇異 ⟺ $\det(A) = 0$。
- **正定（positive-definite）**：所有 $x \ne 0$ 都有 $x^{\mathsf T}Ax > 0$；**半正定**改成 $\ge 0$（第 33.3 節用到）。**Theorem D.6**：$A$ 滿行秩 ⇒ $A^{\mathsf T}A$ 正定（第 28.3 節最小平方法的基礎）。

> **原文引用（PDF p.1565）**
> "A square matrix has full rank if and only if it is nonsingular."

**要記住的觀點**：「滿秩 ⟺ 非奇異 ⟺ 行列式非 0 ⟺ 沒有零向量」是同一件事的四種說法；$A^{\mathsf T}A$ 正定則保證最小平方問題有唯一解。

---

## 本章總結（原書收尾：Appendix Notes）

四個附錄各有一段簡短的 *Appendix notes*：
- **A**：Knuth 是這些材料的極佳參考；級數的基本性質可查任何好的微積分書（Apostol、Thomas 等人）（PDF p.1483）。
- **B**：G. Boole 開創符號邏輯，並在 1854 年的書中引入許多集合記號；現代集合論由 G. Cantor 在 1874–1895 年建立；「函數」一詞歸於 Leibniz；**圖論始於 1736 年 Euler 證明柯尼斯堡七橋問題無解**；Harary 的書是圖論定義與結果的實用彙編（PDF p.1513）。
- **C**：機率的一般方法始於 1654 年 **Pascal 與 Fermat** 的著名通信及 1657 年 Huygens 的書；嚴格的機率論始於 J. Bernoulli（1713）與 De Moivre（1730），再由 Laplace、Poisson、Gauss 發展；隨機變數的和最早由 Chebyshev 與 Markov 研究；**Kolmogorov 在 1933 年把機率論公理化**；Chernoff 與 Hoeffding 給出分布尾端的界（PDF p.1555–1556）。
- **D**：線性代數教科書提供豐富的矩陣背景，Strang 的書特別好（PDF p.1572）。

> **原文引用（PDF p.1556）**
> "A. N. Kolmogorov axiomatized probability theory in 1933. Chernoff [91] and Hoeffding [222] provided bounds on the tails of distributions."

---

## 精選習題／思考題

- **Exercise A.2-3**（PDF p.1482）：用切段法證明第 $n$ 個調和數是 $\Omega(\lg n)$。
- **Problem A-1**（PDF p.1483）：給出幾個含常數 $r, s$ 的和的漸近緊界。
- **Problem B-3 Bisecting trees**（PDF p.1512）：證明有 $L \ge 2$ 片葉子的二元樹一定有一棵子樹，葉子數介於 $L/3$ 與 $2L/3$ 之間（樹的分治基礎）。
- **Problem C-1 & C-2**（PDF p.1552–1555）：Monty Hall 問題；球與箱子（balls and bins）的各種計數。
- **Problem D-1**（PDF p.1568）：Vandermonde 矩陣的行列式與可逆性（第 30 章多項式插值的基礎）。

---

## 我的整理：本章帶走的 4 句話

1. **三個級數撐起一半的複雜度分析**：算術級數 $\Theta(n^2)$、幾何級數由最大項主導、調和級數 $\Theta(\lg n)$；估不出來就切段或用積分夾。
2. **離散數學的定義在全書通用**：等價關係＝分割（union-find、SCC）、自由樹 $|E| = |V| - 1$（MST）、樹高以邊數計。
3. **機率分析靠期望值的線性性**：不需要獨立；幾何分布平均 $1/p$ 次成功、二項分布集中在 $np$，尾端用 Markov／Chernoff 式的界壓住。
4. **矩陣性質的四種說法要能互換**：滿秩、非奇異、行列式非 0、沒有零向量；$A^{\mathsf T}A$ 正定撐起最小平方法。

---

## 知識樹定位與對應

- **知識樹位置**：本附錄是全書的數學底座，被各章反覆引用——附錄 A → [Ch.2](ch02-getting-started.md)、[Ch.4](ch04-divide-and-conquer.md)、[Ch.6](ch06-heapsort.md)、[Ch.16](ch16-amortized-analysis.md)；附錄 B → [Ch.19](ch19-disjoint-sets.md)、[Ch.20](ch20-elementary-graph-algorithms.md)、[Ch.21](ch21-minimum-spanning-trees.md)；附錄 C → [Ch.5](ch05-probabilistic-analysis.md)、[Ch.7](ch07-quicksort.md)、[Ch.11](ch11-hash-tables.md)、[Ch.31](ch31-number-theoretic-algorithms.md)、[Ch.35](ch35-approximation-algorithms.md)；附錄 D → [Ch.28](ch28-matrix-operations.md)、[Ch.30](ch30-polynomials-and-fft.md)、[Ch.33](ch33-machine-learning-algorithms.md)
- **另一本書對應**：[Thareja 附錄 A–F](../thareja/appendices.md)
  - **關鍵差異**：CLRS 附錄是**數學工具**（求和、集合與圖、機率、矩陣）；Thareja 附錄是 **C 語言實務與雜項專題**（記憶體配置、垃圾回收、回溯、檔案、位址計算排序），兩者幾乎沒有重疊。
- **本專案實作對應**：本專案未實作（複雜度推導用到的求和公式見 [01-complexity/README.md](../../01-complexity/README.md)）
