# 第 8 章：Sorting in Linear Time（線性時間排序）

> 對應原書 PDF p.284–311｜**完整版**

## 這章在幹嘛

前面幾章看過的 Merge Sort、Heapsort（最壞 $O(n \lg n)$）與 Quicksort（平均 $O(n \lg n)$）全都卡在 $n \lg n$ 這道天花板。這章回答兩個核心問題：**「只靠兩兩比較，排序究竟有沒有可能比 $O(n \lg n)$ 更快？」**以及**「如果對輸入資料多做一點假設，我們要怎麼打破這個下界、達成線性時間排序？」**

整章的推進分成「先立下界、再找破口」四個部分：

1. **比較排序下界（8.1）**：建立**決策樹模型（decision-tree model）**，證明任何比較排序最壞情況至少需要 $\Omega(n \lg n)$ 次比較（Theorem 8.1），宣告 Merge Sort 與 Heapsort 已達漸近最優（Corollary 8.2）
2. **計數排序 Counting Sort（8.2）**：假設輸入為 $0 \dots k$ 的整數，用元素值直接當索引計數與前綴累加，在 $\Theta(k + n)$ 時間內完成**穩定**排序
3. **基數排序 Radix Sort（8.3）**：以穩定排序為引擎、反直覺地從**最低位（LSD）**逐位排到最高位；透過 Lemma 8.3 與 Lemma 8.4 分析位元切分策略與實務快取取捨
4. **桶排序 Bucket Sort（8.4）**：假設輸入獨立均勻分布於 $[0, 1)$，切分 $n$ 個桶各自做插入排序，用二項分布與期望平方證明平均時間為 $\Theta(n)$

---

## 重點 1：什麼是比較排序？為什麼所有前面學的排序都歸這一類？

Insertion Sort、Merge Sort、Heapsort 與 Quicksort 雖然技巧各異，但它們共用同一個根本限制——**只靠兩兩元素比大小**來決定最終次序（PDF p.284–285）：

> **原文引用（PDF p.284）**
> "These algorithms share an interesting property: the sorted order they determine is based only on comparisons between the input elements. We call such sorting algorithms comparison sorts. All the sorting algorithms introduced thus far are comparison sorts."

在 **comparison sort（比較排序）** 模型中，演算法對輸入序列 $\langle a_1, a_2, \dots, a_n \rangle$ 只能對任意兩元素做 $a_i < a_j$、$a_i \le a_j$、$a_i = a_j$、$a_i \ge a_j$ 或 $a_i > a_j$ 測試，**不允許偷看元素本身的數值或透過其他運算獲取次序資訊**。

為了簡化下界證明，作者做兩個不失一般性（without loss of generality）的化簡（PDF p.285）：
- **假設所有輸入元素互異**：針對「互異元素」成立的下界，必然也適用於「可能重複」的一般輸入。
- **統一只看 $a_i \le a_j$**：既然元素互異，測相等（$a_i = a_j$）沒有資訊量，其餘四種不等號給出的相對次序資訊完全等價。

**要記住的觀點**：$\Omega(n \lg n)$ 並不是「所有排序問題」的絕對物理極限，而是「**只准做兩兩比較**」這個資訊擷取模型的極限。

---

## 重點 2：決策樹模型（Decision-Tree Model）——把演算法抽象成二元樹

為了對「所有可能的比較排序演算法」一網打盡，CLRS 引入 **decision tree（決策樹）**（PDF p.285–286）：給定輸入長度 $n$，把某比較排序所有控制流程與資料搬移通通忽略，只保留「比較分支」，畫成一棵**滿二元樹（full binary tree，每個節點不是葉子就是恰有左右兩子）**：

- **內部節點 `i:j`**：代表比較原始位置上的 $a_i \le a_j$；成立走**左子樹**，不成立（$a_i > a_j$）走**右子樹**。
- **葉節點 $\langle \pi(1), \pi(2), \dots, \pi(n) \rangle$**：代表演算法走到這裡時，已確定最終有序排列為 $a_{\pi(1)} \le a_{\pi(2)} \le \dots \le a_{\pi(n)}$。
- **執行軌跡與最壞時間**：任意一次執行對應一條從根到葉的簡單路徑；**最長根到葉路徑的長度（即樹高 $h$）**，就是該演算法在長度 $n$ 上的**最壞情況比較次數**。

![決策樹模型（Fig. 8.1）與比較排序 Ω(n lg n) 下界證明結構](images/ch08-decision-tree.png)

要成為一個**正確**的排序演算法，它必須能應付輸入的所有 $n!$ 種排列，且每種排列都必須對應到至少一片實際走得到的**可達葉節點（reachable leaf）**：

> **原文引用（PDF p.286）**
> "Because any correct sorting algorithm must be able to produce each permutation of its input, each of the n! permutations on n elements must appear as at least one of the leaves of the decision tree for a comparison sort to be correct."

**要記住的觀點**：決策樹把「演算法要跑幾步」轉譯成純粹的「樹高幾何問題」——葉子夠多，樹就不可能太矮。

---

## 重點 3：Theorem 8.1 與 Corollary 8.2——比較排序 $\Omega(n \lg n)$ 下界證明

有了決策樹模型，整個下界證明只需要三行不等式（PDF p.287）：

> **原文引用（PDF p.287）**
> "Any comparison sort algorithm requires Ω(n lg n) comparisons in the worst case."

**證明最關鍵的那一步（資訊論計數）**：
設樹高為 $h$、可達葉節點數為 $l$：
1. **正確性下限**：$n$ 個互異元素有 $n!$ 種排列，每種都必須至少出現為一片葉子 $\Rightarrow n! \le l$。
2. **二元樹幾何上限**：高度為 $h$ 的二元樹，最多只能長出 $2^h$ 片葉子 $\Rightarrow l \le 2^h$。
3. **合併並取對數**：由 $n! \le l \le 2^h$ 兩邊取單調遞增的 $\lg$，套用第 3 章 Stirling 近似結果（式 3.28）：

$$h \ge \lg(n!) = \Omega(n \lg n)$$

（白話直覺：每次二元比較最多只提供 **1 bit** 的資訊，把候選排列數砍半；要從 $n!$ 種可能中辨認出唯一正確排列，至少需要 $\lg(n!) = \Omega(n \lg n)$ bits。）

由此立刻得到 **Corollary 8.2（PDF p.287）**：

> **原文引用（PDF p.287）**
> "Heapsort and merge sort are asymptotically optimal comparison sorts."

因為 Heapsort 與 Merge Sort 的最壞時間上界 $O(n \lg n)$ 剛好咬死 Theorem 8.1 的下界 $\Omega(n \lg n)$，任何比較排序都不可能在漸近意義上更快（頂多改善常數因子）。此外，章末 **Problem 8-1**（PDF p.301–302）進一步延伸：即使改看**平均情況**，甚至允許**隨機化比較排序**（如 Randomized Quicksort），期望比較次數依然逃不出 $\Omega(n \lg n)$。

**要記住的觀點**：想做到 $o(n \lg n)$（例如線性時間 $\Theta(n)$），**唯一的出路就是跳出比較模型**，對輸入值域或分布引入額外假設。

---

## 重點 4：Counting Sort（計數排序）——用元素值直接當陣列索引

**Counting Sort（計數排序，8.2，PDF p.288–290）** 是第一個打破下界的演算法。它的前提假設非常明確：**$n$ 個輸入元素皆為落在範圍 $0$ 到 $k$ 之間的非負整數**。

核心思想極直覺：對每個輸入元素 $x$，先算出「**全陣列中有多少個元素 $\le x$**」。如果有 17 個元素 $\le x$，那麼 $x$ 直接就該放在輸出陣列的第 17 格，完全不需要把任何兩個元素拿來比大小！

演算法使用輸入 `A[1 : n]`、輸出 `B[1 : n]` 與計數暫存 `C[0 : k]`（PDF p.289）：

```text
COUNTING-SORT(A, n, k)
 1  let B[1 : n] and C[0 : k] be new arrays
 2  for i = 0 to k
 3      C[i] = 0
 4  for j = 1 to n
 5      C[A[j]] = C[A[j]] + 1            // C[i] = 等於 i 的元素個數
 6  for i = 1 to k
 7      C[i] = C[i] + C[i - 1]           // C[i] = 小於等於 i 的元素個數
 8  for j = n downto 1                   // 由後往前掃描以維持穩定性
 9      B[C[A[j]]] = A[j]
10      C[A[j]] = C[A[j]] - 1            // 遞減位置以處理重複鍵值
11  return B
```

![Counting Sort 三階段資料流與反向回填穩定性（n = 8, k = 5）](images/ch08-counting-sort-flow.png)

**複雜度與破界原因（PDF p.290）**：
- 四個迴圈耗時依序為 $\Theta(k)$、$\Theta(n)$、$\Theta(k)$、$\Theta(n)$，總時間為 **$\Theta(k + n)$**。
- 實務上通常在 **$k = O(n)$** 時採用，此時總時間收斂為線性 **$\Theta(n)$**（空間亦為 $\Theta(n + k)$，非原地排序）。

> **原文引用（PDF p.290）**
> "Counting sort can beat the lower bound of Ω(n lg n) proved in Section 8.1 because it is not a comparison sort. In fact, no comparisons between input elements occur anywhere in the code. Instead, counting sort uses the actual values of the elements to index into an array. The Ω(n lg n) lower bound for sorting does not apply when we depart from the comparison sort model."

**要記住的觀點**：Counting Sort 連一次 `A[i] <= A[j]` 都沒寫——它靠 RAM 陣列 $O(1)$ 隨機索引把「數值」直接映射成「地址」，換取 $\Theta(n + k)$ 時間；但若 $k$ 遠大於 $n$（如 $k = \Omega(n \lg n)$），優勢就會消失。

---

## 重點 5：Counting Sort 的穩定性（Stability）與反向回填的秘密

Counting Sort 另一個決定性特質是 **stable（穩定性）**：當輸入陣列有多個元素擁有相同鍵值時，它們在輸出陣列中的先後順序與原本在輸入陣列中完全一致（先出現的仍排在前面）。

**為什麼第 11 行（骨架第 8 行）一定要寫 `for j = n downto 1` 反向掃描？**
- 前綴累加後，`C[v]` 指向值為 `v` 的那塊區段的**最右端（最後一格）**，且每放入一個就執行 `C[v] = C[v] - 1` 往左退一格。
- 因此**從 `A` 的尾端往頭端掃描**時，原本排在較後面的重複元素會先拿走區段最右格，原本較前面的則依序填入左邊——相對次序完美保留。
- 如果改成 `for j = 1 to n` 正向掃描（見 Exercise 8.2-3，PDF p.291），陣列依然正確排序，但相同鍵值的次序會整個**顛倒**，喪失穩定性。

> **原文引用（PDF p.291）**
> "Normally, the property of stability is important only when satellite data are carried around with the element being sorted. Counting sort’s stability is important for another reason: counting sort is often used as a subroutine in radix sort. As we shall see in the next section, in order for radix sort to work correctly, counting sort must be stable."

**要記住的觀點**：穩定性不只是為了保護附掛在鍵值上的衛星資料（satellite data），更是下一節 **Radix Sort 正確運作的數學前提**。

---

## 重點 6：Radix Sort（基數排序）——反直覺的「由低位到高位（LSD）」策略

**Radix Sort（基數排序，8.3，PDF p.292–294）** 源自早期電腦博物館裡的機械式**打卡機（card-sorting machine）**：每張卡片有 80 欄，機器一次只能看一欄、把卡片分進對應槽位。

直覺上，人類會想從**最高位（most significant digit, MSD）**先分 10 堆，再遞迴把每堆排完拼起來；但這會逼操作員把另外 9 堆暫放一旁，產生大量要追蹤的中間卡片堆（見 Exercise 8.3-6）。

> **原文引用（PDF p.293）**
> "Radix sort solves the problem of card sorting—counterintuitively—by sorting on the least significant digit first."

Radix Sort 採取**由最低位（digit 1）排到最高位（digit $d$）**的策略：每排完一位就把所有槽位依序收回成一整疊，直接對下一位再排一趟，總共只需 **$d$ 趟**就能排完所有 $d$ 位數！同樣的想法也直接適用於**多欄位鍵值排序**（例如排日期：先穩定排「日」、再穩定排「月」、最後穩定排「年」，PDF p.294）。

偽代碼極度簡潔（PDF p.294）：

```text
RADIX-SORT(A, n, d)
1  for i = 1 to d
2      use a stable sort to sort array A[1 : n] on digit i
```

**為什麼每一趟都「必須」是穩定排序？**（PDF p.293–294，歸納法核心直覺）：
- 假設前 $i-1$ 趟結束後，所有元素依**低 $i-1$ 位**已經有序。
- 第 $i$ 趟只看第 $i$ 位排序：
  - 若兩數在第 $i$ 位不同，這趟直接決定它們的新順序（高位的大小壓倒低位）；
  - 若兩數在第 $i$ 位**相同**，**穩定性**保證它們保留原本按低 $i-1$ 位排好的相對次序！

> **原文引用（PDF p.293）**
> "In order for radix sort to work correctly, the digit sorts must be stable."

**實作小技巧（PDF p.294）**：用 `COUNTING-SORT` 當子程序時，可以由 `RADIX-SORT` 預先配置一次輸出陣列並以指標傳入，每趟在兩個陣列之間**交替當輸入與輸出（ping-pong）**，省去反覆配置記憶體的成本。

**要記住的觀點**：LSD 基數排序的威力在於「**用穩定性記住低位成果，用高位排序覆寫優先權**」，完全免去 MSD 遞迴管理大量子堆的麻煩。

---

## 重點 7：Radix Sort 複雜度分析、最佳位元切分與 Quicksort 實務取捨

CLRS 用兩條引理精準刻畫 Radix Sort 的時間表現（PDF p.294–296）：

- **Lemma 8.3（固定位數與基底）**：給定 $n$ 個 $d$ 位數，每位最多有 $k$ 種可能值（$0 \dots k-1$）；若穩定子排序花 $\Theta(n + k)$（如 Counting Sort），則 `RADIX-SORT` 總時間為 **$\Theta(d(n + k))$**。當 $d$ 為常數且 $k = O(n)$ 時，即為線性時間 $\Theta(n)$。
- **Lemma 8.4（把 $b$-bit 整數自由切分組）**：給定 $n$ 個 $b$-bit 整數與任一正整數 $r \le b$，把每個鍵值看成 $d = \lceil b/r \rceil$ 個 **$r$-bit 數位**（每位值域 $0 \dots 2^r - 1$，故 $k = 2^r - 1$）。例如 32-bit 整數可切成 $d = 4$ 個 8-bit 數位（$k = 255$）。總時間為：

$$\Theta\!\left(\frac{b}{r}(n + 2^r)\right)$$

**如何挑選最佳的每組位元數 $r$？（關鍵權衡，PDF p.295–296）**
- $r$ 調小 $\Rightarrow$ 趟數 $b/r$ 變多；$r$ 調大 $\Rightarrow$ 計數陣列大小 $2^r$ 指數暴增。
- **情況 1（$b < \lfloor \lg n \rfloor$）**：選 $r = b$（一趟 Counting Sort 解決），因 $2^b < n$ 故 $(n + 2^b) = \Theta(n)$，總時間 **$\Theta(n)$** 達漸近最優。
- **情況 2（$b \ge \lfloor \lg n \rfloor$，且 $n > 1$）**：選 **$r = \lfloor \lg n \rfloor$** 使 $2^r \approx n$ 剛好與 $n$ 平衡，總時間為 **$\Theta(bn / \lg n)$**（若再調大 $r$，$2^r$ 成長遠快於分母 $r$；若調小 $r$，$n + 2^r$ 仍卡在 $\Theta(n)$ 但趟數 $b/r$ 變多）。
- **推論**：只要鍵值位元數 $b = O(\lg n)$（例如 $n$ 個落在 $0 \dots n^c - 1$ 的整數，見 Exercise 8.3-5），取 $r \approx \lg n$ 就能讓 Radix Sort 跑出 **$\Theta(n)$**！

**既然漸近上 $\Theta(n)$ 贏過 Quicksort 的期望 $\Theta(n \lg n)$，實務上 Radix Sort 總是更好嗎？** CLRS 給出非常務實的工程提醒（PDF p.296）：

> **原文引用（PDF p.296）**
> "Although radix sort may make fewer passes than quicksort over the n keys, each pass of radix sort may take significantly longer. Which sorting algorithm to prefer depends on the characteristics of the implementations, of the underlying machine (e.g., quicksort often uses hardware caches more effectively than radix sort), and of the input data. Moreover, the version of radix sort that uses counting sort as the intermediate stable sort does not sort in place, which many of the Θ(n lg n)-time comparison sorts do."

**要記住的觀點**：理論上把 $b$-bit 鍵切成 $\lfloor \lg n \rfloor$-bit 一組可最佳化 Radix Sort；但實務上 Quicksort 具備**原地排序（in-place）**與更好的**硬體快取（cache）局部性**，記憶體緊繃時常仍勝出。

---

## 重點 8：Bucket Sort（桶排序）——靠「均勻分布假設」換平均線性時間

不同於 Counting Sort 要求小範圍整數，**Bucket Sort（桶排序，8.4，PDF p.297–299）** 處理實數，它打破下界靠的是**輸入分布的機率假設**：

> **原文引用（PDF p.297）**
> "Bucket sort assumes that the input is drawn from a uniform distribution and has an average-case running time of O(n). Like counting sort, bucket sort is fast because it assumes something about the input. Whereas counting sort assumes that the input consists of integers in a small range, bucket sort assumes that the input is generated by a random process that distributes elements uniformly and independently over the interval [0, 1)."

運作流程把 $[0, 1)$ 切成 $n$ 個等寬半開子區間（**buckets**）`B[0 : n - 1]`，其中第 $i$ 桶對應 $[i/n, (i+1)/n)$，以鏈結串列存放落入其中的元素（PDF p.298）：

```text
BUCKET-SORT(A, n)
1  let B[0 : n - 1] be a new array
2  for i = 0 to n - 1
3      make B[i] an empty list
4  for i = 1 to n
5      insert A[i] into list B[floor(n * A[i])]
6  for i = 0 to n - 1
7      sort list B[i] with insertion sort
8  concatenate the lists B[0], B[1], ..., B[n - 1] together in order
9  return the concatenated lists
```

**正確性直覺（PDF p.298–299）**：任意取兩元素 $A[i] \le A[j]$，因單調性必有 $\lfloor n \cdot A[i] \rfloor \le \lfloor n \cdot A[j] \rfloor$——若落進**同一桶**，第 7 行插入排序會排好它們；若落進**不同桶**，$A[i]$ 必在編號較小的桶，第 8 行依桶號串接時必然排在前面。

**要記住的觀點**：Bucket Sort 的本質是「**先按值域粗分桶，讓每桶只剩極少量元素，再用簡單排序收尾**」。

---

## 重點 9：Bucket Sort 期望時間 $\Theta(n)$ 證明與非均勻放寬條件

在 `BUCKET-SORT` 中，除了第 7 行對各桶呼叫插入排序外，其餘步驟（建空桶、分配、串接）最壞都只花 $O(n)$。設隨機變數 $n_i$ 表示落進桶 `B[i]` 的元素個數；因為插入排序花二次時間，總執行時間為（式 8.1，PDF p.299）：

$$T(n) = \Theta(n) + \sum_{i=0}^{n-1} O(n_i^2)$$

兩邊取期望值並套用**期望值線性性（linearity of expectation）**（式 8.2）：

$$E[T(n)] = \Theta(n) + \sum_{i=0}^{n-1} O(E[n_i^2])$$

**證明最關鍵的那一步（二項分布求 $E[n_i^2]$，PDF p.299–300）**：
1. 每個元素獨立、以機率 $p = 1/n$ 掉進特定桶 `B[i]`（失敗機率 $q = 1 - 1/n$），因此 $n_i$ 服從 $n$ 次伯努利試驗的**二項分布（binomial distribution）**。
2. 直接套用二項分布公式（附錄 C.4）：期望值 $E[n_i] = np = 1$、變異數 $\text{Var}[n_i] = npq = 1 - 1/n$。
3. 利用變異數恆等式 $\text{Var}[X] = E[X^2] - E^2[X]$（式 C.31）移項（式 8.3）：

$$E[n_i^2] = \text{Var}[n_i] + E^2[n_i] = \left(1 - \frac{1}{n}\right) + 1^2 = 2 - \frac{1}{n}$$

4. 代回式 8.2，得到平均時間複雜度：$\Theta(n) + n \cdot O(2 - 1/n) = \Theta(n)$！

**關鍵延伸與退化警訊**：
- **不用嚴格均勻也能線性**（PDF p.300）：

> **原文引用（PDF p.300）**
> "Even if the input is not drawn from a uniform distribution, bucket sort may still run in linear time. As long as the input has the property that the sum of the squares of the bucket sizes is linear in the total number of elements, equation (8.1) tells us that bucket sort runs in linear time."

- **最壞情況退化為 $\Theta(n^2)$**（見 Exercise 8.4-2，PDF p.300）：若所有元素全擠進同一個桶，插入排序會退化成 $\Theta(n^2)$；只需把桶內排序換成最壞 $O(n \lg n)$ 的演算法（如 Merge Sort），就能同時保住平均 $\Theta(n)$ 與最壞 $O(n \lg n)$。

**要記住的觀點**：Bucket Sort 的平均線性時間來自 $E[n_i^2] = 2 - 1/n = O(1)$——只要各桶元素數的**平方和**為 $O(n)$，就仍能跑出線性時間。

---

## 重點 10：本章演算法與比較排序全景對照

把第 8 章三種線性排序與前面比較排序放在同一張決策矩陣，對照各自前提與取捨（依原書 8.1–8.4 整理）：

| 演算法 | 模型／輸入假設 | 時間複雜度 | 額外空間 | 穩定性 | 關鍵取捨（原書重點） |
|---|---|---|---|---|---|
| **Comparison Sorts**（Merge / Heapsort 等） | 僅需任意可比較鍵值 | 最壞 $\Omega(n \lg n)$ 下界 | 依演算法（原地或 $O(n)$） | 視演算法而定 | 通用性最高，但無法突破 $\Omega(n \lg n)$ |
| **Counting Sort** | $0 \dots k$ 非負整數 | 最壞 $\Theta(n + k)$；$k = O(n)$ 時 $\Theta(n)$ | $\Theta(n + k)$（非原地） | **穩定**（靠反向回填） | 值域 $k$ 太大就失去線性與空間優勢 |
| **Radix Sort** | $d$ 位數（每位 $k$ 種值）或 $b$-bit 整數 | $\Theta(d(n + k))$ 或 $\Theta((b/r)(n + 2^r))$ | 非原地（若搭 Counting Sort） | **穩定**（子排序必須穩定） | 隱藏常數與快取效能可能輸給原地 Quicksort |
| **Bucket Sort** | 獨立均勻分布於 $[0, 1)$（或 $\sum n_i^2 = O(n)$） | 平均 $\Theta(n)$；最壞 $\Theta(n^2)$ | $\Theta(n)$ 桶陣列與串列 | 視桶內排序（插排可穩定） | 分布極度偏斜時退化，可改桶內排序防最壞情況 |

**要記住的觀點**：沒有免費的線性排序——Counting Sort 靠**小值域整數**、Radix Sort 靠**有限位元／多鍵結構**、Bucket Sort 靠**均勻分布**，各自用「輸入假設 + 額外空間」換取跳出 $\Omega(n \lg n)$ 的門票。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 8 章末的 *Chapter Notes*（PDF p.310–311）梳理了線性排序的歷史脈絡與進階整數排序理論前沿：

- **下界模型起源**：決策樹模型由 **Ford 與 Johnson** 引入；**Knuth** 在經典排序專著中系統收錄資訊論下界；**Ben-Or** 則研究更廣義決策樹模型的下界。
- **三大線性排序起源**：**H. H. Seward**（1954）發明 Counting Sort 並提出將其與 Radix Sort 結合；由最低位開始的 Radix Sort 原是打卡機操作員廣為流傳的民間演算法，最早公開文獻為 **L. J. Comrie**（1929）；Bucket Sort 構想由 **Isaac 與 Singleton**（1956）提出。
- **搬移次數與原地穩定排序**：**Munro 與 Raman** 給出最壞 $O(n^{1+\epsilon})$ 次比較、但僅做 $O(n)$ 次資料搬移的原地穩定排序。
- **$b$-bit 整數的 $o(n \lg n)$ 理論前沿（word RAM 模型）**：**Fredman 與 Willard** 提出 **fusion tree** 做到 $O(n \lg n / \lg \lg n)$；**Andersson 等人** 不靠乘法在無界空間下做到 $O(n \lg \lg n)$（搭乘法雜湊可壓回 $O(n)$ 空間但轉為期望時間）；**Thorup** 推廣 exponential search tree 得到不需乘法與隨機化的 $O(n(\lg \lg n)^2)$ 線性空間演算法；**Han** 進一步推進到 $O(n \lg \lg n \lg \lg \lg n)$。此外，Problem 8-7 的 **columnsort** 出自 **Leighton**。

> **原文引用（PDF p.310）**
> "Knuth credits H. H. Seward with inventing counting sort in 1954, as well as with the idea of combining counting sort with radix sort. Radix sorting starting with the least significant digit appears to be a folk algorithm widely used by operators of mechanical card-sorting machines. According to Knuth, the first published reference to the method is a 1929 document by L. J. Comrie describing punched-card equipment. Bucket sorting has been in use since 1956, when the basic idea was proposed by Isaac and Singleton [235]."

> **原文引用（PDF p.311）**
> "Although these algorithms are important theoretical breakthroughs, they are all fairly complicated and at the present time seem unlikely to compete with existing sorting algorithms in practice."

---

## 精選習題／思考題

- **Exercise 8.2-6**（PDF p.292）：給定 $n$ 個落在 $0 \dots k$ 的整數，如何用 $\Theta(n + k)$ 前處理時間，之後對任意查詢「有多少數落在區間 $[a : b]$ 內」都在 $O(1)$ 時間內回答？（直接考驗對 Counting Sort 前綴陣列 `C` 語意的掌握。）
- **Exercise 8.3-5**（PDF p.297）：如何在 $O(n)$ 時間內排序 $n$ 個落在 $0$ 到 $n^3 - 1$ 之間的整數？（練習用基底 $n$ 或 Lemma 8.4 切分位數。）
- **Exercise 8.4-2**（PDF p.300）：解釋為什麼 Bucket Sort 最壞時間是 $\Theta(n^2)$，並指出哪個簡單改動能同時保留線性平均時間又把最壞時間壓到 $O(n \lg n)$。
- **Problem 8-1（Probabilistic lower bounds on comparison sorting）**（PDF p.301–302）：利用決策樹外部路徑長 $D(T)$ 證明確定性比較排序的**平均情況**也是 $\Omega(n \lg n)$，並進一步擴展決策樹加入隨機節點，證明**隨機化比較排序**同樣無法突破 $\Omega(n \lg n)$ 期望下界。
- **Problem 8-2（Sorting in place in linear time）**（PDF p.302–303）：針對鍵值只有 `0` 或 `1` 的 $n$ 筆記錄，在「$O(n)$ 時間、穩定、原地 $O(1)$ 額外空間」三條件中兩兩組合設計演算法，並探討哪一個才能當 `RADIX-SORT` 的子程序；進而思考只用 $O(k)$ 空間原地實作 Counting Sort（犧牲穩定性）。

---

## 我的整理：本章帶走的 5 句話

1. **比較排序的天花板是硬數學**：每做一次兩兩比較最多切半空間（1 bit），要辨別 $n!$ 種排列至少需要 $\lg(n!) = \Omega(n \lg n)$ 次比較，連隨機化演算法在期望上都無法突破。
2. **打破下界的代價是對輸入做假設**：放棄通用比較器，改吃整數值域（Counting）、固定位元表示（Radix）或均勻分布（Bucket），才能換來線性時間。
3. **Counting Sort 的靈魂在「前綴和 + 反向回填」**：前綴和直接算出元素最終位置，從 `n downto 1` 反向寫入則確保重複鍵值維持原本相對順序（穩定）。
4. **Radix Sort 靠「由低位到高位 + 穩定子排序」避開遞迴分堆**：穩定性讓高位相等時自動沿用低位排好的次序；把 $b$-bit 鍵切成 $\lfloor \lg n \rfloor$-bit 一組可達最佳漸近複雜度，但實務上仍要權衡快取局部性與額外記憶體。
5. **Bucket Sort 用期望平方證明線性**：在均勻分布下每桶人數服從二項分布且 $E[n_i^2] = 2 - 1/n$，即使桶內用 $O(n_i^2)$ 插入排序，總平均時間依然穩穩落在 $\Theta(n)$。

---

## 知識樹定位與對應

- **知識樹位置**：`Ch.3 Characterizing Running Times（Stirling 近似）` + `Ch.5 Probabilistic Analysis` + `Ch.6 Heapsort` + `Ch.7 Quicksort` → **本章 `Ch.8 Sorting in Linear Time`** → `Ch.9 Medians and Order Statistics（線性時間選擇問題）` + `Ch.10 Elementary Data Structures（Bucket Sort 所需鏈結串列）` + `Ch.11 Hash Tables（均勻分散與桶裝碰撞分析的近親）`
- **另一本書對應**：[Thareja 第 14 章 Searching and Sorting](../thareja/ch14-searching-and-sorting.md)（特別是 14.12 節 Radix Sort）
  - **關鍵差異**：Thareja 14.12 節僅以十進位分桶介紹 LSD Radix Sort（亦泛稱其為 bucket sort），未涵蓋比較排序決策樹下界與 Counting Sort；CLRS 第 8 章則完整證明比較排序 $\Omega(n \lg n)$ 下界，並嚴格區分 **Counting Sort**（整數計數穩定排序）、**Radix Sort**（位元切分 Lemma 8.4 與快取取捨）及 **Bucket Sort**（實數均勻分布與二項分布期望證明）。
- **本專案實作對應**：[14-linear-sort/README.md](../../14-linear-sort/README.md)（含 C 實作 `linear_sort.c`：Counting Sort、基底 256 且透過反轉符號位支援負數的 LSD Radix Sort、`[0, 1)` 浮點數 Bucket Sort，以及對應測試與 4 題 LeetCode 題解）
