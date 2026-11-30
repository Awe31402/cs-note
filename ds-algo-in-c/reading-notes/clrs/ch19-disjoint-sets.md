# 第 19 章：Data Structures for Disjoint Sets（互斥集合／並查集）

> 對應原書 PDF p.683–714｜**完整版**

## 這章在幹嘛

這章探討如何高效維護一組**互不相交的動態集合（disjoint dynamic sets）**，核心支援「查詢元素所屬集合（`FIND-SET`）」與「合併兩個集合（`UNION`）」，在動態圖連通性與 Kruskal 最小生成樹等演算法中不可或缺。

整章沿著「介面 → 串列 → 森林 → 勢能法精確分析」四步層層加速：

1. **互斥集合介面與應用（19.1）**：定義 `MAKE-SET`、`UNION`、`FIND-SET`，以無向圖動態連通元件展示用途。
2. **鏈結串列表示法（19.2）**：`FIND-SET` 只要 $O(1)$，但樸素 `UNION` 會退化成 $\Theta(n^2)$；加上**加權合併（weighted-union）**後壓到 $O(m + n \lg n)$。
3. **互斥集合森林（19.3）**：改用有根樹森林表示集合，結合**依秩合併（union by rank）**與**路徑壓縮（path compression）**，將總時間降至近乎線性的 $O(m \alpha(n))$。
4. **★ 攤還時間複雜度證明（19.4）**：構造超快增長函數 $A_k(j)$ 及其反函數 $\alpha(n)$，利用第 16 章的**勢能法（potential method）**嚴謹證出 $O(m \alpha(n))$ 上界。

---

## 重點 1：互斥集合的三大操作與分析參數 $n, m$（19.1）

一個**互斥集合資料結構（disjoint-set data structure）**維護集合族 $\mathcal{S} = \{S_1, S_2, \dots, S_k\}$，各集合兩兩無共同元素。每個集合會選出一個成員當作**代表元（representative）**；多數應用不在乎誰是代表元，只要在集合未被修改前，連續查詢都回傳同一個代表元即可（部分應用則可指定規則，例如選最小元素）。

每個元素以物件 $x$ 表示，支援三種操作（PDF p.684）：
- **`MAKE-SET(x)`**：建立僅含 $x$ 的單元素集合（$x$ 不屬於既有集合），$x$ 即為代表元。
- **`UNION(x, y)`**：將含 $x$ 的集合 $S_x$ 與含 $y$ 的集合 $S_y$ 合併為 $S_x \cup S_y$，同時銷毀原本的 $S_x$ 與 $S_y$ 以維持互斥性；新代表元常取原 $S_x$ 或 $S_y$ 之代表元。
- **`FIND-SET(x)`**：回傳指向包含 $x$ 之唯一集合代表元的指標。

全章統一用兩個參數分析執行時間：
- **$n$**：`MAKE-SET` 的次數（元素總數）。前 $n$ 個操作固定都是 `MAKE-SET`，形成 $n$ 個單元素集合。
- **$m$**：`MAKE-SET`、`UNION`、`FIND-SET` 的總操作次數（必有 $m \ge n$）。

> **原文引用（PDF p.684）**
> "Since the sets are disjoint at all times, each UNION operation reduces the number of sets by 1. After n − 1 UNION operations, therefore, only one set remains, and so at most n − 1 UNION operations can occur."

**要記住的觀點**：$n$ 個元素最多只能發生 $n - 1$ 次有效的 `UNION`；所有複雜度分析都建立在 $m \ge n$ 且 `UNION` 次數 $\le n - 1$ 這條基本約束上。

---

## 重點 2：經典應用——無向圖的動態連通元件（19.1）

互斥集合最直接的應用是計算無向圖 $G = (V, E)$ 的**連通元件（connected components）**。先讓每個頂點獨立成集合，再逐一掃描每條邊 $(u, v)$，若兩端點不在同集合就合併；前處理完畢後即可用 `SAME-COMPONENT` 回答任意兩頂點是否連通（PDF p.685–686）：

```text
CONNECTED-COMPONENTS(G)
1  for each vertex v in G.V
2      MAKE-SET(v)
3  for each edge (u, v) in G.E
4      if FIND-SET(u) != FIND-SET(v)
5          UNION(u, v)

SAME-COMPONENT(u, v)
1  if FIND-SET(u) == FIND-SET(v)
2      return TRUE
3  else return FALSE
```

實作時，圖的頂點物件與互斥集合的節點物件需要互相持有指標參考。書中特別對比了 **DFS 與互斥集合的適用場景**：

> **原文引用（PDF p.686）**
> "When the edges of the graph are static—not changing over time—depth-first search can compute the connected components faster (see Exercise 20.3-12 on page 572). Sometimes, however, the edges are added dynamically, with the connected components updated as each edge is added. In this case, the implementation given here can be more efficient than running a new depth-first search for each new edge."

**要記住的觀點**：靜態圖求連通元件直接跑 DFS 更快；當邊是**動態持續加入**、且過程中隨時要查連通性時，互斥集合才是首選。

---

## 重點 3：鏈結串列表示法與樸素 `UNION` 的 $\Theta(n^2)$ 陷阱（19.2）

第一種實作是**鏈結串列表示法（linked-list representation）**（CLRS Fig. 19.2）：
- 每個**集合物件（set object）**有 `head`（指向第一個物件）與 `tail`（指向最後一個物件）。
- 串列中每個**元素物件**包含：成員值、`next` 指標、以及**回指集合物件的指標**。串列第一個元素即為代表元。

這讓 `MAKE-SET` 與 `FIND-SET` 都只需 **$O(1)$**（`FIND-SET(x)` 沿回指指標找到集合物件，再取 `head` 的成員）。但代價全轉嫁到 `UNION(x, y)` 上：把 $y$ 的串列接到 $x$ 的尾端並銷毀 $y$ 的集合物件時，**必須遍歷 $y$ 串列的每個元素，逐一改寫它們回指集合物件的指標**。

> **原文引用（PDF p.688）**
> "The UNION operation is where this implementation pays the price for FIND-SET taking constant time: UNION must also update the pointer to the set object for each object originally on y’s list, which takes time linear in the length of y’s list."

![互斥集合的兩種表示法：鏈結串列 vs. 森林](images/ch19-linked-list-vs-forest.png)

**最壞情境（CLRS Fig. 19.3）**：先對 $x_1, \dots, x_n$ 做 $n$ 次 `MAKE-SET`，再依序做 $n - 1$ 次 `UNION`（每次都把已累積 $i$ 個元素的長串列接到只有 1 個元素的新集合尾端）。總操作數 $m = 2n - 1$，但更新指標總次數是等差級數：

$$\sum_{i=1}^{n-1} i = \Theta(n^2)$$

平均每次操作攤還成本高達 **$\Theta(n)$**。

**要記住的觀點**：讓 `FIND-SET` 做到 $O(1)$ 的代價，是樸素 `UNION` 可能反覆搬動大集合，把線性操作拖垮成二次方 $\Theta(n^2)$。

---

## 重點 4：加權合併啟發式（Weighted-Union Heuristic）與 Theorem 19.1（19.2）

要解掉上述退化，只需要一個極簡單的改良：在每個集合物件多存**串列長度**（維護成本 $O(1)$），每次 `UNION` **永遠把較短的串列接到較長的串列尾端**（平手任選）。這稱為**加權合併啟發式（weighted-union heuristic）**。

單次 `UNION` 在兩集合都有 $\Omega(n)$ 個元素時仍可能花 $\Omega(n)$，但整段操作序列的總時間大幅降級：

> **原文引用（PDF p.690）**
> "With this simple weighted-union heuristic, a single UNION operation can still take Ω(n) time if both sets have Ω(n) members. As the following theorem shows, however, a sequence of m MAKE-SET, UNION, and FIND-SET operations, n of which are MAKE-SET operations, takes O(m + n lg n) time."

**Theorem 19.1（$O(m + n \lg n)$）的證明關鍵一步**（PDF p.690）：
- 不要去算「每次 `UNION` 改幾個點」，改用**聚合法（aggregate analysis）反過來算「單一元素 $x$ 一輩子最多被改幾次指標」**。
- 每次 $x$ 的回指指標被更新，代表 $x$ 當時處於**較小**的那個集合；合併後新集合大小至少**翻倍**。
- 第 1 次更新後集合大小 $\ge 2$、第 2 次 $\ge 4$、更新 $\lceil \lg k \rceil$ 次後大小 $\ge k$。因為最大集合不超過 $n$ 個元素，每個元素一輩子最多被更新 $\lceil \lg n \rceil$ 次。
- $n$ 個元素合計指標更新總時間為 $O(n \lg n)$，加上 $O(n)$ 次尾指標與長度更新及 $O(m)$ 次 $O(1)$ 的 `MAKE-SET`／`FIND-SET`，總時間為 **$O(m + n \lg n)$**。

**要記住的觀點**：「小併入大（短併入長）」讓元素每次被搬家都使所在集合至少倍增，保證單一元素最多只被搬 $\lceil \lg n \rceil$ 次——這是演算法設計中極常見的啟發式思維（啟發式合併）。

---

## 重點 5：互斥集合森林與兩大啟發式——依秩合併與路徑壓縮（19.3）

更快的做法是**互斥集合森林（disjoint-set forest）**（CLRS Fig. 19.4）：每棵有根樹代表一個集合，每個節點**只存指向父節點的指標 `x.p`**，樹根即為代表元且指向自己（`x.p == x`）。
- `MAKE-SET(x)`：建立單節點樹。
- `FIND-SET(x)`：沿父指標往上走直到樹根，經過的簡單路徑稱為**查詢路徑（find path）**。
- `UNION(x, y)`：把其中一棵樹的根指向另一棵樹的根。

光換成森林並不會變快（$n - 1$ 次 `UNION` 仍可組成長度 $n$ 的鏈條），必須搭配兩大啟發式：

1. **依秩合併（Union by rank）**：替每個節點維護整數 `x.rank`，作為該節點**高度的上界**（初始為 0）。合併兩棵樹時，讓**秩較小的根指向秩較大的根**；唯有兩根秩相等時，任選一邊當父並將新根的秩加 1。
2. **路徑壓縮（Path compression）**：執行 `FIND-SET(x)` 時，將查詢路徑上所有節點的父指標**直接改指向樹根**（如 Fig. 19.5）。**路徑壓縮完全不改變任何節點的 `rank`**（因此 `rank` 成為高度的上界而非精確高度）。

> **原文引用（PDF p.693）**
> "For each node, maintain a rank, which is an upper bound on the height of the node. Union by rank makes the root with smaller rank point to the root with larger rank during a UNION operation. The second heuristic, path compression, is also quite simple and highly effective. As shown in Figure 19.5, FIND-SET operations use it to make each node on the find path point directly to the root. Path compression does not change any ranks."

![森林兩大啟發式優化：依秩合併與路徑壓縮](images/ch19-rank-and-path-compression.png)

**要記住的觀點**：`rank` 是「高度上界」而不是精確高度，這讓路徑壓縮時完全不必重算樹高，卻依然能控制樹的成長速度。

---

## 重點 6：森林偽代碼、兩趟遞迴與各實作複雜度總比較（19.3）

CLRS 將合併兩樹根的動作抽成子程序 `LINK(x, y)`，完整偽代碼極為精練（PDF p.695）：

```text
MAKE-SET(x)
1  x.p = x
2  x.rank = 0

UNION(x, y)
1  LINK(FIND-SET(x), FIND-SET(y))

LINK(x, y)
1  if x.rank > y.rank
2      y.p = x
3  else x.p = y
4      if x.rank == y.rank
5          y.rank = y.rank + 1

FIND-SET(x)
1  if x != x.p                     // not the root?
2      x.p = FIND-SET(x.p)         // the root becomes the parent
3  return x.p                      // return the root
```

書中指出遞迴版 `FIND-SET` 是一個**兩趟法（two-pass method）**：

> **原文引用（PDF p.695）**
> "The FIND-SET procedure is a two-pass method: as it recurses, it makes one pass up the find path to find the root, and as the recursion unwinds, it makes a second pass back down the find path to update each node to point directly to the root."

整理原書 19.2–19.3 各種實作與啟發式組合的總時間複雜度（$m$ 次總操作，其中 $n$ 次 `MAKE-SET`、$f$ 次 `FIND-SET`）：

| 表示法與啟發式組合 | $m$ 次操作總時間複雜度 | 備註（原書頁碼） |
|---|---|---|
| 鏈結串列（無優化） | 最壞 $\Theta(n^2)$（當 $m = 2n - 1$） | `FIND-SET` $O(1)$，樸素 `UNION` 拖垮（PDF p.689） |
| 鏈結串列＋加權合併 | $O(m + n \lg n)$ | Theorem 19.1（PDF p.690） |
| 森林＋僅依秩合併 | $O(m \lg n)$（緊確界 $\Theta$） | 樹高不超過 $\lfloor \lg n \rfloor$（PDF p.695、Exercise 19.3-3 / 19.4-4） |
| 森林＋僅路徑壓縮 | $\Theta\!\left(n + f \cdot \left(1 + \log_{2 + f/n} n\right)\right)$ | 書中陳述不證（PDF p.696） |
| **森林＋依秩合併＋路徑壓縮** | **$O(m \alpha(n))$** | **漸近最優，實務上 $\alpha(n) \le 4$**（PDF p.696、Theorem 19.14） |

**要記住的觀點**：單用依秩合併或單用路徑壓縮都能壓到對數等級，但唯有**兩者並用**才會產生協同效應，把總時間壓進幾乎線性的 $O(m \alpha(n))$。

---

## 重點 7：超快增長函數 $A_k(j)$ 與超慢反函數 $\alpha(n)$（19.4）

為了精確描述合併啟發式的時間上界，CLRS 定義一個類似 Ackermann 函數的雙參數函數 $A_k(j)$（$j, k \ge 0$，$k$ 稱為層級 level；$f^{(i)}$ 表示函數迭代 $i$ 次，PDF p.697）：

$$A_k(j) = \begin{cases} j + 1 & \text{if } k = 0, \\ A_{k-1}^{(j+1)}(j) & \text{if } k \ge 1. \end{cases}$$

由數學歸納法可得低層級閉合公式（Lemma 19.2 & 19.3，PDF p.697–698）：
- $A_0(j) = j + 1$
- $A_1(j) = 2j + 1$
- $A_2(j) = 2^{j+1}(j + 1) - 1$

觀察 $A_k(1)$ 的爆炸速度（PDF p.698–699）：
- $A_0(1) = 2$、$A_1(1) = 3$、$A_2(1) = 7$
- $A_3(1) = A_2(A_2(1)) = A_2(7) = 2^8 \cdot 8 - 1 = 2047$
- $A_4(1) = A_3(2047) = A_2^{(2048)}(2047) \gg A_2(2047) = 2^{2059} - 1 > 16^{514} \gg 10^{80}$（遠超可觀測宇宙的原子總數！）

接著定義其反函數 $\alpha(n)$ 為使 $A_k(1) \ge n$ 的最小層級 $k$：

$$\alpha(n) = \min \{k : A_k(1) \ge n\}$$

因此：
- $0 \le n \le 2 \Rightarrow \alpha(n) = 0$；$n = 3 \Rightarrow 1$；$4 \le n \le 7 \Rightarrow 2$；$8 \le n \le 2047 \Rightarrow 3$；$2048 \le n \le A_4(1) \Rightarrow 4$。

> **原文引用（PDF p.699）**
> "It is only for values of n so large that the term “astronomical” understates them (greater than A4(1), a huge number) that α(n) > 4, and so α(n) ≤ 4 for all practical purposes."

**要記住的觀點**：數學上 $O(m \alpha(n))$ 是超線性（superlinear），但因為 $A_4(1)$ 遠大於宇宙原子數，任何現實世界的輸入都滿足 $\alpha(n) \le 4$，實務上就是常數攤還時間。

---

## 重點 8：秩（Rank）的結構性質與操作轉換引理（19.4）

進入勢能法證明前，CLRS 先備妥四條乾淨的結構引理（PDF p.699–701）：

1. **Lemma 19.4（秩的單調性與凍結）**：對所有節點 $x$，恆有 $x.\text{rank} \le x.p.\text{rank}$，若 $x$ 不是根則**嚴格小於**（$x.\text{rank} < x.p.\text{rank}$）。$x.\text{rank}$ 初值為 0，只有在仍是根時才可能增加；一旦變成非根節點，其 `rank` **永久不再改變**；而父節點的秩 $x.p.\text{rank}$ 隨時間單調不減。
2. **Corollary 19.5**：沿著任意節點往樹根的簡單路徑，`rank` **嚴格遞增**。
3. **Lemma 19.6**：每個節點的 `rank` 至多為 $n - 1$（因至多 $n - 1$ 次 `LINK`，每次最多讓一個節點 `rank` 加 1）。雖然緊確上界其實是 $\lfloor \lg n \rfloor$（Exercise 19.4-2），但 $n - 1$ 這個較鬆的界已足夠用來證明 $O(m \alpha(n))$。
4. **Lemma 19.7（操作轉換）**：分析時把原序列 $S'$ 的每個 `UNION` 拆成「2 次 `FIND-SET` + 1 次 `LINK`」，得到操作數 $m$ 的新序列 $S$。因 $m' \le m \le 3m'$（即 $m = \Theta(m')$），只要證出 $S$ 花 $O(m \alpha(n))$，就能推出原序列 $S'$ 花 $O(m' \alpha(n))$。

> **原文引用（PDF p.700）**
> "For all nodes x, we have x.rank ≤ x.p.rank, with strict inequality if x ≠ x.p (x is not a root). The value of x.rank is initially 0, increases through time until x ≠ x.p, and from then on, x.rank does not change. The value of x.p.rank monotonically increases over time."

**要記住的觀點**：非根節點「自己 `rank` 凍住、爸爸 `rank` 只升不降」這條性質，意味著**父子秩差只會越來越大**——這正是勢能會隨路徑壓縮單調下降的根源。

---

## 重點 9：勢能函數設計——用 `level(x)` 與 `iter(x)` 量化父子秩差（19.4）

證明採用第 16 章的**勢能法（potential method）**：定義第 $q$ 次操作後整座森林的勢能 $\Phi_q = \sum_x \phi_q(x)$，初始空森林 $\Phi_0 = 0$，且恆有 $\Phi_q \ge 0$。

**白話直覺**：對一個非根節點 $x$（且 $x.\text{rank} \ge 1$），我們想衡量「爸爸的 `rank` 已經遙遙領先 $x$ 多少」。差距越大，代表 $x$ 越接近壓縮完畢、剩餘潛在開銷（勢能）應該越小。CLRS 用兩把尺來刻畫這段差距（PDF p.702–703）：
- **大刻度 $\text{level}(x) = \max\{k : A_k(x.\text{rank}) \le x.p.\text{rank}\}$**：代表 $x.p.\text{rank}$ 跨過了第幾層 $A_k$ 門檻，必滿足 $0 \le \text{level}(x) < \alpha(n)$，且隨時間單調不減。
- **小刻度 $\text{iter}(x) = \max\{i : A_{\text{level}(x)}^{(i)}(x.\text{rank}) \le x.p.\text{rank}\}$**：在目前這層 `level` 內，還能再連續套幾次 $A_{\text{level}(x)}$ 而不超過 $x.p.\text{rank}$，必滿足 $1 \le \text{iter}(x) \le x.\text{rank}$。

據此定義節點勢能（eq. 19.7）：

$$\phi_q(x) = \begin{cases} \alpha(n) \cdot x.\text{rank} & \text{if } x \text{ is a root or } x.\text{rank} = 0, \\ (\alpha(n) - \text{level}(x)) \cdot x.\text{rank} - \text{iter}(x) & \text{if } x \text{ is not a root and } x.\text{rank} \ge 1. \end{cases}$$

由此直接導出兩條關鍵性質：
- **Lemma 19.8 & Corollary 19.9**：恆有 $0 \le \phi_q(x) \le \alpha(n) \cdot x.\text{rank}$；且對非根且 `rank > 0` 的節點為嚴格小於（$\phi_q(x) < \alpha(n) \cdot x.\text{rank}$）。
- **Lemma 19.10**：對非根節點 $x$，執行 `LINK` 或 `FIND-SET` **絕不會增加其勢能**；若 $x.\text{rank} \ge 1$ 且 `level(x)` 或 `iter(x)` 發生變動，則勢能**至少下降 1**（即使 `level` 升 1 導致 `iter` 回跌，最多只回補 $x.\text{rank} - 1$，仍不敵 `level` 帶來的 $x.\text{rank}$ 降幅）。

> **原文引用（PDF p.704）**
> "That is, x’s potential cannot increase, and if it has positive rank and either level(x) or iter(x) changes, then x’s potential drops by at least 1."

**要記住的觀點**：把 `(level(x), iter(x))` 想成兩位數的進位計數器（`iter` 逢 `x.rank` 進位到 `level`）；只要計數器往前跳一格，節點勢能就穩定減少至少 1，剛好拿來付查詢路徑的過路費。

---

## 重點 10：三大操作攤還成本與 Theorem 19.14 的關鍵一步（19.4）

有了 Lemma 19.10，三種轉換後操作的攤還成本（實際成本 $+ \Delta\Phi$）逐一收網（PDF p.705–708）：

1. **`MAKE-SET`（Lemma 19.11）**：新建 `rank = 0` 節點，$\phi_q(x) = 0$、$\Delta\Phi = 0$，實際與攤還成本皆為 **$O(1)$**。
2. **`LINK(x, y)`（Lemma 19.12）**：設 `y` 成為 `x` 的父節點。實際成本 $O(1)$；`y` 原有子節點勢能不增（Lemma 19.10），`x` 從根變非根勢能不增甚至下降（Corollary 19.9），唯有 `y` 在 `rank` 加 1 時勢能上升 $\alpha(n)$。故攤還成本為 $O(1) + \alpha(n) = \mathbf{O(\alpha(n))}$。
3. **`FIND-SET`（Lemma 19.13，全章證明最關鍵的一步）**：
   - 設查詢路徑共有 $s$ 個節點，實際成本為 $O(s)$，且沒有任何節點勢能會增加。
   - **如何找出足夠多「勢能必降 $\ge 1$」的節點來抵銷 $O(s)$？** 挑選路徑上滿足以下條件的節點 $x$：$x.\text{rank} > 0$，且在路徑更上方存在另一個非根節點 $y$ 使得壓縮前 $\text{level}(y) = \text{level}(x) = k$。
   - 因為 `level` 只有 $0, 1, \dots, \alpha(n) - 1$ 共 $\alpha(n)$ 種取值，整條路徑上**不滿足**此條件的節點至多只有 **$\alpha(n) + 2$ 個**（起點若 `rank = 0`、終點樹根、以及每個 `level` 最後出現的那個節點）。
   - 對其餘至少 $\max\{0, s - (\alpha(n) + 2)\}$ 個節點 $x$：壓縮前 $y.\text{rank} \ge x.p.\text{rank} \ge A_k^{(i)}(x.\text{rank})$，又 $y.p.\text{rank} \ge A_k(y.\text{rank}) \ge A_k(A_k^{(i)}(x.\text{rank})) = A_k^{(i+1)}(x.\text{rank})$。路徑壓縮讓 $x$ 與 $y$ 共用樹根當父節點，故壓縮後 $x$ 的新父節點秩必 $\ge$ 原 $y.p.\text{rank} \ge A_k^{(i+1)}(x.\text{rank})$——這強迫 $\text{iter}(x)$ 至少從 $i$ 跳升到 $i + 1$（或 `level(x)` 升級），依 Lemma 19.10 勢能必降至少 1！

> **原文引用（PDF p.708）**
> "The amortized cost of the FIND-SET operation is the actual cost plus the change in potential. The actual cost is O(s), and we have shown that the total potential decreases by at least max {0, s − (α(n) + 2)}. The amortized cost, therefore, is at most O(s) − (s − (α(n) + 2)) = O(s) − s + O(α(n)) = O(α(n)), since we can scale up the units of potential to dominate the constant hidden in O(s)."

結合 Lemmas 19.7、19.11、19.12、19.13，即得全章主定理 **Theorem 19.14**：在依秩合併與路徑壓縮的互斥集合森林上，任意 $m$ 個操作（含 $n$ 次 `MAKE-SET`）的總時間為 **$O(m \alpha(n))$**。

**要記住的觀點**：路徑壓縮之所以快，不只是「下次查變快」，而是在**這次**長路徑查詢裡，除了至多 $\alpha(n) + 2$ 個各層殿後節點外，其餘每個節點都因為被「拉去認同層前輩的祖先當爸爸」而推進了 `iter`，把路費從預存勢能中一次抵銷掉。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 19 章末的 *Chapter Notes*（PDF p.713–714）梳理了並查集演算法與分析史的經典里程碑：

- **上界演進**：Hopcroft 與 Ullman 最早證出 $O(m \lg^* n)$；**R. E. Tarjan** 利用聚合法首次以 Ackermann 反函數證出緊確上界（本章 19.4 的勢能法版本改編自 Tarjan 後續基於 Kozen 分析的證明；Harfst 與 Reingold 亦給出對應勢能版本）。
- **實作變體與隨機化**：Tarjan 與 van Leeuwen 探討了**單趟法（one-pass methods）**等路徑壓縮變體（常數因子有時優於兩趟法）；Goel 等人證明**隨機連結（linking randomly）**與依秩合併有相同漸近時間；Gabow 與 Tarjan 證明某些特殊應用下可做到嚴格線性 $O(m)$。
- **理論下界**：Tarjan 證明滿足特定技術條件的互斥集合資料結構存在與反 Ackermann 函數相符的下界，後由 Fredman 與 Saks 在 $(\lg n)$-bit 字組記憶體存取模型下推廣。

> **原文引用（PDF p.713）**
> "Tarjan and van Leeuwen [432] discuss variants on the path-compression heuristic, including “one-pass methods,” which sometimes offer better constant factors in their performance than do two-pass methods."

> **原文引用（PDF p.713）**
> "Goel et al. [182] prove that linking disjoint-set trees randomly yields the same asymptotic running time as union by rank. Gabow and Tarjan [166] show that in certain applications, the disjoint-set operations can be made to run in O(m) time."

---

## 精選習題／思考題

- **Exercise 19.3-2**（PDF p.696）：寫出非遞迴版（iterative）帶路徑壓縮的 `FIND-SET`（實務工程必備，避免極端情況堆疊溢位）。
- **Exercise 19.4-2 & 19.4-3**（PDF p.708）：證明每個節點的 `rank` 至多為 $\lfloor \lg n \rfloor$，並據此算出每個節點存 `x.rank` 實際需要幾個位元（僅需 $O(\lg \lg n)$ bits！）。
- **Problem 19-1（Offline minimum）**（PDF p.709–710）：在離線情境下，將一連串 `INSERT` 與 `EXTRACT-MIN` 依 `E` 切分成區間集合 $K_j$，示範如何用互斥集合高效解出每次 `EXTRACT-MIN` 的結果。
- **Problem 19-2（Depth determination）**（PDF p.711–712）：在森林節點上附加「偽距離（pseudodistance）」`v.d`，讓路徑壓縮與依秩合併同時維護樹中深度查詢（經典「帶權並查集」原型）。
- **Problem 19-3（Tarjan’s offline lowest-common-ancestors algorithm）**（PDF p.712–713）：以樹走訪結合並查集與 `ancestor` 屬性，一次離線回答大量最近共同祖先（LCA）查詢。

---

## 我的整理：本章帶走的 5 句話

1. **互斥集合專解動態等價類與連通性**：只靠 `MAKE-SET`、`UNION`、`FIND-SET` 三個操作，就能在邊不斷加入時即時維護連通元件；靜態圖交給 DFS，動態加邊交給並查集。
2. **「小併入大」就能把 $\Theta(n^2)$ 救到 $O(m + n \lg n)$**：即使是簡單的鏈結串列，只要永遠把短串列併進長串列，每個元素一輩子最多只會搬家 $\lceil \lg n \rceil$ 次。
3. **森林加上「依秩合併 + 路徑壓縮」幾乎等於 $O(1)$**：`rank` 是樹高上界且路徑壓縮絕不改 `rank`；兩者合體達到 $O(m \alpha(n))$，實務上 $\alpha(n) \le 4$。
4. **勢能法證明的核心是「同層躍遷抵銷路費」**：路徑壓縮把路徑上同 `level` 的非殿後節點直接掛上更高的樹根，逼出 `iter` 或 `level` 增長、勢能下降，把長路徑查詢的成本 $O(s)$ 完美抵銷到 $O(\alpha(n))$。
5. **並查集的延伸不只連通判斷**：在父邊存偏移量可做帶權並查集（Problem 19-2 深度判定），搭配 DFS 與代表元附掛屬性還能解離線最小元（19-1）與 Tarjan 離線 LCA（19-3）。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.10 Elementary Data Structures](ch10-elementary-data-structures.md)（鏈結串列與有根樹表示法）+ [Ch.16 Amortized Analysis](ch16-amortized-analysis.md)（聚合法與勢能法）→ **本章 `Ch.19 Data Structures for Disjoint Sets`** → `Ch.20 Elementary Graph Algorithms`（靜態圖 DFS 連通元件對照）+ `Ch.21 Minimum Spanning Trees`（Kruskal 演算法的核心引擎）
- **另一本書對應**：Thareja 無獨立章節；僅於 [Thareja 第 13 章 Graphs](../thareja/ch13-graphs.md)（13.8.3 Kruskal 演算法）簡述判斷兩頂點是否屬於同一連通元件／同一棵樹的概念，未展開並查集結構與複雜度分析。
- **本專案實作對應**：[22-union-find/README.md](../../22-union-find/README.md)（含 C 語言迴圈兩趟路徑壓縮＋依秩合併實作 `dsu.h`/`dsu.c`、驗證 $2^r \le \text{size}$ 與百萬長鏈防爆堆疊的 `test_dsu.c`，以及 LeetCode 1971 / 547 / 684 / 990 題解）
