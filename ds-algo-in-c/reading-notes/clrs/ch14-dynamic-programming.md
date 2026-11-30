# 第 14 章：Dynamic Programming（動態規劃）

> 對應原書 PDF p.481–551｜**完整版**

## 這章在幹嘛

這一章正式開啟 Part IV（進階設計與分析技術），系統化介紹求解最佳化問題的核心典範——**動態規劃（Dynamic Programming, DP）**。當一個問題像分治法一樣可拆解為子問題，但子問題之間會**反覆重疊**時，直接遞迴會浪費指數級時間重算；DP 透過「**每個子問題只算一次並查表記憶**」，以空間換取多項式時間。

整章採「**兩個實戰暖身 → 抽離理論要件 → 兩個進階應用**」的五節結構：

1. **切鋼條 Rod Cutting（14.1）**：從 $O(2^n)$ 樸素遞迴導入 **Top-Down 備忘錄法**、**Bottom-Up 填表法**、**子問題圖（Subproblem Graph）**與解的還原
2. **矩陣鏈乘 Matrix-Chain Multiplication（14.2）**：首次完整示範「四步驟 DP 開發流程」，引出經典的 $\Theta(n^3)$ **區間 DP**
3. **DP 核心要素 Elements of DP（14.3）**：精確定義**最佳子結構（Optimal Substructure）**（含剪貼法與獨立性反例）與**重疊子問題（Overlapping Subproblems）**
4. **最長共同子序列 LCS（14.4）**：示範「依問題條件排除子問題」的雙前綴 DP（$\Theta(mn)$）與空間壓縮取捨
5. **最佳二元搜尋樹 Optimal BST（14.5）**：給定成功／失敗搜尋機率分布，用區間 DP 在 $\Theta(n^3)$ 內構造期望搜尋成本最低的靜態 BST

---

## 重點 1：DP 的本質、與分治法的差異，以及四步驟開發流程

書中開宗明義澄清兩個容易誤解的術語：第一，這裡的 **Programming** 指的是**表格法（tabular method）**，不是寫程式；第二，最佳化問題可能存在多個同為最優的解，因此嚴謹說法是「**一個**最佳解（*an* optimal solution）」，而非「唯一最佳解（*the* optimal solution）」。

> **原文引用（PDF p.481）**
> "Dynamic programming, like the divide-and-conquer method, solves problems by combining the solutions to subproblems. (“Programming” in this context refers to a tabular method, not to writing computer code.) ... In contrast, dynamic programming applies when the subproblems overlap—that is, when subproblems share subsubproblems."

設計任何 DP 演算法都遵循固定的**四步驟流程**（PDF p.481–482）：

1. **刻畫最佳解的結構**（Characterize the structure of an optimal solution）
2. **遞迴定義最佳解的值**（Recursively define the value of an optimal solution）
3. **計算最佳解的值**（Compute the value of an optimal solution，通常由下而上）
4. **由已算資訊還原出最佳解本身**（Construct an optimal solution from computed information）

若題目只需要最佳「數值」而不需要「具體方案」，可省略步驟 4；若需要步驟 4，通常在步驟 3 順手多記一張決策表最划算。

**要記住的觀點**：分治法處理「互不相交」的子問題，DP 處理「反覆重疊」的子問題；四步驟中的前兩步決定狀態與轉移式，後兩步才是實作填表與還原。

---

## 重點 2：切鋼條（Rod Cutting）——從 $2^n$ 樸素遞迴到單子問題遞迴式

給定長度 $n$ 吋的鋼條與價目表 $p_1, \dots, p_n$（切割免費），求最大收益 $r_n$。長度 $n$ 的鋼條共有 $n-1$ 個可切位置，每處獨立決定「切或不切」，因此暴力枚舉共有 $2^{n-1}$ 種切法（PDF p.483）。

原書先寫出直覺的「雙子問題」式 (14.1)：$r_n = \max(p_n, r_1 + r_{n-1}, \dots, r_{n-1} + r_1)$，展現切鋼條具備**最佳子結構**：

> **原文引用（PDF p.485）**
> "We say that the rod-cutting problem exhibits optimal substructure: optimal solutions to a problem incorporate optimal solutions to related subproblems, which you may solve independently."

接著書中給出一個更簡潔的等價視角（式 14.2）：**把最左邊第一段長度 $i$ 視為「不再切割」的完整段，只有右側剩餘長度 $n - i$ 繼續最佳切割**（不切就是 $i = n$ 且剩餘 $r_0 = 0$）：

$$r_n = \max_{1 \le i \le n} (p_i + r_{n-i})$$

如此一來，每個狀態只依賴**一個**子問題而非兩個。若直接照式 (14.2) 寫成樸素遞迴 `CUT-ROD(p, n)`（PDF p.486）：

```text
CUT-ROD(p, n)
1  if n == 0
2      return 0
3  q = -infinity
4  for i = 1 to n
5      q = max {q, p[i] + CUT-ROD(p, n - i)}
6  return q
```

分析呼叫總次數：$T(0) = 1$，$T(n) = 1 + \sum_{j=0}^{n-1} T(j)$，解得 **$T(n) = 2^n$**（遞迴樹有 $2^n$ 個節點、$2^{n-1}$ 片葉，每片葉對應一種切法）。$n$ 每加 1 執行時間就翻倍，$n = 40$ 就可能跑超過一小時。

**要記住的觀點**：固定「最左端第一段不再切」能把雙子問題簡化成單子問題；但未記憶的遞迴會反覆重算相同長度，導致總呼叫數爆炸至 $2^n$。

---

## 重點 3：兩種 DP 實作、子問題圖（Subproblem Graph）與解的還原

DP 用額外記憶體記住每個子問題首次算出的答案，是經典的**時間與空間權衡（time-memory trade-off）**，把切鋼條從 $2^n$ 直接壓到 $\Theta(n^2)$：

> **原文引用（PDF p.488）**
> "Saving subproblem solutions comes with a cost: the additional memory needed to store solutions. Dynamic programming thus serves as an example of a time-memory trade-off. ... A dynamic-programming approach runs in polynomial time when the number of distinct subproblems involved is polynomial in the input size and you can solve each such subproblem in polynomial time."

原書以切鋼條對比兩種等價實作（PDF p.488–490，註腳 2 特別強調 **memoization** 源自 memo「備忘」，並非 memorization 拼錯）：
- **Top-Down with Memoization（`MEMOIZED-CUT-ROD`）**：沿用自然遞迴，先查陣列 `r[n] >= 0` 是否已算過，是就直接回傳，否則計算並寫回 `r[n]`。
- **Bottom-Up（`BOTTOM-UP-CUT-ROD`）**：按子問題規模由小到大（`j = 1 to n`）依序填表，計算 `r[j]` 時所有 `r[j - i]` 皆已就緒。

![重疊子問題與子問題圖：CUT-ROD(p, 4) 遞迴樹 vs. 摺疊 DAG](images/ch14-recursion-vs-subproblem-dag.png)

**子問題圖（Subproblem Graph）**是分析任何 DP 的萬能透視鏡（PDF p.491–492）：把遞迴樹中相同標籤的節點合併成單一頂點，邊 $(x, y)$ 表示解 $x$ 需直接用到 $y$。這張有向無環圖（DAG）直接串起兩種實作與複雜度：

> **原文引用（PDF p.492）**
> "Using terminology that we’ll see in Section 20.4, in a bottom-up dynamic-programming algorithm, you consider the vertices of the subproblem graph in an order that is a “reverse topological sort,” or a “topological sort of the transpose” of the subproblem graph. ... Similarly, using notions that we’ll visit in Section 20.3, you can view the top-down method (with memoization) for dynamic programming as a “depth-first search” of the subproblem graph."

若每個頂點的計算時間正比於其出度，整個 DP 的總時間就是子問題圖的線性大小 $O(|V| + |E|)$（切鋼條為 $n+1$ 頂點、$\Theta(n^2)$ 條邊）。

**還原切法（PDF p.493–494）**：`EXTENDED-BOTTOM-UP-CUT-ROD` 在更新最大收益時順手把最佳第一刀長度記在 `s[j] = i`，接著 `PRINT-CUT-ROD-SOLUTION` 用一個 `while n > 0` 迴圈印出 `s[n]` 並令 `n = n - s[n]` 即可還原完整切法（例如原書價目表 $n = 7$ 印出 `1` 與 `6`）。

**要記住的觀點**：畫出子問題圖 DAG，就能同時看出 Bottom-Up 的合法填表順序（反拓撲序）與時間複雜度 $O(|V|+|E|)$。

---

## 重點 4：矩陣鏈乘（Matrix-Chain Multiplication）——$\Theta(n^3)$ 區間 DP

給定矩陣鏈 $\langle A_1, A_2, \dots, A_n \rangle$，其中 $A_i$ 維度為 $p_{i-1} \times p_i$。矩陣乘法滿足結合律，但**完全括號化（full parenthesization）**順序會造成天壤之別的純量乘法次數：例如維度 $10 \times 100$、$100 \times 5$、$5 \times 50$ 的三個矩陣，$((A_1 A_2) A_3)$ 只花 **7,500** 次乘法，而 $(A_1 (A_2 A_3))$ 卻要 **75,000** 次（差 10 倍！）。

> **原文引用（PDF p.497）**
> "The matrix-chain multiplication problem does not entail actually multiplying matrices. The goal is only to determine an order for multiplying matrices that has the lowest cost. Typically, the time invested in determining this optimal order is more than paid for by the time saved later on when actually performing the matrix multiplications (such as performing only 7500 scalar multiplications instead of 75,000)."

暴力枚舉不可行：括號法數量 $P(n)$ 滿足 Catalan 數遞迴式，成長率為 $\Omega(4^n / n^{3/2})$（亦為 $\Omega(2^n)$）。改用四步驟 DP：

- **步驟 1（結構）**：若 $A_{i:j} = A_i \cdots A_j$ 的最佳括號在 $A_k$ 與 $A_{k+1}$ 之間切開（$i \le k < j$），則左子鏈 $A_{i:k}$ 與右子鏈 $A_{k+1:j}$ 的括號方式必各自最優（否則可替換得更低成本，矛盾）。
- **步驟 2（遞迴式 14.7）**：令 $m[i, j]$ 為計算 $A_{i:j}$ 的最少純量乘法次數（另用 $s[i, j]$ 記錄最佳切點 $k$）：

$$m[i, j] = \begin{cases} 0 & \text{if } i = j, \\ \displaystyle\min_{i \le k < j} \{ m[i, k] + m[k+1, j] + p_{i-1} p_k p_j \} & \text{if } i < j. \end{cases}$$

- **步驟 3（由短鏈到長鏈填表）**：子問題 $A_{i:j}$ 依賴的所有 $A_{i:k}$ 與 $A_{k+1:j}$ 鏈長皆嚴格小於 $j - i + 1$，因此外層迴圈必須**按鏈長 $l = 2 \dots n$ 由短到長**（即沿上三角對角線推進，PDF p.501–502）：

```text
MATRIX-CHAIN-ORDER(p, n)
 1  let m[1 : n, 1 : n] and s[1 : n - 1, 2 : n] be new tables
 2  for i = 1 to n
 3      m[i, i] = 0
 4  for l = 2 to n                        // l 為子鏈長度
 5      for i = 1 to n - l + 1
 6          j = i + l - 1
 7          m[i, j] = +infinity
 8          for k = i to j - 1
 9              q = m[i, k] + m[k + 1, j] + p[i - 1] * p[k] * p[j]
10              if q < m[i, j]
11                  m[i, j] = q
12                  s[i, j] = k
13  return m and s
```

- **步驟 4（還原括號）**：`PRINT-OPTIMAL-PARENS(s, i, j)` 若 $i = j$ 印出 `A_i`，否則依 `s[i, j]` 遞迴印出 `(` + 左子鏈 + 右子鏈 + `)`。在 Fig. 14.5 的 6 矩陣範例中，求得 $m[1, 6] = 15{,}125$、最佳括號為 `((A1(A2A3))((A4A5)A6))`。

**複雜度**：三層巢狀迴圈，時間 **$\Theta(n^3)$**（下界見 Exercise 14.2-5）、空間 **$\Theta(n^2)$**。

**要記住的觀點**：區間 DP 的填表順序絕不能照 `(i, j)` 逐列亂填，必須**以區間長度 $l$ 由短到長**推進，才能保證查 `m[i, k]` 與 `m[k+1, j]` 時皆已算完。

---

## 重點 5：DP 兩大要素（一）——最佳子結構與剪貼證明法

14.3 節從前兩題抽離出 DP 的兩大檢驗條件：**最佳子結構（optimal substructure）**與**重疊子問題（overlapping subproblems）**。

發現最佳子結構有一套固定四步思考模式（PDF p.507–508）：
1. 證明解的結構包含「做一個選擇」（例如第一刀切哪裡、矩陣在哪裡切分），該選擇留下一個或多個子問題。
2. **先假設已經拿到導向最佳解的那個選擇**（先別煩惱怎麼找它）。
3. 確認該選擇衍生出哪些子問題，以及如何最簡潔地刻畫子問題空間。
4. 用**剪貼法（cut-and-paste）**反證：假設某個子問題的解不是最優，把非最優子解「剪掉」再「貼上」更優子解，就能湊出比原最佳解更好的全局解，產生矛盾！

**狀態空間設計原則（PDF p.508）**：盡量保持子問題空間越簡單越好，不夠用再擴張。切鋼條只變動長度一端（$1$ 維）就封閉；但矩陣鏈若硬把子問題限制在 $A_1 \cdots A_j$，切開後右半部 $A_{k+1} \cdots A_j$ 就不在空間內，因此被迫擴張成「**兩端 $i, j$ 皆可變動**」的 $2$ 維區間空間。

**複雜度速算口訣（PDF p.509）**：

> **原文引用（PDF p.509）**
> "Informally, the running time of a dynamic-programming algorithm depends on the product of two factors: the number of subproblems overall and how many choices you look at for each subproblem."

- 切鋼條：$\Theta(n)$ 個子問題 $\times$ 每題 $O(n)$ 個選擇 $= O(n^2)$。
- 矩陣鏈乘：$\Theta(n^2)$ 個子問題 $\times$ 每題 $O(n)$ 個切點 $= O(n^3)$。

書中亦在此預告 DP 與第 15 章**貪心演算法（Greedy Algorithms）**的分水嶺：兩者都需要最佳子結構，但 DP 是**先把所有相關子問題都解完再做最明智的選擇**；貪心則是**先憑局部法則直接做決定，再只解剩下的單一子問題**（PDF p.510）。

**要記住的觀點**：狀態空間必須在遞迴拆解下「封閉」；而 DP 的時間複雜度直覺上就是「狀態數 $\times$ 單狀態轉移選擇數」。

---

## 重點 6：精妙陷阱——子問題獨立性（最短路徑 vs. 最長簡單路徑）

並不是看起來能拆成兩段的圖論問題都具備最佳子結構！原書用一組極具殺傷力的對照題點出隱藏前提——**子問題獨立性（independence）**（PDF p.510–513）：

- **無權最短路徑（Unweighted Shortest Path）**：若 $u \leadsto w \leadsto v$ 是最短路徑，則 $p_1: u \leadsto w$ 與 $p_2: w \leadsto v$ 必各自最短。兩者**彼此獨立**——它們不可能共享除了 $w$ 以外的任何頂點 $x$，否則剪去 $x \leadsto w \leadsto x$ 的迴路可得到更短的 $u \leadsto v$ 路徑（邊數至少少 2），矛盾。
- **無權最長簡單路徑（Unweighted Longest Simple Path）**：**完全沒有最佳子結構！**在 Fig. 14.6 的 4 頂點有向圖中，$q \to r \to t$ 是 $q$ 到 $t$ 的最長簡單路徑，但子路徑 $q \to r$ 卻不是 $q$ 到 $r$ 最長的（$q \to s \to t \to r$ 更長），$r \to t$ 也不是 $r$ 到 $t$ 最長的（$r \to q \to s \to t$ 更長）。如果強行把兩條最長子路徑拼起來，得到 $q \to s \to t \to r \to q \to s \to t$——**頂點重複，根本不是合法簡單路徑！**這題實際上是 NP-complete 問題（第 34 章）。

> **原文引用（PDF p.512）**
> "Why is the substructure of a longest simple path so different from that of a shortest path? Although a solution to a problem for both longest and shortest paths uses two subproblems, the subproblems in finding the longest simple path are not independent, whereas for shortest paths they are. What do we mean by subproblems being independent? We mean that the solution to one subproblem does not affect the solution to another subproblem of the same problem."

許多讀者會疑惑：「DP 不是要求子問題『重疊』嗎？怎麼又要求子問題『獨立』？」原書在註腳 6 給出教科書級的精準釐清：

> **原文引用（PDF p.551）**
> "Two subproblems of the same problem are independent if they do not share resources. Two subproblems are overlapping if they are really the same subproblem that occurs as a subproblem of different problems."

**要記住的觀點**：「獨立」指同一個父問題拆出的兩個子問題**不搶奪彼此資源**（如不可重複使用的頂點）；「重疊」指不同父問題會**反覆查到同一個子問題**——兩者在不同維度，毫不矛盾。

---

## 重點 7：DP 兩大要素（二）——重疊子問題、備忘錄法與實作取捨

第二個要件是**重疊子問題**：樸素遞迴樹一再造訪相同狀態，但相異子問題總數僅為多項式（例如矩陣鏈只有 $\binom{n}{2} + n = \Theta(n^2)$ 個）。

原書以 `RECURSIVE-MATRIX-CHAIN` 為例，用代入法證明未記憶遞迴的時間滿足 $T(n) \ge 1 + \sum_{k=1}^{n-1}(T(k) + T(n-k) + 1) = 2\sum_{i=1}^{n-1} T(i) + n$，歸納可得 **$T(n) \ge 2^{n-1} = \Omega(2^n)$**（PDF p.515–516）。

改為 Top-Down 備忘錄版 `MEMOIZED-MATRIX-CHAIN` / `LOOKUP-CHAIN`（初始化 `m[i, j] = ∞` 表示尚未計算，PDF p.517–519）後，呼叫可嚴格分為兩類：
1. **首次造訪（`m[i, j] == ∞`）**：每格最多發生一次，共 $\Theta(n^2)$ 次；每次迴圈發出 $O(n)$ 次遞迴呼叫。
2. **命中快取（`m[i, j] < ∞`）**：皆由第一類呼叫觸發，總次數至多 $O(n^3)$，每次 $O(1)$ 直接回傳。

兩類加總即得 **$O(n^3)$**，把指數時間降為多項式。實務上 Bottom-Up 與 Top-Down 的選擇權衡如下（PDF p.519–520）：

| 維度 | Bottom-Up（由下而上填表） | Top-Down + Memoization（備忘錄法） |
|---|---|---|
| **常數因子** | 較優（無遞迴呼叫開銷、表維護簡單） | 較高（函式呼叫堆疊 + 查表判斷） |
| **狀態覆蓋** | 必須填完所有規劃的表格項目 | **只計算真正會被遞迴觸及的子問題** |
| **進階優化** | 易利用規則的存取模式做空間壓縮 | 若狀態稀疏，可用 Hash Table 取代陣列（註腳 7） |

> **原文引用（PDF p.519–520）**
> "In general practice, if all subproblems must be solved at least once, a bottom-up dynamic-programming algorithm usually outperforms the corresponding top-down memoized algorithm by a constant factor, because the bottom-up algorithm has no overhead for recursion and less overhead for maintaining the table. ... On the other hand, in certain situations, some of the subproblems in the subproblem space might not need to be solved at all. In that case, the memoized solution has the advantage of solving only those subproblems that are definitely required."

此外，書中點出「**是否保留決策表 `s[i, j]`**」的判斷準則（PDF p.516–517）：矩陣鏈每格要從 $j - i$ 個切點中選一（非常數 $\omega(1)$），若不存 `s[i, j]`，還原每一步都要重掃 $\Theta(j - i)$；存了 `s[i, j]` 才能 $O(1)$ 查切點。反觀下一節的 LCS 每格只看 3 鄰格（常數），就可以省掉決策表！

**要記住的觀點**：所有子問題都要算時優先選 Bottom-Up；狀態稀疏只用到一小部分時選 Top-Down Memoization；每步選擇數為 $\omega(1)$ 時務必多存決策表以加速還原。

---

## 重點 8：最長共同子序列（LCS）——前綴子問題與條件排除

生物資訊比對兩段 DNA 序列 $X = \langle x_1, \dots, x_m \rangle$ 與 $Y = \langle y_1, \dots, y_n \rangle$ 時，常以**最長共同子序列（Longest Common Subsequence, LCS）**衡量相似度——子序列允許跳過字元、不要求連續，只要維持原本相對順序即可。暴力枚舉 $X$ 的所有子序列需 $2^m$ 次。

自然子問題空間是兩序列的**前綴配對** $X_i$ 與 $Y_j$。**Theorem 14.1（Optimal substructure of an LCS，PDF p.523）** 設 $Z = \langle z_1, \dots, z_k \rangle$ 為 $X$ 與 $Y$ 的任一 LCS：
1. 若 $x_m = y_n$，則必有 $z_k = x_m = y_n$，且 $Z_{k-1}$ 是 $X_{m-1}$ 與 $Y_{n-1}$ 的 LCS（剪貼證明：若 $z_k \ne x_m$ 可把 $x_m$ 接在 $Z$ 尾得長度 $k+1$，矛盾）。
2. 若 $x_m \ne y_n$ 且 $z_k \ne x_m$，則 $Z$ 是 $X_{m-1}$ 與 $Y$ 的 LCS。
3. 若 $x_m \ne y_n$ 且 $z_k \ne y_n$，則 $Z$ 是 $X$ 與 $Y_{n-1}$ 的 LCS。

由此得出長度 $c[i, j]$ 的遞迴式 (14.9)（PDF p.524）：

$$c[i, j] = \begin{cases} 0 & \text{if } i = 0 \text{ or } j = 0, \\ c[i-1, j-1] + 1 & \text{if } i, j > 0 \text{ and } x_i = y_j, \\ \max(c[i, j-1], c[i-1, j]) & \text{if } i, j > 0 \text{ and } x_i \ne y_j. \end{cases}$$

原書特別點出 LCS 與前兩題的一個關鍵差別——**依輸入條件直接排除分支**：

> **原文引用（PDF p.524）**
> "In this recursive formulation, a condition in the problem restricts which subproblems to consider. When xi = yj, you can and should consider the subproblem of finding an LCS of Xi−1 and Yj−1. Otherwise, you instead consider the two subproblems of finding an LCS of Xi and Yj−1 and of Xi−1 and Yj."

`LCS-LENGTH` 採**列主序（row-major order）**填完 $c[0:m, 0:n]$ 與方向表 $b[1:m, 1:n]$（`↖`、`↑`、`←`），每格 $\Theta(1)$、總時間 **$\Theta(mn)$**；`PRINT-LCS(b, X, m, n)` 沿箭頭回溯，每次遞迴至少把 $i$ 或 $j$ 減 1，總時間 **$O(m + n)$**（PDF p.525–527）：

```text
LCS-LENGTH(X, Y, m, n)
 1  let b[1 : m, 1 : n] and c[0 : m, 0 : n] be new tables
 2  for i = 1 to m: c[i, 0] = 0
 3  for j = 0 to n: c[0, j] = 0
 4  for i = 1 to m
 5      for j = 1 to n
 6          if x[i] == y[j]
 7              c[i, j] = c[i - 1, j - 1] + 1;  b[i, j] = "↖"
 8          elseif c[i - 1, j] >= c[i, j - 1]
 9              c[i, j] = c[i - 1, j];          b[i, j] = "↑"
10          else
11              c[i, j] = c[i, j - 1];          b[i, j] = "←"
12  return c and b
```

![兩種經典 2D DP 填表範式：區間型（2D/1D）vs. 雙前綴型（2D/0D）](images/ch14-2d-dp-table-patterns.png)

**要記住的觀點**：LCS 是「雙前綴 + 條件分流」的經典 2D/0D 模型——相異狀態 $\Theta(mn)$ 個，每格只看左上、上、左 3 個固定鄰格，填表 $\Theta(mn)$、回溯 $O(m+n)$。

---

## 重點 9：LCS 的工程空間優化——省 `b` 表與滾動列取捨

寫完基礎 DP 後，14.4 節專門示範「**改善常數空間**」與「**改善漸近空間**」兩個層次的優化（PDF p.527–528）：

1. **完全移除方向表 `b`（常數倍空間優化）**：因為每格 `c[i, j]` 只依賴 3 個鄰格（常數個），回溯時只需比對 `x[i] == y[j]` 與 `c[i-1, j]`、`c[i, j-1]` 就能在 $O(1)$ 內反推當初走的方向（Exercise 14.4-2），依然在 $O(m+n)$ 內還原 LCS。不過因仍需保留整個 `c` 表，漸近空間仍是 $\Theta(mn)$。
2. **只留兩列甚至一列（漸近空間壓縮）**：計算第 $i$ 列時只會讀第 $i - 1$ 列，因此只算長度時只需 $2 \cdot \min\{m, n\}$ 格；更進一步用一個暫存變數保留左上角，甚至只需 **$\min\{m, n\} + O(1)$** 格（Exercise 14.4-4）。但這項壓縮有一個硬代價：

> **原文引用（PDF p.528）**
> "You can, however, reduce the asymptotic space requirements for LCS-LENGTH, since it needs only two rows of table c at a time: the row being computed and the previous row. ... This improvement works if you need only the length of an LCS. If you need to reconstruct the elements of an LCS, the smaller table does not keep enough information to retrace the algorithm’s steps in O(m + n) time."

**要記住的觀點**：滾動列能把 LCS 空間從 $\Theta(mn)$ 壓到 $O(\min(m, n))$，但只適用於「只要最佳值、不需直接還原路徑」的情境。

---

## 重點 10：最佳二元搜尋樹（Optimal BST）——問題模型與反直覺事實

假設要做英譯拉脫維亞文翻譯器，已知 $n$ 個有序鍵 $k_1 < k_2 < \dots < k_n$ 的成功搜尋機率 $p_1, \dots, p_n$，以及落在鍵之間的 $n + 1$ 個**虛擬葉鍵（dummy keys）** $d_0, d_1, \dots, d_n$ 的失敗搜尋機率 $q_0, \dots, q_n$（$d_0$ 表小於 $k_1$，$d_i$ 表介於 $k_i$ 與 $k_{i+1}$，$d_n$ 表大於 $k_n$），滿足 $\sum_{i=1}^n p_i + \sum_{i=0}^n q_i = 1$（PDF p.529–531）。

若一次搜尋的實際成本定義為走訪節點數（$= \text{depth}_T + 1$），則整棵樹 $T$ 的**期望搜尋成本**為（式 14.11，PDF p.531–532）：

$$E[\text{search cost in } T] = 1 + \sum_{i=1}^n \text{depth}_T(k_i) \cdot p_i + \sum_{i=0}^n \text{depth}_T(d_i) \cdot q_i$$

紅黑樹雖然保證最壞 $O(\lg n)$，卻可能把高頻詞（如 `the`）放深處、冷僻詞（如 `naumachia`）放根部。更令人意外的是，Fig. 14.9 的 5 鍵範例打破了兩個常見直覺：

> **原文引用（PDF p.532）**
> "This example demonstrates that an optimal binary search tree is not necessarily a tree whose overall height is smallest. Nor does an optimal binary search tree always have the key with the greatest probability at the root. Here, key k5 has the greatest search probability of any key, yet the root of the optimal binary search tree shown is k2. (The lowest expected cost of any binary search tree with k5 at the root is 2.85.)"

所有可能 BST 數量同樣是 Catalan 數 $\Omega(4^n / n^{3/2})$，無法暴力枚舉，必須交給 DP。

**要記住的觀點**：Optimal BST 不是貪心把最高機率放根部、也不是追求最小樹高，而是權衡每個鍵與其左右虛擬鍵的加權深度總和。

---

## 重點 11：`OPTIMAL-BST` 遞迴推導——子樹下沉加總 $w(i, j)$ 與 $\Theta(n^3)$ 建表

BST 的任何子樹必然涵蓋一段**連續區間的實鍵** $k_i, \dots, k_j$ 與對應的**虛擬鍵** $d_{i-1}, \dots, d_j$（PDF p.532–533）。若選 $k_r$（$i \le r \le j$）作根，左子樹涵蓋 $k_i \dots k_{r-1}$，右子樹涵蓋 $k_{r+1} \dots k_j$。當 $r = i$ 時左子樹無實鍵，規約為區間 $(i, i-1)$，僅含單一虛擬鍵 $d_{i-1}$，其期望成本 $e[i, i-1] = q_{i-1}$。

**推導最關鍵的一步（PDF p.534）**：當原本獨立的一棵子樹被掛到根 $k_r$ 底下成為左右子樹時，**子樹內每個節點（實鍵與虛擬鍵）的深度都剛好增加 1**！

> **原文引用（PDF p.534）**
> "What happens to the expected search cost of a subtree when it becomes a subtree of a node? The depth of each node in the subtree increases by 1. By equation (14.11), the expected search cost of this subtree increases by the sum of all the probabilities in the subtree."

定義子樹總機率 $w(i, j) = \sum_{l=i}^j p_l + \sum_{l=i-1}^j q_l$，則掛上 $k_r$ 的成本為：

$$p_r + (e[i, r-1] + w(i, r-1)) + (e[r+1, j] + w(r+1, j)) = e[i, r-1] + e[r+1, j] + w(i, j)$$

因為 $w(i, r-1) + p_r + w(r+1, j) = w(i, j)$，取遍所有候選根 $r \in [i, j]$ 即得式 (14.14)：

$$e[i, j] = \begin{cases} q_{i-1} & \text{if } j = i - 1, \\ \displaystyle\min_{i \le r \le j} \{ e[i, r-1] + e[r+1, j] + w(i, j) \} & \text{if } i \le j. \end{cases}$$

為避免每次花 $\Theta(j - i)$ 重算 $w(i, j)$，另開表遞推 `w[i, j] = w[i, j - 1] + p[j] + q[j]`（每格 $\Theta(1)$）。為了容納空子樹 $d_0$（對應 `e[1, 0]`）與 $d_n$（對應 `e[n+1, n]`），表格維度開成 `e[1 : n+1, 0 : n]` 與 `w[1 : n+1, 0 : n]`（PDF p.535–537）：

```text
OPTIMAL-BST(p, q, n)
 1  let e[1 : n + 1, 0 : n], w[1 : n + 1, 0 : n], and root[1 : n, 1 : n] be new tables
 2  for i = 1 to n + 1
 3      e[i, i - 1] = q[i - 1];  w[i, i - 1] = q[i - 1]
 4  for l = 1 to n
 5      for i = 1 to n - l + 1
 6          j = i + l - 1
 7          e[i, j] = +infinity
 8          w[i, j] = w[i, j - 1] + p[j] + q[j]
 9          for r = i to j
10              t = e[i, r - 1] + e[r + 1, j] + w[i, j]
11              if t < e[i, j]
12                  e[i, j] = t;  root[i, j] = r
13  return e and root
```

結構與 `MATRIX-CHAIN-ORDER` 幾乎同型，同樣是三層迴圈 **$\Theta(n^3)$** 時間、$\Theta(n^2)$ 空間（另在 Exercise ★ 14.5-4 指出，利用 Knuth 單調性 `root[i, j-1] <= root[i, j] <= root[i+1, j]` 可把時間降到 **$\Theta(n^2)$**）。

**要記住的觀點**：子樹下沉一層導致成本增加「整棵子樹的機率總和 $w(i, j)$」，這一步優雅地把深度計算轉化為標準的區間 DP 轉移式。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 14 章末的 *Chapter Notes*（PDF p.549–550）梳理了動態規劃的歷史定位、分類框架與各項演算法的進階加速紀錄：

- **起源與命名**：**Richard Bellman** 於 1955 年開始系統化研究動態規劃、1957 年出版專書，為此領域奠定嚴謹數學基礎；「programming」一詞與線性規劃相同，皆指表格求解法。
- **Galil & Park 的 $t\text{D}/e\text{D}$ 分類法**：若表格大小為 $O(n^t)$、每格依賴 $O(n^e)$ 個其他表項，則稱為 $t\text{D}/e\text{D}$ 演算法——矩陣鏈乘與 Optimal BST 屬 **2D/1D**（$O(n^3)$），LCS 屬 **2D/0D**（$O(n^2)$）。
- **超越教科書基準的進階演算法**：
  - **矩陣鏈乘**：本章 `MATRIX-CHAIN-ORDER` 出自 Muraoka & Kuck；**Hu & Shing** 給出了驚人的 **$O(n \lg n)$** 演算法。
  - **LCS**：$O(mn)$ 為民間流傳演算法（folk algorithm）；針對 Knuth 提出的次平方疑問，**Masek & Paterson** 對有限字母表給出 $O(mn / \lg n)$，**Szymanski** 對無重複字元序列給出 $O((n+m)\lg(n+m))$。
  - **Optimal BST**：早期源於 Gilbert & Moore（1959）的變長二元編碼；本章演算法見於 Aho, Hopcroft & Ullman；**Knuth** 透過決策點單調性降為 $\Theta(n^2)$（當全部 $p_i = 0$ 時，Hu & Tucker 做到 $O(n^2)$、Knuth 更降到 $O(n \lg n)$）；若事先不知道頻率，**Splay Trees** 則可在不預載機率下於常數因子內逼近最優界線。
  - **影像縫合裁剪（Seam Carving）**：Problem 14-8 出自 Avidan & Shamir 的著名內容感知影像縮放技術。

> **原文引用（PDF p.549）**
> "Bellman [44] began the systematic study of dynamic programming in 1955, publishing a book about it in 1957. The word “programming,” both here and in linear programming, refers to using a tabular solution method."

> **原文引用（PDF p.549–550）**
> "Galil and Park [172] classify dynamic-programming algorithms according to the size of the table and the number of other table entries each entry depends on. They call a dynamic-programming algorithm tD/eD if its table size is O(nt) and each entry depends on O(ne) other entries. For example, the matrix-chain multiplication algorithm in Section 14.2 is 2D/1D, and the longest-common-subsequence algorithm in Section 14.4 is 2D/0D."

---

## 精選習題／思考題

- **Exercise 14.1-2 & 14.3-4**（PDF p.494, p.520）：分別構造反例，證明切鋼條的「最大單位長度密度 $p_i / i$ 貪心策略」與矩陣鏈乘的「最小當次 $p_{i-1}p_kp_j$ 貪心策略」皆可能失敗。（建立「為何需要 DP 而非貪心」的直覺。）
- **Exercise 14.4-5 & ★ 14.4-6**（PDF p.528–529）：分別以 $O(n^2)$ 與 $O(n \lg n)$ 求解**最長單調遞增子序列（LIS）**（原書提示維護各長度候選子序列的最小結尾元素）。
- **Exercise ★ 14.5-4**（PDF p.539）：利用 Knuth 不等式 `root[i, j-1] <= root[i, j] <= root[i+1, j]`，將 `OPTIMAL-BST` 從 $\Theta(n^3)$ 壓縮至 $\Theta(n^2)$。
- **Problem 14-5（Edit distance）**（PDF p.541–544）：定義六種字串編輯操作（Copy/Replace/Delete/Insert/Twiddle/Kill）求最小編輯距離，並將其對應至 DNA 序列比對（Sequence Alignment）。
- **Problem 14-6（Planning a company party）& Problem 14-8（Seam carving）**（PDF p.544–546）：分別代表**樹上 DP**（公司派對不可同時邀請上司與直屬下屬，對應最大權重獨立集）與**網格路徑 DP**（低干擾像素縫裁剪）。

---

## 我的整理：本章帶走的 5 句話

1. **DP 的本質是「子問題圖 DAG 上的記憶化求值」**：子問題重疊才需要 DP；Top-Down 是 DAG 上的 DFS，Bottom-Up 是 DAG 的反拓撲序。
2. **兩大要件缺一不可，且別把「獨立」與「重疊」混為一談**：最佳子結構靠剪貼法驗證，前提是同一拆解下的子問題不共享稀缺資源（故最長簡單路徑失效、無 DP 解）。
3. **設計 DP 先把狀態空間想封閉，複雜度直接看「狀態數 $\times$ 選擇數」**：切鋼條 1D/1D（$O(n^2)$）、LCS 2D/0D（$O(mn)$）、矩陣鏈乘與 Optimal BST 2D/1D（$O(n^3)$）。
4. **區間 DP 永遠按區間長度由短到長填表，且常需多存決策表**：當每格選擇數為 $\omega(1)$（如切點 $k$ 或根 $r$），記下 `s[i,j]` / `root[i,j]` 才能避免還原解時重複掃描。
5. **空間壓縮有明確代價**：像 LCS 用滾動列把空間從 $\Theta(mn)$ 降到 $O(\min(m, n))$ 時，只保留了求「最佳值」的資訊，失去了直接 $O(m+n)$ 回溯「最佳解」的能力。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.4 Divide-and-Conquer（遞迴與分治對照）](ch04-divide-and-conquer.md) + [Ch.12 Binary Search Trees（Optimal BST 前置）](ch12-binary-search-trees.md) → **本章 `Ch.14 Dynamic Programming`** → [Ch.15 Greedy Algorithms（最佳子結構 + 貪心選擇）](ch15-greedy-algorithms.md) + [Ch.16 Amortized Analysis（Memoized 聚合分析）](ch16-amortized-analysis.md) + [Ch.20 Elementary Graph Algorithms（DAG 拓撲序與 DFS）](ch20-elementary-graph-algorithms.md) + [Ch.23 All-Pairs Shortest Paths（Floyd-Warshall DP）](ch23-all-pairs-shortest-paths.md) + [Ch.34 NP-Completeness（無權最長簡單路徑）](ch34-np-completeness.md)
- **另一本書對應**：Thareja 無對應章節（Thareja 專注於 C 語言資料結構實作，未將動態規劃獨立成章，僅於附錄提及回溯法）。
- **本專案實作對應**：[28-dynamic-programming/README.md](../../28-dynamic-programming/README.md)（含 C 實作 `dp.c` 與 `test_dp.c`：切鋼條 Bottom-Up / Memoized 與切法還原、矩陣鏈乘 15,125 與括號還原、LCS 與回溯、一列空間編輯距離、0/1 背包與 $O(n \log n)$ LIS，另附 5 題 LeetCode 題解）
