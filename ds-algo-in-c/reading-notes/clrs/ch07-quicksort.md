# 第 7 章：Quicksort（快速排序）

> 對應原書 PDF p.255–283｜**完整版**

## 這章在幹嘛

這章深入剖析實務上最常勝出的通用排序演算法——**Quicksort（快速排序）**。雖然它的最壞情況時間複雜度是看似緩慢的 $\Theta(n^2)$，但憑藉極小的常數因子、原地排序（in-place）與虛擬記憶體環境下的良好表現，在元素互異時的期望時間可達 $\Theta(n \lg n)$，成為許多軟體函式庫的首選。

全章依「演算法 → 直覺 → 隨機化 → 嚴謹證明」四段推進：

1. **演算法與 Lomuto 分割（7.1）**：以分治法描述 `QUICKSORT`，並用四區域 Loop Invariant 證明就地分割程序 `PARTITION` 的正確性
2. **效能直覺（7.2）**：釐清遞迴堆疊空間、對照最壞／最佳分割，並以「9:1 常數比例」與「好壞分割交替」建立平均接近最佳的直覺
3. **隨機化版本（7.3）**：以 `RANDOMIZED-PARTITION` 隨機挑選樞軸（pivot），讓任何特定輸入都無法穩定觸發最壞情況
4. **嚴謹分析（7.4）**：先以代入法證明最壞情況 $\Theta(n^2)$，再透過指示隨機變數（indicator random variables）與調和級數精準證出期望時間 $O(n \lg n)$（結合最佳界得 $\Theta(n \lg n)$）

---

## 重點 1：Quicksort 的實務定位與分治三步驟

與第 6 章的 Heapsort 相反，Quicksort 放棄「最壞情況 $O(n \lg n)$」的絕對保證，換取實務中極低的常數開銷與就地重排的局部性優勢：

> **原文引用（PDF p.255）**
> "The quicksort algorithm has a worst-case running time of Θ(n2) on an input array of n numbers. Despite this slow worst-case running time, quicksort is often the best practical choice for sorting because it is remarkably efficient on average: its expected running time is Θ(n lg n) when all numbers are distinct, and the constant factors hidden in the Θ(n lg n) notation are small. Unlike merge sort, it also has the advantage of sorting in place (see page 158), and it works well even in virtual-memory environments."

Quicksort 與 Merge Sort 同屬 **Divide-and-Conquer（分治法）**，但把全部核心工作前移到 **Divide** 階段，讓 **Combine** 階段零成本（PDF p.256）：

- **Divide（分割）**：將 `A[p : r]` 就地重排成兩個（可能為空的）子陣列 `A[p : q - 1]`（**low side**）與 `A[q + 1 : r]`（**high side**），使得 low side 每個元素都 $\le$ 樞軸（**pivot**）`A[q]`，而 `A[q]` 又 $\le$ high side 每個元素，並回傳樞軸位置 `q`。
- **Conquer（征服）**：遞迴呼叫 `QUICKSORT` 分別排序 `A[p : q - 1]` 與 `A[q + 1 : r]`。
- **Combine（合併）**：**什麼都不做**——左右兩邊各自有序且夾住樞軸 `A[q]`，整個 `A[p : r]` 自然有序。

> **原文引用（PDF p.256）**
> "Combine by doing nothing: because the two subarrays are already sorted, no work is needed to combine them. All elements in A[p : q – 1] are sorted and less than or equal to A[q], and all elements in A[q + 1 : r] are sorted and greater than or equal to the pivot A[q]. The entire subarray A[p : r] cannot help but be sorted!"

偽代碼骨架（對整條陣列以 `QUICKSORT(A, 1, n)` 啟動，PDF p.256）：

```text
QUICKSORT(A, p, r)
1  if p < r
2      // Partition the subarray around the pivot, which ends up in A[q].
3      q = PARTITION(A, p, r)
4      QUICKSORT(A, p, q - 1)    // recursively sort the low side
5      QUICKSORT(A, q + 1, r)    // recursively sort the high side
```

**要記住的觀點**：Merge Sort 是「輕鬆切半、費力合併」，Quicksort 則是「費力分割、免費合併」——所有效率與正確性都繫於 `PARTITION`。

---

## 重點 2：Lomuto `PARTITION` 與四區域迴圈不變量

CLRS 正文採用 **Lomuto 分割法**（見 Chapter Notes，PDF p.283），固定選最右端元素 `x = A[r]` 為樞軸，單向掃描 `j = p .. r - 1` 並在陣列內就地維護四個不相交區域（PDF p.257）：

```text
PARTITION(A, p, r)
1  x = A[r]                      // the pivot
2  i = p - 1                     // highest index into the low side
3  for j = p to r - 1            // process each element other than the pivot
4      if A[j] <= x              // does this element belong on the low side?
5          i = i + 1             // index of a new slot in the low side
6          exchange A[i] with A[j]   // put this element there
7  exchange A[i + 1] with A[r]   // pivot goes just to the right of the low side
8  return i + 1                  // new index of the pivot
```

CLRS 用三條 **Loop Invariant（迴圈不變量）** 嚴格證明 `PARTITION` 正確性（PDF p.257–258）：

> **原文引用（PDF p.257）**
> "At the beginning of each iteration of the loop of lines 3–6, for any array index k, the following conditions hold: 1. if p ≤ k ≤ i, then A[k] ≤ x (the tan region of Figure 7.2); 2. if i + 1 ≤ k ≤ j – 1, then A[k] > x (the blue region); 3. if k = r, then A[k] = x (the yellow region)."

![Lomuto PARTITION 四區域迴圈不變量與單步轉移](images/ch07-partition-invariant.png)

- **Initialization（初始）**：進入迴圈前 `i = p - 1`、`j = p`，low side 與 high side 皆為空，前兩條自然成立；第 1 行賦值保證 `A[r] = x`。
- **Maintenance（維持）**：每輪檢查 `A[j]` 分兩支（Fig. 7.3）：
  - 若 `A[j] > x`：只需遞增 `j`，`A[j]` 直接歸入 high side 尾端。
  - 若 `A[j] <= x`：先 `i++`，將 `A[i]`（依不變量原本必 $> x$）與 `A[j]` 交換再 `j++`，low side 擴張 1 格且被換過去的值維持 $> x$。
- **Termination（終止與收尾）**：迴圈跑滿 $r - p$ 次後 `j = r`，未檢查區清空；第 7 行把樞軸 `A[r]` 與 high side 最左元素 `A[i + 1]` 交換，回傳 `q = i + 1`。

書中特別指出，Lomuto `PARTITION` 達成的條件比 Divide 規格還強一點——右側**嚴格大於**樞軸：

> **原文引用（PDF p.259–260）**
> "The output of PARTITION now satisfies the specifications given for the divide step. In fact, it satisfies a slightly stronger condition: after line 3 of QUICKSORT, A[q] is strictly less than every element of A[q + 1 : r]."

**時間複雜度**：迴圈共執行 $r - p = n - 1$ 次、每次花 $\Theta(1)$，故在長度 $n = r - p + 1$ 的子陣列上耗時 **$\Theta(n)$**（PDF p.260）。

**要記住的觀點**：指標 `i` 標記「$\le x$ 區的最後一格」，`j` 是掃描前沿；每當遇到 $\le x$ 就把它跟 `A[i+1]` 交換，整趟只需線性時間 $\Theta(n)$。

---

## 重點 3：原地排序的隱藏代價——遞迴堆疊空間

許多人誤以為「原地排序（in-place）」就代表額外記憶體必為 $O(1)$，但 CLRS 在 7.2 節一開場就點破這個關鍵細節（PDF p.261）：

> **原文引用（PDF p.261）**
> "Although quicksort sorts in place according to the definition on page 158, the amount of memory it uses—aside from the array being sorted—is not constant. Since each recursive call requires a constant amount of space on the runtime stack, outside of the array being sorted, quicksort requires space proportional to the maximum depth of the recursion. As we’ll see now, that could be as bad as Θ(n) in the worst case."

每次遞迴呼叫雖只壓入常數大小的區域參數（陣列以指標傳遞），但系統執行期堆疊（runtime stack）的總深度取決於**最大遞迴深度**——若分割極度偏斜，額外堆疊空間會飆升至 **$\Theta(n)$**（工程上可透過 Problem 7-5 的尾遞迴消除與「先遞迴較小側」壓回 $\Theta(\lg n)$）。

**要記住的觀點**：Quicksort 不需要像 Merge Sort 那樣複製額外陣列，但基礎遞迴寫法的呼叫堆疊在最壞情況仍需 $\Theta(n)$ 空間。

---

## 重點 4：最壞 vs. 最佳分割——已排序輸入反而最慢

Quicksort 的效能完全取決於每次分割有多**平衡（balanced）**（PDF p.261–263）：

- **Worst-case partitioning（最壞分割）**：每次分割都切成 $n - 1$ 與 $0$ 兩個子問題。由於 $T(0) = \Theta(1)$，遞迴式為：
  $$T(n) = T(n - 1) + T(0) + \Theta(n) = T(n - 1) + \Theta(n)$$
  逐層展開成等差級數，得到 **$T(n) = \Theta(n^2)$**。最諷刺的是，當輸入**已經完全排好序**（升序或降序，見 Exercise 7.2-3）或**全部元素相等**（Exercise 7.2-2）時，固定選 `A[r]` 當樞軸就會精準踩中這個最壞情況！

> **原文引用（PDF p.262）**
> "Thus, if the partitioning is maximally unbalanced at every recursive level of the algorithm, the running time is Θ(n2). The worst-case running time of quicksort is therefore no better than that of insertion sort. Moreover, the Θ(n2) running time occurs when the input array is already completely sorted—a situation in which insertion sort runs in O(n) time."

- **Best-case partitioning（最佳分割）**：每次都盡可能均分，兩子問題大小分別為 $\lfloor (n-1)/2 \rfloor \le n/2$ 與 $\lceil (n-1)/2 \rceil - 1 \le n/2$（嚴格來說加總 $n-1$），上界遞迴式為：
  $$T(n) = 2T(n/2) + \Theta(n)$$
  由 Master Theorem Case 2（第 4 章 Theorem 4.1）解得 **$T(n) = \Theta(n \lg n)$**。

**要記住的觀點**：固定選端點當樞軸的 Quicksort 遇到「已排序陣列」會從神速退化為 $\Theta(n^2)$，這正是實務必須引入隨機化的直接動機。

---

## 重點 5：為何平均趨近最佳？常數比例分割與好壞交替直覺

直覺上我們會擔心：除非每次都接近 50:50 對半分，否則效能就會崩潰。CLRS 在 7.2 節用兩個極具說服力的視覺化實驗打破這個迷思（PDF p.263–266）：

1. **任何常數比例分割都是 $O(n \lg n)$（Fig. 7.4）**：假設每次都切出看似很不平衡的 **9:1**，遞迴式為 $T(n) = T(9n/10) + T(n/10) + \Theta(n)$。展開遞迴樹後：
   - 最短路徑在深度 $\log_{10} n = \Theta(\lg n)$ 撞底；
   - 最長路徑在深度 $\log_{10/9} n = \Theta(\lg n)$ 終止；
   - 每一層的總成本皆 $\le n$，因此總時間依然是 **$O(n \lg n)$**——即使退到 99:1 也一樣！

> **原文引用（PDF p.263）**
> "In fact, any split of constant proportionality yields a recursion tree of depth Θ(lg n), where the cost at each level is O(n). The running time is therefore O(n lg n) whenever the split has constant proportionality. The ratio of the split affects only the constant hidden in the O-notation."

2. **隨機輸入下的好壞分割交替（Fig. 7.5）**：假設所有互異排列等機率出現，大約 **80%** 的時間分割至少跟 9:1 一樣好，僅 20% 比 9:1 差（Exercise 7.2-6）。即便極端假設「最壞分割 $(0, n-1)$」與「最佳分割」逐層交替，兩層合計只花 $\Theta(n) + \Theta(n-1) = \Theta(n)$，剩下的子問題大小 $(n-1)/2 - 1$ 與 $(n-1)/2$ 並不比單層好分割大——**壞分割的成本會被緊接的好分割吸收**！

![為何 Quicksort 平均趨近最佳：常數比例分割與好壞分割交替](images/ch07-recursion-tree-balance.png)

> **原文引用（PDF p.265–266）**
> "Intuitively, the Θ(n – 1) cost of the bad split in Figure 7.5(a) can be absorbed into the Θ(n) cost of the good split, and the resulting split is good. Thus, the running time of quicksort, when levels alternate between good and bad splits, is like the running time for good splits alone: still O(n lg n), but with a slightly larger constant hidden by the O-notation."

**要記住的觀點**：Quicksort 對不平衡具有極強韌性——只要別「每一層幾乎都極端偏斜」，常數比例甚至交錯出現的壞分割都只改變常數因子，不改變 $O(n \lg n)$ 階數。

---

## 重點 6：隨機化快排 `RANDOMIZED-QUICKSORT`

真實世界的資料很少滿足「所有排列等機率」（例如 Exercise 7.2-4 銀行支票兌現紀錄往往「幾乎有序」）。延續第 5 章 5.3 節的隨機演算法思想，我們不需要事先洗牌整個陣列，只需在每次分割前**從 `A[p : r]` 等機率隨機抽一個元素與 `A[r]` 交換**，再交給原本的 `PARTITION`（PDF p.267–268）：

> **原文引用（PDF p.267）**
> "Instead of always using A[r] as the pivot, a randomized version randomly chooses the pivot from the subarray A[p : r], where each element in A[p : r] has an equal probability of being chosen. It then exchanges that element with A[r] before partitioning. Because the pivot is chosen randomly, we expect the split of the input array to be reasonably well balanced on average."

```text
RANDOMIZED-PARTITION(A, p, r)
1  i = RANDOM(p, r)
2  exchange A[r] with A[i]
3  return PARTITION(A, p, r)

RANDOMIZED-QUICKSORT(A, p, r)
1  if p < r
2      q = RANDOMIZED-PARTITION(A, p, r)
3      RANDOMIZED-QUICKSORT(A, p, q - 1)
4      RANDOMIZED-QUICKSORT(A, q + 1, r)
```

改動只有 3 行，卻徹底翻轉了效能保證：在所有元素互異的前提下，**不再有任何特定輸入（包含已排序陣列）能穩定誘發最壞情況**（PDF p.255）。（原書頁尾註腳 1，PDF p.283 補充：若需強制元素互異，可用序對 `(A[i], i)` 比較，代價是 $\Theta(n)$ 額外空間；實務上則常採用 Problem 7-2 的三路切分變體。）

**要記住的觀點**：把隨機性放進演算法本身（隨機挑 pivot）而非祈禱輸入隨機，就能對**任意輸入**獲得 $O(n \lg n)$ 的期望執行時間。

---

## 重點 7：嚴謹最壞情況分析——代入法與二次式極值（7.4.1）

7.4.1 節證明最壞執行時間（對確定版與隨機版皆適用）確實為 $\Theta(n^2)$（PDF p.269–270）。

由於 `PARTITION` 產生的兩側子問題大小總和固定為 $n - 1$，最壞執行時間滿足遞迴式 (7.1)：

$$T(n) = \max_{0 \le q \le n - 1} \big\{ T(q) + T(n - 1 - q) \big\} + \Theta(n)$$

**代入法證明核心一步（PDF p.269）**：猜測上界 $T(n) \le c n^2$（$c > 0$），代入後核心在於求出二次式 $q^2 + (n - 1 - q)^2$ 在 $0 \le q \le n - 1$ 上的最大值。展開整理：

$$q^2 + (n - 1 - q)^2 = (n - 1)^2 + 2q\big(q - (n - 1)\big) \le (n - 1)^2$$

關鍵在於因為 $0 \le q \le n - 1$，所以 $2q(q - (n - 1)) \le 0$ 恆成立（端點 $q = 0$ 或 $q = n - 1$ 達最大值）。因此：

$$T(n) \le c(n - 1)^2 + \Theta(n) = cn^2 - c(2n - 1) + \Theta(n) \le cn^2$$

只要挑選夠大的常數 $c$ 讓 $c(2n - 1)$ 壓過 $\Theta(n)$ 即可證得 $T(n) = O(n^2)$。

> **原文引用（PDF p.269–270）**
> "Thus T (n) = O(n2). Section 7.2 showed a specific case where quicksort takes Ω(n2) time: when partitioning is maximally unbalanced. Thus, the worst-case running time of quicksort is Θ(n2)."

**要記住的觀點**：$q^2 + (n-1-q)^2$ 是開口向上的拋物線，極大值必然落在兩端點 $q = 0$ 或 $q = n - 1$，這從代數上確認「最偏斜分割就是最壞情況」。

---

## 重點 8：期望時間證明（上）——把總時間歸約到元素比較次數

7.4.2 節要證明 `RANDOMIZED-QUICKSORT`（假設元素互異）的期望時間為 $O(n \lg n)$。CLRS 沒有直接硬解遞迴式（那是 Problem 7-3 的另一條路），而是採用更優雅的**元素比較次數計數法**（PDF p.270–272）：

### 第一步：Lemma 7.1（總時間由比較次數主導）

> **原文引用（PDF p.271）**
> "The running time of QUICKSORT on an n-element array is O(n + X), where X is the number of element comparisons performed."

**白話直覺**：每次呼叫 `PARTITION` 挑出的樞軸，**往後再也不會參與任何遞迴呼叫**；因此整個執行過程最多呼叫 `PARTITION` $n$ 次、`QUICKSORT` $2n$ 次，迴圈外的固定開銷合計只花 $O(n)$。所有剩餘時間都花在 `PARTITION` 第 4 行的元素比較（每次迴圈迭代剛好做 1 次比較），故總時間為 $O(n + X)$。

### 第二步：Lemma 7.2（哪兩顆元素會被比較到？）

為了脫離原始輸入順序，將 $n$ 個互異元素**依最終排序名次**命名為 $z_1 < z_2 < \dots < z_n$，並定義連續名次集合 $Z_{ij} = \{z_i, z_{i+1}, \dots, z_j\}$。

> **原文引用（PDF p.272）**
> "During the execution of RANDOMIZED-QUICKSORT on an array of n distinct elements z1 < z2 < ⋯ < zn, an element zi is compared with an element zj, where i < j, if and only if one of them is chosen as a pivot before any other element in the set Zij. Moreover, no two elements are ever compared twice."

**證明關鍵一步**：盯住「$Z_{ij}$ 裡**第一個**被選為樞軸的元素 $x$」，只有三種可能：
1. 若 $z_i < x < z_j$：$x$ 一刀把 $z_i$ 與 $z_j$ 切進左右兩邊，兩人從此永不相見、絕不比較。
2. 若 $x = z_i$ 或 $x = z_j$：此時 $Z_{ij}$ 所有元素還在同一個子陣列裡，樞軸會跟區間內其餘每個元素比過一次，隨後樞軸退出遞迴，因此**最多只比較一次**。

（書中範例，PDF p.272：排 $\{1,\dots,10\}$ 若第一顆樞軸是 `7`，`7` 與 `9` 會比較，因 `7` 是 $Z_{7,9}$ 首顆樞軸；但 `2` 與 `9` 永遠不比較，因 $Z_{2,9}$ 首顆樞軸 `7` 把兩者拆散了。）

**要記住的觀點**：任何兩元素最多比較一次，且是否比較完全取決於「它們之間的名次區間 $Z_{ij}$，誰第一個當上樞軸」。

---

## 重點 9：期望時間證明（下）——指示隨機變數與調和級數

有了 Lemma 7.2 的充要條件，算出比較機率與總期望值只剩兩步（PDF p.272–275）：

### 第三步：Lemma 7.3（任意兩元素被比較的機率）

> **原文引用（PDF p.273）**
> "Consider an execution of the procedure RANDOMIZED-QUICKSORT on an array of n distinct elements z1 < z2 < ⋯ < zn. Given two arbitrary elements zi and zj where i < j, the probability that they are compared is 2/(j – i + 1)."

**白話直覺**：在 $Z_{ij}$ 還沒出現任何樞軸之前，整個 $Z_{ij}$ 共 $|Z_{ij}| = j - i + 1$ 個元素一定都還待在同一個子陣列裡。當第一次從該子陣列中均勻隨機抽到某個 $x \in Z_{ij}$ 時，裡頭每個元素中選的機率都一樣是 $\frac{1}{j - i + 1}$。由於「$z_i$ 先中選」與「$z_j$ 先中選」互斥，相加得 $\frac{2}{j - i + 1}$。（勘誤備註：原書 PDF p.273 Lemma 7.3 證明中有一處明顯誤植，將 `RANDOMIZED-PARTITION` 印成 `RANDOMIZED-SELECT`。）

### 第四步：Theorem 7.4（期望線性性 + 調和級數）

> **原文引用（PDF p.274）**
> "The expected running time of RANDOMIZED-QUICKSORT on an input of n distinct elements is O(n lg n)."

**證明核心推導（PDF p.274）**：對每對 $1 \le i < j \le n$ 定義指示隨機變數 $X_{ij} = I\{z_i \text{ is compared with } z_j\}$。因每對最多比較一次，總比較次數 $X = \sum_{i=1}^{n-1}\sum_{j=i+1}^{n} X_{ij}$。套用**期望值線性性**（不需要事件彼此獨立！）與變數變換 $k = j - i$：

$$E[X] = \sum_{i=1}^{n-1}\sum_{j=i+1}^{n} \frac{2}{j - i + 1} = \sum_{i=1}^{n-1}\sum_{k=1}^{n-i} \frac{2}{k + 1} < \sum_{i=1}^{n-1}\sum_{k=1}^{n} \frac{2}{k} = \sum_{i=1}^{n-1} O(\lg n) = O(n \lg n)$$

（最後一步使用附錄公式 (A.9) 的調和級數界線 $\sum_{k=1}^{n} \frac{1}{k} = O(\lg n)$。）代回 Lemma 7.1 得期望時間 $O(n \lg n)$；配合 7.2 節的最佳下界 $\Theta(n \lg n)$，最終得到期望執行時間為 **$\Theta(n \lg n)$**（PDF p.270, 275）。

**要記住的觀點**：相鄰名次（$j-i=1$）必比較（機率 1），名次隔越遠比較機率依 $2/(j-i+1)$ 反比衰減；不靠獨立性、只用期望線性性與調和級數，就精準算出 $O(n \lg n)$。

---

## 重點 10：書末習題與 Problems 的四大工程變體

CLRS 第 7 章把實務上真正讓 Quicksort 變得既快又穩的四大改造，濃縮在 Exercises 與 Problems 裡：

| 變體 | 出處（PDF 頁碼） | 解決的痛點與核心做法 |
|---|---|---|
| **Hoare 原版雙向分割** | Problem 7-1（p.276–277） | 以 `A[p]` 為樞軸，雙指標 `i`/`j` 從兩端往中間夾擊交換；全相等陣列時也能平衡切分且交換更少。注意回傳 `j` **不保證是樞軸位置**，且樞軸留在其中一側，遞迴區間須改為 `[p : j]` 與 `[j + 1 : r]`。 |
| **三路切分 `PARTITION'`** | Problem 7-2（p.277–278） | 當陣列全相等時，標準 `RANDOMIZED-QUICKSORT` 退化為 $\Theta(n^2)$。改回傳雙索引 `(q, t)` 將陣列切成 `<`、`==`、`>` 三段，遞迴跳過等於區，消除「元素須互異」的前提。 |
| **尾遞迴消除與棧深控制** | Problem 7-5（p.280–281） | `TRE-QUICKSORT` 以 `while` 迴圈取代第二次遞迴；若每次還優先對**較短**的子陣列遞迴、較長者交給迴圈，可把最壞堆疊深度從 $\Theta(n)$ 鎖死為 **$\Theta(\lg n)$**。 |
| **混合插入排序 + 三數取中** | Ex. 7.4-5 / Prob. 7-6（p.276, 281–282） | 長度 $< k$ 的子陣列改交給 Insertion Sort，期望時間 $O(nk + n \lg(n/k))$；**Median-of-3** 隨機挑 3 數取中位數當樞軸，提高切到好分割的機率（但漸近下界仍為 $\Omega(n \lg n)$，只優化常數因子）。 |

> **原文引用（PDF p.277）**
> "The PARTITION procedure in Section 7.1 separates the pivot value (originally in A[r]) from the two partitions it forms. The HOARE-PARTITION procedure, on the other hand, always places the pivot value (originally in A[p]) into one of the two partitions A[p : j] and A[j + 1 : r]. Since p ≤ j < r, neither partition is empty."

> **原文引用（PDF p.280）**
> "The second recursive call in QUICKSORT is not really necessary, because the procedure can instead use an iterative control structure. This transformation technique, called tail-recursion elimination, is provided automatically by good compilers. Applying tail-recursion elimination transforms QUICKSORT into the TRE-QUICKSORT procedure."

**要記住的觀點**：教科書正文版為了分析簡潔選了 Lomuto 單向分割與雙遞迴；真正上線的 Quicksort 幾乎都會加上「隨機／三數取中 + 三路切分 + 尾遞迴先處理小側 + 小陣列切插入排序」。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 7 章末的 *Chapter Notes*（PDF p.283）交代了快速排序與分析方法的文獻源流：

- **演算法起源**：Quicksort 由 **C. A. R. Hoare** 發明（原版分割即 Problem 7-1）；正文 7.1 節的單向 `PARTITION` 則由 Bentley 歸功於 **N. Lomuto**。
- **機率分析與工程調校**：7.4 節的指示隨機變數分析源自 **Motwani 與 Raghavan**；**Sedgewick** 與 **Bentley** 則深入討論實作細節對實務效能的巨大影響。
- **對抗輸入**：**McIlroy** 展示了如何打造「殺手對手（killer adversary）」，動態構造出讓幾乎所有確定性 Quicksort 實作都退化為 $\Theta(n^2)$ 的輸入陣列。

> **原文引用（PDF p.283）**
> "Quicksort was invented by Hoare [219], and his version of PARTITION appears in Problem 7-1. Bentley [51, p. 117] attributes the PARTITION procedure given in Section 7.1 to N. Lomuto."

> **原文引用（PDF p.283）**
> "McIlroy [323] shows how to engineer a “killer adversary” that produces an array on which virtually any implementation of quicksort takes Θ(n2) time."

---

## 精選習題／思考題

- **Exercise 7.1-2 & 7.2-2**（PDF p.261, 266）：當所有元素值都相同時，`PARTITION` 會回傳什麼 `q`？此時 `QUICKSORT` 的執行時間為何？如何修改使其回傳 $\lfloor (p+r)/2 \rfloor$？（直擊 Lomuto 遇到大量重複值的致命弱點。）
- **Exercise 7.2-4**（PDF p.266）：銀行將幾乎依支票編號有序的交易紀錄重新排序時，為何 `INSERTION-SORT` 往往能打敗確定版 `QUICKSORT`？
- **Exercise 7.4-5**（PDF p.275–276）：遞迴粗化（coarsening the recursion）——子陣列小於 $k$ 時改用插入排序，推導期望時間 $O(nk + n \lg(n/k))$，並思考理論與實務上如何挑選 $k$。
- **Problem 7-1（Hoare partition correctness）**（PDF p.276–277）：完整證明 Hoare 雙向分割不會越界、回傳 $p \le j < r$、左右分區合法，並改寫呼叫它的 `QUICKSORT`。
- **Problem 7-2 & 7-5（重複元素三路切分 & 堆疊深度上界）**（PDF p.277–278, 280–281）：實作 $\Theta(r-p)$ 的三路切分 `PARTITION'` 以消除元素互異假設；並修改 `TRE-QUICKSORT` 使最壞堆疊深度降為 $\Theta(\lg n)$。

---

## 我的整理：本章帶走的 5 句話

1. **Quicksort 把工夫全壓在 `PARTITION`**：分治的 Divide 階段花 $\Theta(n)$ 就地重排，Conquer 遞迴兩側，Combine 零成本。
2. **最壞 $\Theta(n^2)$ 來自持續偏斜，但平均極具韌性**：已排序陣列會擊垮固定端點樞軸；但只要維持任意常數比例（哪怕 9:1）或好壞交替，複雜度依然守住 $O(n \lg n)$。
3. **隨機化挑樞軸是廉價的保險**：只多 3 行程式碼，就把效能保證從「假設輸入隨機」轉成「對任何輸入都有 $\Theta(n \lg n)$ 期望時間」。
4. **期望 $O(n \lg n)$ 證明的核心是「名次區間的首顆樞軸」**：$z_i$ 與 $z_j$ 比較機率精確等於 $2/(j-i+1)$，靠期望線性性與調和級數一舉收斂。
5. **工程版 Quicksort 不止正文那十行**：Hoare 雙向分割、三路切分處理重複值、尾遞迴先處理較小側壓住 $O(\lg n)$ 棧深、三數取中與小陣列切插入排序，才是實戰全貌。

---

## 知識樹定位與對應

- **知識樹位置**：`Ch.2 Getting Started（分治法與 Loop Invariant）` + `Ch.4 Divide-and-Conquer（代入法與 Master Theorem）` + `Ch.5 Probabilistic Analysis（指示隨機變數與隨機演算法）` → **本章 `Ch.7 Quicksort`** → `Ch.8 Sorting in Linear Time`（比較排序 $\Omega(n \lg n)$ 決策樹下界）+ `Ch.9 Medians and Order Statistics`（直接複用 `RANDOMIZED-PARTITION` 打造期望線性時間的 `RANDOMIZED-SELECT`）
- **另一本書對應**：[Thareja 第 14 章 Searching and Sorting](../thareja/ch14-searching-and-sorting.md)（14.11 Quick Sort）
  - **關鍵差異**：Thareja 14.11 以最左元素為樞軸並採雙向 `loc/left/right` 交替掃描，點到隨機化與最壞 $O(n^2)$ 概念但未作機率證明；CLRS 第 7 章正文採單向 Lomuto `PARTITION`（把原版 Hoare 放在 Problem 7-1），並完整展開 9:1 遞迴樹直覺、代入法最壞證明、指示隨機變數期望 $O(n \lg n)$ 嚴謹證明，以及三路切分與 $\Theta(\lg n)$ 棧深改造。
- **本專案實作對應**：[12-quick-sort/README.md](../../12-quick-sort/README.md)（包含 Lomuto 與 Hoare 分割、固定與隨機樞軸、三路切分、尾遞迴先處理較小側以保 $O(\lg n)$ 棧深，以及 Quickselect 與 4 題 LeetCode 實戰）
