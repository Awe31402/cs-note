# 第 9 章：Medians and Order Statistics（中位數與順序統計量）

> 對應原書 PDF p.312–338｜**完整版**

## 這章在幹嘛

在一個未排序的集合中找出第 $i$ 小的元素（特別是**中位數 median**），直覺做法是先用 Heapsort 或 Merge Sort 排序再取第 $i$ 格，耗時 $O(n \lg n)$。本章要打破這個直覺：即使完全待在**比較模型（comparison model）**裡、不對資料型別做任何額外假設，也能在**線性時間 $\Theta(n)$** 解決一般的選擇問題（selection problem）！

全章由淺入深分成三個層次，從極值到一般順序統計量、從隨機期望線性到最壞確定性線性：

1. **最小值與最大值（9.1）**：證出單找最小／最大必耗 $n - 1$ 次比較，並用「成對比較」把同時找最小與最大壓到至多 $3\lfloor n/2 \rfloor$ 次。
2. **期望線性時間 `RANDOMIZED-SELECT`（9.2）**：借用 Quicksort 的隨機分區但**只遞迴單側**，靠「中間一半（middle half）」與世代幾何衰減證出實務最快、期望 $\Theta(n)$ 的演算法。
3. **最壞線性時間 `SELECT`（9.3）**：以 5 元素分組、遞迴求「**中位數的中位數**」作 pivot，保證每輪至少淘汰 $3/10$ 元素，用 $T(n) \le T(n/5) + T(7n/10) + \Theta(n)$ 證明最壞情況仍為 $\Theta(n)$。

---

## 重點 1：順序統計量（Order Statistic）、中位數與 Selection 問題定義

一個 $n$ 元素集合的**第 $i$ 順序統計量（$i$th order statistic）**，就是集合中第 $i$ 小的元素：最小值是第 $1$ 順序統計量（$i = 1$），最大值是第 $n$ 順序統計量（$i = n$）。

**中位數（median）** 的精確索引取決於 $n$ 的奇偶性（PDF p.312）：
- $n$ 為奇數：唯一中位數在 $i = (n + 1)/2$。
- $n$ 為偶數：有兩個中位數——**下中位數（lower median）** 在 $i = n/2$，**上中位數（upper median）** 在 $i = n/2 + 1$。
- 合併寫法：無論奇偶，中位數位於 $i = \lfloor (n + 1)/2 \rfloor$ 與 $i = \lceil (n + 1)/2 \rceil$；CLRS 全書統一把 **lower median** 簡稱為「the median」。

> **原文引用（PDF p.312）**
> "The ith order statistic of a set of n elements is the ith smallest element. For example, the minimum of a set of elements is the first order statistic (i = 1), and the maximum is the nth order statistic (i = n). ... For simplicity in this text, however, we consistently use the phrase “the median” to refer to the lower median."

**Selection Problem 形式化定義**（PDF p.312）：
- **Input**：含 $n$ 個**相異數值（distinct numbers）** 的集合 $A$ 與整數 $i$（$1 \le i \le n$）。
- **Output**：元素 $x \in A$，恰好大於 $A$ 中另外 $i - 1$ 個元素。

（原書腳註 1 註明 PDF p.338：相異假設只是為了分析方便；實務若存在重複值，只需將每個 $A[i]$ 概念上轉成有序對 $(A[i], i)$ 並依字典序破平手即可，演算法幾乎無痛延伸。）

**要記住的觀點**：先排序再索引雖然只要 $O(n \lg n)$，但它做了過多不必要的工作——找第 $i$ 小並不需要知道另外 $n - 1$ 個元素彼此的相對順序。

---

## 重點 2：尋找最小／最大值與 $n - 1$ 次比較的錦標賽下界

掃描陣列 `A[1 : n]` 一次並維護目前所見最小值 `min`，顯然只需 **$n - 1$ 次比較**（PDF p.313）：

```text
MINIMUM(A, n)
1  min = A[1]
2  for i = 2 to n
3      if min > A[i]
4          min = A[i]
5  return min
```

找最大值同樣是 $n - 1$ 次比較。那還能更少嗎？不行——CLRS 給出一個極直觀的**錦標賽（tournament）下界證明**：
- 把任意找最小值的比較演算法視為一場淘汰賽，每次比較就是一場比賽，較小者勝、較大者敗。
- 最終只有唯一的冠軍（最小值）可以一場不敗；其餘 **$n - 1$ 個元素每人都至少必須輸過 1 場比賽**，否則無法確定它不是最小值。
- 每場比賽（比較）最多讓 1 個元素落敗，因此至少需要 **$n - 1$ 次比較**。

> **原文引用（PDF p.313）**
> "Think of any algorithm that determines the minimum as a tournament among the elements. Each comparison is a match in the tournament in which the smaller of the two elements wins. Since every element except the winner must lose at least one match, we can conclude that n – 1 comparisons are necessary to determine the minimum."

**要記住的觀點**：找單一極值的精確比較次數上下界完全吻合（皆為 $n - 1$），線性掃描在比較次數上已經是絕對最優。

---

## 重點 3：同時找最小與最大值——成對比較將常數壓到 $3\lfloor n/2 \rfloor$

若應用需要**同時找出最小值與最大值**（原書舉例：繪圖程式須先找出 $(x, y)$ 座標各自的最小與最大，才能縮放資料至顯示幕，PDF p.314）：
- **直覺做法**：獨立跑一次 `MINIMUM` 與一次 `MAXIMUM`，共 $2n - 2 = \Theta(n)$ 次比較。
- **改良做法（成對處理）**：漸近階數已是最佳，但可以把領先常數從 $2$ 砍到 $1.5$！不要拿單一元素分別跟目前的 `min` 與 `max` 比較（每元素 2 次），而是**每次取出 2 個輸入元素先互比 1 次**，再把較小者跟目前 `min` 比、較大者跟目前 `max` 比——**每處理 2 個元素只需 3 次比較**。

> **原文引用（PDF p.314）**
> "Compare pairs of elements from the input first with each other, and then compare the smaller with the current minimum and the larger to the current maximum, at a cost of 3 comparisons for every 2 elements."

**初始化細節與精確比較次數**（PDF p.314）：
- **$n$ 為奇數**：將 `min` 與 `max` 皆初始化為第 1 個元素（$0$ 次比較），剩餘 $n - 1$ 個元素兩兩成對，共 $3(n - 1)/2 = 3\lfloor n/2 \rfloor$ 次。
- **$n$ 為偶數**：先比較前 2 個元素決定初始 `min` 與 `max`（$1$ 次比較），剩餘 $n - 2$ 個元素成對處理，共 $1 + 3(n - 2)/2 = 3n/2 - 2$ 次。
- 合併上界：無論奇偶，總比較次數皆**至多 $3\lfloor n/2 \rfloor$**（且由 Exercise ★ 9.1-4 可證，下界正是 $\lceil 3n/2 \rceil - 2$，對奇偶皆嚴格吻合！）。

**要記住的觀點**：一次「輸入元素間的內部比較」產生的大小關係能同時幫 `min` 與 `max` 各省半次比較，是減少比較常數的經典手法。

---

## 重點 4：`RANDOMIZED-SELECT`——只遞迴單側的隨機選擇演算法

進入一般選擇問題（任意 $i$）。`RANDOMIZED-SELECT` 模仿第 7 章的 `RANDOMIZED-QUICKSORT`，使用相同的 `RANDOMIZED-PARTITION` 把子陣列 `A[p : r]` 切成低區 `A[p : q - 1]`（$\le A[q]$）與高區 `A[q + 1 : r]`（$> A[q]$），關鍵差異在於：**Quicksort 遞迴兩側，`RANDOMIZED-SELECT` 每次只遞迴包含答案的那一側**（PDF p.315–317）。

> **原文引用（PDF p.315）**
> "Like quicksort it partitions the input array recursively. But unlike quicksort, which recursively processes both sides of the partition, RANDOMIZED-SELECT works on only one side of the partition. This difference shows up in the analysis: whereas quicksort has an expected running time of Θ(n lg n), the expected running time of RANDOMIZED-SELECT is Θ(n), assuming that the elements are distinct."

偽代碼骨架（PDF p.316）：

```text
RANDOMIZED-SELECT(A, p, r, i)
1  if p == r
2      return A[p]                // 1 <= i <= r - p + 1 且 p == r 意味著 i = 1
3  q = RANDOMIZED-PARTITION(A, p, r)
4  k = q - p + 1                  // 低區元素數 + pivot 本身
5  if i == k
6      return A[q]                // pivot 剛好就是第 i 小
7  elseif i < k
8      return RANDOMIZED-SELECT(A, p, q - 1, i)
9  else return RANDOMIZED-SELECT(A, q + 1, r, i - k)
```

三個容易忽略的細節：
1. **往右遞迴時名次要平移為 `i - k`**：因為低區加上 pivot 已經確定有 `k = q - p + 1` 個元素比目標小，目標在高區 `A[q + 1 : r]` 中就是第 $i - k$ 小。
2. **不會遞迴到空陣列**：雖然形式上可能出現 `p > q - 1` 或 `q + 1 > r`，但條件 `1 <= i <= r - p + 1` 保證進 `i < k` 時 $k \ge 2$、進 `i > k` 時 $k < r - p + 1$，永不觸發長度 0 的呼叫（Exercise 9.2-1）。
3. **重複元素依然正確**：雖然期望時間分析假設相異元素，但演算法本身遇到相等元素時仍回傳正確結果（PDF p.316）。

**最壞情況仍是 $\Theta(n^2)$**（PDF p.317–318）：即使找最小值，也可能極度倒楣每次都挑到剩餘最大元素當 pivot，每輪只淘汰 1 個元素，遞迴式退化為 $T(n) = T(n - 1) + \Theta(n) = \Theta(n^2)$。但因為隨機挑 pivot，**沒有任何特定輸入會必然觸發最壞行為**：

> **原文引用（PDF p.318）**
> "We'll see that the algorithm has a linear expected running time, however, and because it is randomized, no particular input elicits the worst-case behavior."

**要記住的觀點**：分治法從「兩側都遞迴」變成「只遞迴單側」，讓每層工作量從守恆的 $\Theta(n)$（共 $\lg n$ 層）變成等比遞減，直接把期望時間從 $\Theta(n \lg n)$ 降到 $\Theta(n)$。

---

## 重點 5：期望線性時間的直覺與 Lemma 9.1（Middle Half 與 Helpful 分區）

CLRS 第 4 版對 `RANDOMIZED-SELECT` 採用了一套極具直覺的新分析（比舊版條件期望展開乾淨許多，PDF p.318–320）：

- **直覺版**：如果每次隨機挑的 pivot 都恰好落在排序後的**中間一半（middle half，第 2 與第 3 四分位之間）**，那麼無論目標往左還是往右，至少都會淘汰掉最外端那 1/4 的元素，剩餘不超過 $3n/4$ 個。遞迴式 $T(n) = T(3n/4) + \Theta(n)$ 由 Master Theorem Case 3 直接解得 $\Theta(n)$。
- **引入機率**：事實上每次分區未必都這麼幸運，但隨機 pivot 落入中間一半的機率至少是 $1/2$。這就像丟硬幣（**Bernoulli trial**），依幾何分布（geometric distribution）**平均只要 2 次分區就會迎來一次「夠好」的分區**，總成本頂多翻倍，仍是 $\Theta(n)$！

為了嚴謹化，CLRS 定義隨機變數 $A^{(j)}$ 為第 $j$ 次分區後**仍在場上（in play）** 的元素集合（$A^{(0)} = A$，且 $|A^{(0)}| > |A^{(1)}| > \dots$ 嚴格遞減），並定義第 $j$ 次分區為 **helpful**，若且唯若：

$$|A^{(j)}| \le \frac{3}{4}|A^{(j-1)}|$$

**Lemma 9.1（Helpful 機率下界）**：一次分區為 helpful 的機率**至少為 $1/2$**（PDF p.319–320）。

> **原文引用（PDF p.319）**
> "Let's more precisely define the middle half of an n-element subarray as all but the smallest ⌈n/4⌉ – 1 and greatest ⌈n/4⌉ – 1 elements (that is, all but the first ⌈n/4⌉ – 1 and last ⌈n/4⌉ – 1 elements if the subarray were sorted)."

**證明最關鍵的兩步**：
1. **落入 middle half 必為 helpful**：若 pivot 落在 middle half，不論最後淘汰左半加 pivot 或右半加 pivot，被淘汰的元素數至少為 $(\lceil n/4 \rceil - 1) + 1 = \lceil n/4 \rceil$，故剩餘元素數至多 $n - \lceil n/4 \rceil = \lfloor 3n/4 \rfloor \le 3n/4$。
2. **算反面機率的上界**：不在 middle half 的元素共有 $2(\lceil n/4 \rceil - 1)$ 個。因為對所有正整數都有 $\lceil n/4 \rceil - 1 < n/4$，所以未命中的機率嚴格小於 $2(n/4)/n = 1/2$，反推命中機率 $> 1/2$（亦即 $\ge 1/2$）。

**要記住的觀點**：不必追求每次都切到正中位數，只要 pivot 落在「中間一半」就能把規模打七五折，而這件事每次有至少 50% 的成功率。

---

## 重點 6：Theorem 9.2——世代拆解、幾何分布與期望 $\Theta(n)$ 證明

有了 Lemma 9.1，CLRS 透過「**世代（generations）**」把隨機次數的分區整理成一串收斂的等比級數（PDF p.320–323）：

![RANDOMIZED-SELECT 的期望線性時間直覺：Middle Half 與世代衰減（Theorem 9.2）](images/ch09-randomized-select-generations.png)

**Theorem 9.2 證明核心思路**（PDF p.320–323）：
1. **標記 helpful 索引**：令 $\langle h_0, h_1, \dots, h_m \rangle$ 為所有 helpful 分區的編號（視第 0 次虛擬分區為 helpful，故 $h_0 = 0$），並記 $n_k = |A^{(h_k)}|$。每經歷一次 helpful 分區，集合規模至少乘上 $3/4$，遞推可得：
   $$n_k \le \left(\frac{3}{4}\right)^k n_0 \quad (k = 0, 1, \dots, m)$$
   因此 helpful 次數 $m$ 至多 $\lceil \log_{4/3} n \rceil$。
2. **切成 $m$ 個世代**：第 $k$ 個世代包含從 $A^{(h_k)}$ 開始、直到下一次 helpful 分區前的所有集合，總數記為隨機變數 $X_k = h_{k+1} - h_k$。同一世代中所有集合的大小都不超過世代起點 $n_k \le (3/4)^k n_0$。
3. **套用幾何分布期望值**：每次分區為 helpful 的機率 $\ge 1/2$（實際上甚至更高，因即使 pivot 不在 middle half，目標也可能剛好落在較小側），故等待下一次 helpful 所需的分區次數滿足 **$E[X_k] \le 2$**（對所有 $k = 0, \dots, m - 1$）。
4. **加總所有比較次數**：對 $A^{(j-1)}$ 做分區耗費 $|A^{(j-1)}| - 1 < |A^{(j-1)}|$ 次比較。利用期望線性性質與等比級數收斂：
   $$E[\text{總比較次數}] < \sum_{k=0}^{m-1} E[X_k]\left(\frac{3}{4}\right)^k n_0 \le 2 n_0 \sum_{k=0}^{\infty} \left(\frac{3}{4}\right)^k = 2 n_0 \cdot \frac{1}{1 - 3/4} = 8 n_0 = O(n)$$
5. **補齊下界**：第一次呼叫 `RANDOMIZED-PARTITION` 必掃過全部 $n$ 個元素，故下界為 $\Omega(n)$，合併得 **$\Theta(n)$**。

> **原文引用（PDF p.323）**
> "Since n0 is the size of the original array A, we conclude that the expected number of comparisons, and thus the expected running time, for RANDOMIZED-SELECT is O(n). All n elements are examined in the first call of RANDOMIZED-PARTITION, giving a lower bound of Ω(n). Hence the expected running time is Θ(n)."

**要記住的觀點**：把不規則的隨機分區按「每次縮減至 $\le 3/4$」劃成世代後，每個世代平均只停留 $\le 2$ 步，幾何級數 $1 + \frac{3}{4} + (\frac{3}{4})^2 + \dots = 4$ 讓總工作量鎖死在 $8n$ 以內。

---

## 重點 7：`SELECT`——最壞情況線性時間與 4th ed. 模 5 預處理

`RANDOMIZED-SELECT` 雖在實務中極快，最壞情況仍會退化到 $\Theta(n^2)$。第 9.3 節介紹著名的確定性演算法 **`SELECT`**：實務常數過大、主要具理論價值，卻能保證**最壞情況也是 $\Theta(n)$**（PDF p.324–327）。

核心巧思只有一句話：**不要隨機賭 pivot，而是遞迴呼叫 `SELECT` 自己去找出一個「可證明夠好的 pivot」**，再用改良版 `PARTITION-AROUND(A, p, r, x)` 以指定值 $x$ 做分區：

> **原文引用（PDF p.324）**
> "Unlike RANDOMIZED-SELECT, however, SELECT guarantees a good split by choosing a provably good pivot when partitioning the array. The cleverness in the algorithm is that it finds the pivot recursively. Thus, there are two invocations of SELECT: one to find a good pivot, and a second to recursively find the desired order statistic."

CLRS 第 4 版對 `SELECT` 做了一個極優雅的簡化（與舊版處理「最後一組不足 5 個元素」的做法不同）：開頭先用一個最多跑 4 次的 `while` 迴圈反覆剝除最小值，**保證進入主體時長度 `r - p + 1` 剛好是 5 的倍數**，徹底消滅繁瑣的邊界條件與下界加減常數！同時用跨距 $g$ 原地排序每組 5 個元素，讓所有組中位數**直接連續排在正中央的五分之一區間 `A[p + 2g : p + 3g - 1]`**，無須額外配置陣列（PDF p.325–327）：

```text
SELECT(A, p, r, i)
 1  while (r - p + 1) mod 5 != 0        // 最多執行 0~4 次，確保長度被 5 整除
 2      for j = p + 1 to r              // 把最小值交換至 A[p]
 3          if A[p] > A[j]
 4              exchange A[p] with A[j]
 5      if i == 1                       // 若正好要找最小值直接回傳
 6          return A[p]
 7      p = p + 1;  i = i - 1           // 否則剝除最小值，在剩餘區間找第 i-1 小
 8  g = (r - p + 1) / 5                 // 5 元素群組數
 9  for j = p to p + g - 1              // 以跨距 g 原地排序每組 5 個元素（如插入排序）
10      sort <A[j], A[j+g], A[j+2g], A[j+3g], A[j+4g]> in place
11  // 所有組中位數此刻整齊落在 A[p + 2g : p + 3g - 1]
12  x = SELECT(A, p + 2g, p + 3g - 1, ceil(g / 2))   // 遞迴求「中位數的中位數」
13  q = PARTITION-AROUND(A, p, r, x)
14  k = q - p + 1
15  if i == k
16      return A[q]
17  elseif i < k
18      return SELECT(A, p, q - 1, i)
19  else
20      return SELECT(A, q + 1, r, i - k)
```

（附註：當 $n \le 4$ 時，`while` 迴圈必定在剝到 $i = 1$ 時直接回傳，自然充當遞迴基底！）

**要記住的觀點**：第 4 版的 `SELECT` 用「開頭剝除至 5 的倍數」和「跨距 $g$ 原地分組」兩個技巧，把中位數聚集在連續子陣列，讓演算法既原地又大幅簡化遞迴式證明。

---

## 重點 8：Theorem 9.3——為何 $T(n) \le T(n/5) + T(7n/10) + \Theta(n)$ 收斂到 $\Theta(n)$？

`SELECT` 有**兩次遞迴呼叫**：第 1 次找 pivot $x$，規模為 $g \le n/5$；第 2 次在分區後的低區或高區繼續找目標，規模究竟最多剩多少？這就是整章最精妙的幾何計數（PDF p.327–330）：

![SELECT 最壞線性時間核心：5 元素分組與「中位數的中位數」（Fig. 9.3）](images/ch09-select-median-of-medians.png)

**雙向淘汰計數（Theorem 9.3 關鍵一步）**：
- 把 $g$ 組已排序的 5 元素群組排成 $g$ 條直欄（由下而上遞增），將中位數小於 $x$ 的欄概念上放左邊、大於 $x$ 的欄放右邊（同側各欄彼此不需排序）。
- **黃區（確定 $\ge x$，必不進入低區）**：包含 $x$ 與右方所有較大中位數共 $\lfloor g/2 \rfloor + 1$ 個中位數；每個中位數正上方都還有 2 個更大的元素，總計至少 $3(\lfloor g/2 \rfloor + 1) \ge 3g/2$ 個元素。
- **藍區（確定 $\le x$，必不進入高區）**：包含 $x$ 與左方所有較小中位數共 $\lceil g/2 \rceil$ 個中位數；每個中位數正下方都還有 2 個更小的元素，總計至少 $3\lceil g/2 \rceil \ge 3g/2$ 個元素。
- **低區與高區的規模上界**：扣除必被排除的那一區，任一側最多只剩 $5g - 3g/2 = 7g/2 \le 7n/10$ 個元素！

> **原文引用（PDF p.329）**
> "But since the low side of the partition excludes the elements in the yellow region, and there are a total of 5g elements, we know that the low side of the partition can contain at most 5g – 3g/2 = 7g/2 ≤ 7n/10 elements. Likewise, the high side of the partition excludes the elements in the blue region, and a similar calculation shows that it also contains at most 7n/10 elements."

**遞迴式與取代法（Substitution Method）收斂證明**（PDF p.329–330）：
- 非遞迴成本：`while` 迴圈 $O(1) \cdot \Theta(n) = O(n)$、排序 $g$ 個 5 元素群組 $\Theta(n)$、`PARTITION-AROUND` 花 $\Theta(n)$，合計 $\Theta(n)$。
- 遞迴式（9.1）：對 $n \ge 5$，
  $$T(n) \le T(n/5) + T(7n/10) + \Theta(n)$$
  （因定義 $T(n)$ 為規模 $\le n$ 的最壞時間，故 $T(n)$ 單調遞增。）
- **取代法核心這一步**：猜測 $T(n) \le cn$（挑選夠大常數 $c > 0$ 使 $n \le 4$ 的基底亦成立），代入得：
  $$T(n) \le c\!\left(\frac{n}{5}\right) + c\!\left(\frac{7n}{10}\right) + \Theta(n) = \frac{9}{10}cn + \Theta(n) = cn - \frac{cn}{10} + \Theta(n) \le cn$$
  只要取 $c$ 夠大讓 $cn/10$ 壓過 $\Theta(n)$ 隱藏的上界常數即可！（原書腳註 2 亦提到可用第 4.7 節的 Akra-Bazzi 方法解此遞迴式。）再配 5 元素分組排序本身即花 $\Theta(n)$，證得 **$T(n) = \Theta(n)$**。

**要記住的觀點**：最壞線性時間能否成立，全看兩個子問題比例之和是否**嚴格小於 $1$**——$1/5 + 7/10 = 9/10 < 1$ 留下的那 $1/10$ 餘裕，正是讓遞迴樹總和等比收斂成 $\Theta(n)$ 的生命線。

---

## 重點 9：比較模型下的驚奇對比——為何選擇能突破 $\Omega(n \lg n)$？

第 8 章剛證完比較排序在比較模型中就連平均也需要 $\Omega(n \lg n)$，而且第 8 章的線性排序（Counting / Radix / Bucket Sort）全部都對輸入資料型態做了額外假設。那為什麼本章的選擇演算法卻能在**純比較模型**下做到 $\Theta(n)$？

> **原文引用（PDF p.330）**
> "In contrast, the linear-time selection algorithms in this chapter do not require any assumptions about the input's type, only that the elements are distinct and can be pairwise compared according to a linear order. The algorithms in this chapter are not subject to the Ω(n lg n) lower bound, because they manage to solve the selection problem without sorting all the elements. Thus, solving the selection problem by sorting and indexing, as presented in the introduction to this chapter, is asymptotically inefficient in the comparison model."

本章四個核心演算法總比較：

| 演算法（Algorithm） | 解決問題 | 期望時間 | 最壞時間 | 特性與定位 |
|---|---|---|---|---|
| `MINIMUM` / `MAXIMUM` | $i = 1$ 或 $i = n$ | $\Theta(n)$ | $\Theta(n)$（精確 $n - 1$ 次比較） | 比較次數已達下界 |
| 成對 Min-Max | 同時求 $i = 1$ 與 $n$ | $\Theta(n)$ | $\Theta(n)$（$\le 3\lfloor n/2 \rfloor$ 次比較） | 降領先常數 $2 \to 1.5$ |
| `RANDOMIZED-SELECT` | 任意第 $i$ 小 | $\Theta(n)$ | $\Theta(n^2)$ | **實務首選**，無壞輸入 |
| `SELECT`（5 元素分組） | 任意第 $i$ 小 | $\Theta(n)$ | **$\Theta(n)$** | 理論里程碑，常數較大 |

**要記住的觀點**：線性時間選擇並未違反比較排序下界，而是**繞過了全排序**；只要不需要輸出所有元素的完整次序，純比較模型也能做到 $\Theta(n)$。

---

## 重點 10：群組大小的臨界點、`SELECT3` 與 Quicksort 最壞降階

為什麼 `SELECT` 選「**每組 5 個**」而不是更小的 3 個？Exercise 9.3-1 與 Problem 9-6（PDF p.330, 336–338）把這個設計選擇徹底講透：

- **任何 $> 3$ 的奇數常數（如 5、7）都維持 $\Theta(n)$**：以 7 元素一組為例，遞迴找 pivot 規模 $n/7$，單側保證淘汰 $4(g/2) = 2g = 2n/7$，剩餘 $\le 5n/7$，比例和 $1/7 + 5/7 = 6/7 < 1$，仍是線性時間。
- **每組 3 個會撞到臨界線 $1$**：若每組 3 個，找 pivot 規模 $n/3$，單側保證淘汰 $2(g/2) = g = n/3$，剩餘 $\le 2n/3$，遞迴式變 $T(n) \le T(n/3) + T(2n/3) + \Theta(n)$——**$1/3 + 2/3 = 1$ 失去餘裕**，上界退化為 $O(n \lg n)$！
- **Problem 9-6 的反轉：`SELECT3` 用「兩層 3 元素分組」救回 $O(n)$**：將長度先剝至 9 的倍數，先分成 $g = n/3$ 組 3 元素排序取中位數（落在中央 $1/3$），**再把這 $g$ 個中位數分成 $g' = g/3$ 組 3 元素再取一次中位數**（落在中央 $1/9$），最後才遞迴求 pivot $x$。兩層偏序疊加後，兩子問題比例之和重新壓回 $< 1$，再度達成最壞 $O(n)$！
- **反哺 Quicksort（Exercise 9.3-3）**：若在 Quicksort 每次分區前先用最壞線性的 `SELECT` 找出精確中位數當 pivot，就能把確定性 Quicksort 的最壞時間從 $\Theta(n^2)$ 壓成 **$O(n \lg n)$**（實務上因 `SELECT` 常數大仍不如隨機 Quicksort）。

**要記住的觀點**：每組 5 個是單層「中位數的中位數」能達成最壞線性時間的**最小奇數群組大小**；如果堅持 3 元素分組，就得疊兩層（`SELECT3`）才能把遞迴比例和壓到 1 以下。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 9 章末的 *Chapter Notes*（PDF p.336–338）梳理了線性選擇的經典文獻與尚未完全閉合的比較次數上下界：

- **兩大演算法起源**：
  - 最壞線性時間中位數演算法（`SELECT`）由 **Blum, Floyd, Pratt, Rivest, Tarjan** 共同提出。
  - 快速隨機選擇（`RANDOMIZED-SELECT`）源自 **Hoare**。
  - **Floyd 與 Rivest** 提出改進版隨機選擇，透過從小樣本中遞迴挑出元素作為 pivot 來分區。
  - Problem 9-6 的 `SELECT3` 構想啟發自 **Chen 與 Dumitrescu** 的論文。
- **尋找中位數的精確比較次數至今仍是開放問題**：
  - 下界：**Bent 與 John** 證出 $2n$ 次比較；**Dor 與 Zwick** 微幅推進至 $(2 + \epsilon)n$（$\epsilon > 0$ 為小常數）。
  - 上界：**Schönhage, Paterson 與 Pippenger** 給出 $3n$ 次比較；**Dor 與 Zwick** 壓低到略小於 $2.95n$。

> **原文引用（PDF p.336–337）**
> "The worst-case linear-time median-finding algorithm was devised by Blum, Floyd, Pratt, Rivest, and Tarjan [62]. The fast randomized version is due to Hoare [218]. Floyd and Rivest [147] have developed an improved randomized version that partitions around an element recursively selected from a small sample of the elements."

> **原文引用（PDF p.338）**
> "It is still unknown exactly how many comparisons are needed to determine the median. Bent and John [48] gave a lower bound of 2n comparisons for median finding, and Schönhage, Paterson, and Pippenger [397] gave an upper bound of 3n."

---

## 精選習題／思考題

- **Exercise 9.1-1**（PDF p.315）：證明找出 $n$ 個元素的**第二小元素**最壞只需 $n + \lceil \lg n \rceil - 2$ 次比較（提示：記錄錦標賽中直接輸給最小值的那 $\lceil \lg n \rceil$ 個候選者）。
- **Exercise ★ 9.1-4**（PDF p.315）：證明同時找最小與最大值的比較次數下界為 $\lceil 3n/2 \rceil - 2$（利用「仍可能是最大／最小」候選集合狀態轉移的對手論證）。
- **Exercise 9.3-7 & 9.3-10**（PDF p.331–332）：9.3-7 證明使所有油井到東西向主油管總垂直距離最短的位置正是 $y$ 座標的中位數（$O(n)$ 求解）；9.3-10 在兩個長度各為 $n$ 的已排序陣列中，用 **$O(\lg n)$** 找出全部 $2n$ 個元素的中位數。
- **Problem 9-3（Weighted median）**（PDF p.333–334）：定義帶權重中位數，要求用 `SELECT` 在最壞 $\Theta(n)$ 求出，並證明它是 1D 郵局選址問題與 2D 曼哈頓距離郵局選址問題的最佳解。
- **Problem 9-5（Alternative analysis of randomized selection）**（PDF p.335–336）：改用第 7 章 `RANDOMIZED-QUICKSORT` 的**指示隨機變數（indicator random variables）** $X_{ijk}$ 重新分析 `RANDOMIZED-SELECT`，直接算出 $E[X_i] \le 4n$（比正文世代法常數 $8n$ 更緊！）。

---

## 我的整理：本章帶走的 5 句話

1. **找第 $i$ 小不需要先全排序**：在純比較模型下，排序必花 $\Omega(n \lg n)$，但選擇問題只要 $\Theta(n)$——因為它不求所有元素的完整相對順序。
2. **同時找最小與最大靠「成對比較」省常數**：每 2 個元素先內部比 1 次，再各自挑戰 `min` 與 `max`，把比較次數從 $2n - 2$ 降到至多 $3\lfloor n/2 \rfloor$。
3. **實務選 `RANDOMIZED-SELECT`**：結構與 Quicksort 同源但**只遞迴單側**；隨機 pivot 有 $\ge 1/2$ 機率把問題縮到 $\le 3/4$，世代等比收斂給出極快的期望 $\Theta(n)$。
4. **理論最壞線性靠 `SELECT`（中位數的中位數）**：每 5 個一組取中位數再遞迴求 pivot，雙向保證淘汰 $\ge 3/10$ 元素，核心是不等式 $1/5 + 7/10 = 9/10 < 1$。
5. **兩個遞迴分支的比例和 $< 1$ 才是線性的本質**：3 元素一組會卡在 $1/3 + 2/3 = 1$ 退化成 $O(n \lg n)$，必須 5 個以上（或兩層 3 元素分組 `SELECT3`）才能守住最壞 $\Theta(n)$。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.4 Divide-and-Conquer（取代法 / Master Theorem）](ch04-divide-and-conquer.md) + [Ch.5 Probabilistic Analysis](ch05-probabilistic-analysis.md) + [Ch.7 Quicksort（`PARTITION` / `RANDOMIZED-PARTITION`）](ch07-quicksort.md) + [Ch.8 Sorting in Linear Time（比較排序 $\Omega(n \lg n)$ 下界）](ch08-sorting-in-linear-time.md) → **本章 `Ch.9 Medians and Order Statistics`** → [Ch.17 Augmenting Data Structures（動態順序統計樹 Order-Statistic Tree）](ch17-augmenting-data-structures.md)
- **另一本書對應**：Thareja 無對應章節（僅於 [Thareja 第 12 章 Heaps](../thareja/ch12-heaps.md) 應用中簡短提及 selection）。
- **本專案實作對應**：本專案未實作。
