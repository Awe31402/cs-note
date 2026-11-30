# 第 6 章：Heapsort（堆積排序）

> 對應原書 PDF p.229–254｜**完整版**

## 這章在幹嘛

這章同時完成兩件大事：一是提出結合 Merge Sort（最壞 $O(n \lg n)$）與 Insertion Sort（原地排序 in-place）兩者優點的 **Heapsort**；二是引出一個核心演算法設計技巧——**用資料結構（Heap）來管理資訊**。

整章的推進非常緊密，是一條從結構到應用的五步鏈：

1. **定義 Heap（6.1）**：把陣列視作「幾乎完全二元樹」，定義 max-heap／min-heap 性質
2. **維護性質 `MAX-HEAPIFY`（6.2）**：單點下沉修復，$O(\lg n)$
3. **線性建堆 `BUILD-MAX-HEAP`（6.3）**：由下而上呼叫 `MAX-HEAPIFY`，用 Loop Invariant 證正確性、用級數收斂證出驚人的 **$O(n)$**
4. **就地排序 `HEAPSORT`（6.4）**：建堆後反覆把根換到尾端並縮堆，總時間 $O(n \lg n)$
5. **優先佇列 Priority Queue（6.5）**：把 Heap 變成動態集合，深入探討實務上最容易被忽略的「**物件與陣列索引映射（handles / hash table）**」問題

---

## 重點 1：Heapsort 的定位與「Heap」的術語澄清

開場先定位 Heapsort 在排序家族中的位置：

> **原文引用（PDF p.229）**
> "Like merge sort, but unlike insertion sort, heapsort's running time is O(n lg n). Like insertion sort, but unlike merge sort, heapsort sorts in place: only a constant number of array elements are stored outside the input array at any time. Thus, heapsort combines the better attributes of the two sorting algorithms we have already discussed."

作者也特地釐清一個工程師常混淆的命名衝突：

> **原文引用（PDF p.229）**
> "The term 'heap' was originally coined in the context of heapsort, but it has since come to refer to 'garbage-collected storage,' such as the programming languages Java and Python provide. Please don't be confused. The heap data structure is not garbage-collected storage."

**要記住的觀點**：Heapsort 同時拿到「最壞 $O(n \lg n)$」與「原地 $O(1)$ 額外空間」；而這裡的 Heap 是樹狀資料結構，與記憶體配置的 heap memory 完全無關。

---

## 重點 2：Binary Heap 定義、雙長度概念與位元位移索引

CLRS 把 **(binary) heap** 定義成一個陣列物件 `A[1 : n]`，可視為**幾乎完全二元樹（nearly complete binary tree）**：除最底層由左向右填滿外，其餘每一層都全滿。

這裡有一個實作 `HEAPSORT` 時極關鍵的區分——陣列有兩個大小屬性：
- **`n`（陣列長度）**：陣列實際配置的總格數
- **`A.heap-size`（堆積大小）**：目前屬於有效 heap 的元素數（$0 \le \text{A.heap-size} \le n$），只有 `A[1 : A.heap-size]` 算有效堆積元素

> **原文引用（PDF p.230）**
> "That is, although A[1 : n] may contain numbers, only the elements in A[1 : A.heap-size], where 0 ≤ A.heap-size ≤ n, are valid elements of the heap."

![CLRS Max-Heap 的雙重檢視：幾乎完全二元樹 vs. 1-based 陣列](images/ch06-heap-array-tree.png)

1-based 索引公式（PDF p.230–231）在硬體上可直接用**單一機器指令（位元位移）**算出來：

```text
PARENT(i): return floor(i / 2)   // 右移 1 bit
LEFT(i):   return 2i             // 左移 1 bit
RIGHT(i):  return 2i + 1         // 左移 1 bit 再加 1
```

兩種堆積性質（對所有非根節點 $i$）：
- **Max-heap property**：`A[PARENT(i)] >= A[i]` → 最大值在根，用於 **Heapsort**
- **Min-heap property**：`A[PARENT(i)] <= A[i]` → 最小值在根，常用於 **Priority Queue**

節點的**高度（height）**定義為從該節點往下到葉節點的最長簡單路徑邊數；含 $n$ 個元素的 heap 高度為 $\lfloor \lg n \rfloor = \Theta(\lg n)$，這保證基本操作最多走樹高 $O(\lg n)$。

**要記住的觀點**：區分陣列長度 `n` 與 `A.heap-size`，是後面 Heapsort 能在「同一條陣列裡一邊縮堆、一邊存已排序結果」的關鍵設計。

---

## 重點 3：`MAX-HEAPIFY`——單點下沉維護堆積性質

`MAX-HEAPIFY(A, i)` 是整章最核心的修復原語。它有一個**嚴格前置條件**：呼叫時，以 `LEFT(i)` 與 `RIGHT(i)` 為根的兩棵子樹**必須已經是 max-heap**，只有 `A[i]` 本身可能比子節點小。

> **原文引用（PDF p.233）**
> "When it is called, MAX-HEAPIFY assumes that the binary trees rooted at LEFT(i) and RIGHT(i) are max-heaps, but that A[i] might be smaller than its children, thus violating the max-heap property. MAX-HEAPIFY lets the value at A[i] 'float down' in the max-heap so that the subtree rooted at index i obeys the max-heap property."

偽代碼骨架（PDF p.234–235）：

```text
MAX-HEAPIFY(A, i)
 1  l = LEFT(i)
 2  r = RIGHT(i)
 3  if l <= A.heap-size and A[l] > A[i]
 4      largest = l
 5  else largest = i
 6  if r <= A.heap-size and A[r] > A[largest]
 7      largest = r
 8  if largest != i
 9      exchange A[i] with A[largest]
10      MAX-HEAPIFY(A, largest)
```

**複雜度推導（最壞子樹大小為什麼是 $2n/3$？）**（PDF p.235）：
- 每次比較與交換花 $\Theta(1)$，然後遞迴進入其中一棵子樹。
- 當完全二元樹最底層**剛好填滿一半**（左半邊滿、右半邊空）時，左子樹與右子樹最不平衡，此時子樹大小最多達到 $2n/3$。
- 因此遞迴式為：$T(n) \le T(2n/3) + \Theta(1)$。
- 套用 Master Theorem Case 2（第 4 章 Theorem 4.1），解得 $T(n) = O(\lg n)$；若以節點高度 $h$ 表示，則為 **$O(h)$**。

> **原文引用（PDF p.235）**
> "The children's subtrees each have size at most 2n/3 (see Exercise 6.2-2), and therefore we can describe the running time of MAX-HEAPIFY by the recurrence ... The solution to this recurrence, by case 2 of the master theorem (Theorem 4.1 on page 102), is T(n) = O(lg n)."

**要記住的觀點**：記住 `MAX-HEAPIFY` 耗時是 **$O(h)$**（不只 $O(\lg n)$）——這個精細觀點就是下一節把建堆從 $O(n \lg n)$ 壓到 $O(n)$ 的鑰匙。

---

## 重點 4：`BUILD-MAX-HEAP`——由下而上建堆與 Loop Invariant 正確性

陣列後半段 `A[⌊n/2⌋ + 1 : n]` 全是**葉節點**（Exercise 6.1-8），每個單節點天生就是合法的 1-element max-heap。因此建堆只需要對前半段非葉節點，**從下往上（由 `⌊n/2⌋` 遞減到 `1`）** 依序呼叫 `MAX-HEAPIFY`：

```text
BUILD-MAX-HEAP(A, n)
1  A.heap-size = n
2  for i = floor(n/2) downto 1
3      MAX-HEAPIFY(A, i)
```

為什麼一定要 **downto（由大到小）**？CLRS 用標準三段式 **Loop Invariant（迴圈不變量）** 證明（PDF p.237–238）：

> **原文引用（PDF p.237）**
> "At the start of each iteration of the for loop of lines 2–3, each node i + 1, i + 2, ..., n is the root of a max-heap."

- **Initialization（初始）**：剛進迴圈時 $i = \lfloor n/2 \rfloor$，節點 $\lfloor n/2 \rfloor + 1 \dots n$ 全是葉節點，顯然都是合法 max-heap。
- **Maintenance（維持）**：節點 $i$ 的左右子節點編號（$2i, 2i+1$）都**嚴格大於 $i$**，依不變量兩者都已是 max-heap 的根——剛好滿足 `MAX-HEAPIFY(A, i)` 的前置條件！執行完後節點 $i$ 也成為 max-heap 的根，不變量往前擴展一格。
- **Termination（終止）**：迴圈結束時 $i = 0$，代表節點 $1, 2, \dots, n$ 全都是 max-heap 的根，特別是根節點 `1`。

**要記住的觀點**：由大到小遍歷不是習慣，而是為了在呼叫 `MAX-HEAPIFY(A, i)` 的那一刻，精準滿足「左右子樹都已是 max-heap」的前置條件。

---

## 重點 5：為什麼 `BUILD-MAX-HEAP` 是 $O(n)$ 而不是 $O(n \lg n)$？

粗估法會說：呼叫 $O(n)$ 次 `MAX-HEAPIFY`，每次 $O(\lg n)$，總共 $O(n \lg n)$。這沒錯，但太鬆了！

> **原文引用（PDF p.239）**
> "We can derive a tighter asymptotic bound by observing that the time for MAX-HEAPIFY to run at a node varies with the height of the node in the tree, and that the heights of most nodes are small."

**證明的核心直覺（三個關鍵事實）**（PDF p.239）：
1. 高度為 $h$ 的節點，呼叫 `MAX-HEAPIFY` 只花 $O(h)$（葉節點 $h=0$ 根本不用動，倒數第二層 $h=1$ 最多換一次）。
2. 在 $n$ 個元素的 heap 裡，高度為 $h$ 的節點**最多只有 $\lceil n / 2^{h+1} \rceil$ 個**（高度越高，節點數指數衰減）。
3. 第 4 版用一個極乾淨的放縮：因為 $0 \le h \le \lfloor \lg n \rfloor$ 時 $\lceil n / 2^{h+1} \rceil \ge 1/2$，而對任何 $x \ge 1/2$ 都有 $\lceil x \rceil \le 2x$，所以 $\lceil n / 2^{h+1} \rceil \le n / 2^h$。

把所有高度加總起來：

$$\sum_{h=0}^{\lfloor \lg n \rfloor} \left\lceil \frac{n}{2^{h+1}} \right\rceil O(h) = O\!\left(n \sum_{h=0}^{\infty} \frac{h}{2^h}\right) = O(n \cdot 2) = O(n)$$

（利用無窮級數 $\sum_{h=0}^{\infty} h x^h = \frac{x}{(1-x)^2}$ 代入 $x = 1/2$ 收斂到常數 $2$。）同理，`BUILD-MIN-HEAP` 也是線性時間 $O(n)$。

**要記住的觀點**：大多數節點集中在樹底、高度極小；只有極少數靠近根的節點要走比較遠。指數遞減的節點數壓過線性增長的高度，級數收斂出 $O(n)$。

---

## 重點 6：`HEAPSORT` 演算法與原地排序機制

建好 max-heap 後，最大值一定在 `A[1]`。`HEAPSORT` 把 `A[1]` 與堆積尾端 `A[i]` 交換，把尾端那一格「切出堆積」（`A.heap-size` 減 1），再對新的根呼叫一次 `MAX-HEAPIFY(A, 1)` 即可（PDF p.240–241）：

```text
HEAPSORT(A, n)
1  BUILD-MAX-HEAP(A, n)
2  for i = n downto 2
3      exchange A[1] with A[i]
4      A.heap-size = A.heap-size - 1
5      MAX-HEAPIFY(A, 1)
```

陣列狀態在迴圈進行中永遠切分清楚（見 Exercise 6.4-2 的 Loop Invariant，PDF p.243）：

![HEAPSORT 原地排序迴圈不變量](images/ch06-heapsort-invariant.png)

**複雜度**：1 次 `BUILD-MAX-HEAP`（$O(n)$）+ $n-1$ 次 `MAX-HEAPIFY`（每次 $O(\lg n)$）= **$O(n \lg n)$**。

> **原文引用（PDF p.242）**
> "The HEAPSORT procedure takes O(n lg n) time, since the call to BUILD-MAX-HEAP takes O(n) time and each of the n – 1 calls to MAX-HEAPIFY takes O(lg n) time."

作者在 6.5 節開頭也誠實點出理論與實務的落差：

> **原文引用（PDF p.243）**
> "Therefore, heapsort is asymptotically optimal among comparison-based sorting algorithms. Yet, a good implementation of quicksort, presented in Chapter 7, usually beats it in practice. Nevertheless, the heap data structure itself has many uses."

**要記住的觀點**：Heapsort 是漸近最優的原地比較排序（最壞也保證 $O(n \lg n)$），但實務上常輸給 Quicksort；Heap 結構最大的日常價值其實在下一節的 Priority Queue。

---

## 重點 7：Priority Queue 介面與兩種核心應用

**Priority Queue（優先佇列）** 維護一個集合 $S$，每個元素帶有一個鍵值（key）。支援四個標準操作（以 max-priority queue 為例，PDF p.244）：

| 操作 | 功能 | 實作程序 | 時間複雜度（不含映射開銷） |
|---|---|---|---|
| `MAXIMUM(S)` | 回傳最大鍵值元素 | `MAX-HEAP-MAXIMUM` | $\Theta(1)$ |
| `EXTRACT-MAX(S)` | 移除並回傳最大鍵值元素 | `MAX-HEAP-EXTRACT-MAX` | $O(\lg n)$ |
| `INCREASE-KEY(S, x, k)` | 將元素 $x$ 的鍵值提高至 $k$ | `MAX-HEAP-INCREASE-KEY` | $O(\lg n)$ |
| `INSERT(S, x, k)` | 插入帶鍵值 $k$ 的元素 $x$ | `MAX-HEAP-INSERT` | $O(\lg n)$ |

書中給出兩個經典應用對應（PDF p.244）：
- **Max-priority queue**：多人共享電腦的**工作排程器（job scheduler）**——隨時插入新工作，每次挑優先度最高的執行。
- **Min-priority queue**：**事件驅動模擬器（event-driven simulator）**（以事件發生時間當 key，每次 `EXTRACT-MIN` 取出最近事件），以及後續第 21 章 Prim MST 與第 22 章 Dijkstra 最短路徑（重度依賴 `DECREASE-KEY`）。

---

## 重點 8：CLRS 4e 的工程亮點——應用物件與 Heap 陣列索引的雙向映射

這一段是第 4 版特別強化、而且面試與實務中**最常被忽略的關鍵細節**（PDF p.245–246）：

當你呼叫 `INCREASE-KEY(S, x, k)` 時，呼叫端手上拿的是**應用物件 `x`**，但 Heap 存在陣列裡且元素會隨著 swap 到處搬家——**你怎麼知道物件 `x` 此刻在陣列的哪個 index `i`？**

CLRS 提出兩種設計方案並分析取捨：

1. **Handles（不透明控制碼，存於物件與堆積兩端）**：
   - 在應用物件內藏一個對外不透明的 handle，記錄它目前在 heap 陣列中的 index；每當 heap 搬動元素，同步更新該 handle。
   - **優點**：映射開銷最壞也是 **$O(1)$**。
   - **缺點**：應用物件本身必須多帶一個欄位（侵入式設計）。
2. **在 Priority Queue 內部維護映射表（例如 Hash Table）**：
   - 在 PQ 內部用雜湊表記錄 `object -> array index`。
   - **優點**：完全封裝在 PQ 內，應用物件不用改任何欄位。
   - **缺點**：額外維護成本，雜湊表期望時間 $O(1)$，但最壞可能退化到 $\Theta(n)$。

> **原文引用（PDF p.245）**
> "Because heap elements change locations within the array during heap operations, an actual implementation of the priority queue, upon relocating a heap element, must also update the array indices in the corresponding handles."

> **原文引用（PDF p.245）**
> "As an alternative to incorporating handles in application objects, you can store within the priority queue a mapping from application objects to array indices in the heap... One option for the mapping is a hash table (see Chapter 11)."

**要記住的觀點**：Heap 支援 $O(\lg n)$ `INCREASE-KEY` / `DECREASE-KEY` 的前提，是你必須在 $O(1)$ 內從物件找到它的陣列索引（靠 handle 或 hash table），否則光找位置就退化成 $O(n)$。

---

## 重點 9：Priority Queue 四大操作的實作技巧

在優先佇列實作中，陣列元素 `A[i]` 存的是指向物件的指標，比較依據是 `A[i].key`（PDF p.246–248）：

- **`MAX-HEAP-MAXIMUM(A)`**：檢查 `A.heap-size < 1`（underflow），直接回傳 `A[1]` → $\Theta(1)$。
- **`MAX-HEAP-EXTRACT-MAX(A)`**：取出 `A[1]` → 把尾端 `A[A.heap-size]` 搬到 `A[1]` → 縮減 `A.heap-size` → 呼叫 `MAX-HEAPIFY(A, 1)` → $O(\lg n)$。
- **`MAX-HEAP-INCREASE-KEY(A, x, k)`**：驗證 `k >= x.key` → 更新 `x.key = k` → 找到索引 `i` → 沿著往根的路徑反覆跟父節點比較並交換（上浮，結構類似 Insertion Sort 的內層迴圈）→ $O(\lg n)$。
- **`MAX-HEAP-INSERT(A, x, n)`**：先檢查 overflow，把新節點塞到尾端，**故意先設 `x.key = -∞`**，再複用 `MAX-HEAP-INCREASE-KEY(A, x, k)` 把它拉回正確鍵值並上浮！

```text
MAX-HEAP-INCREASE-KEY(A, x, k)
1  if k < x.key
2      error "new key is smaller than current key"
3  x.key = k
4  find the index i in array A where object x occurs
5  while i > 1 and A[PARENT(i)].key < A[i].key
6      exchange A[i] with A[PARENT(i)]   // 同時更新物件與索引的映射
7      i = PARENT(i)

MAX-HEAP-INSERT(A, x, n)
1  if A.heap-size == n
2      error "heap overflow"
3  A.heap-size = A.heap-size + 1
4  k = x.key;  x.key = -infinity
5  A[A.heap-size] = x                    // 並建立 x -> A.heap-size 映射
6  MAX-HEAP-INCREASE-KEY(A, x, k)
```

> **原文引用（PDF p.247）**
> "It then expands the max-heap by adding to the tree a new leaf whose key is –∞. Then it calls MAX-HEAP-INCREASE-KEY to set the key of this new element to its correct value and maintain the max-heap property."

（為什麼要先設 $-\infty$？見 Exercise 6.5-5：確保新葉節點暫時滿足 max-heap 性質，且保證滿足 `MAX-HEAP-INCREASE-KEY` 的 `k >= x.key` 檢查。）

**要記住的觀點**：`EXTRACT-MAX` 靠下沉（`MAX-HEAPIFY`），`INCREASE-KEY` 與 `INSERT` 靠上浮；用「先設 $-\infty$ 再 `INCREASE-KEY`」讓插入直接複用既有邏輯。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 6 章末的 *Chapter Notes*（PDF p.253–254）交代了堆積的歷史起源與進階家族地圖：

- **起源**：**Williams**（1964）發明了 Heapsort 以及用 Heap 實作 Priority Queue；**Floyd**（1964）提出了 $O(n)$ 的 `BUILD-MAX-HEAP`；**Schaffer 與 Sedgewick** 分析出 Heapsort 最佳情況約移動 $(n/2)\lg n$ 次、平均約 $n \lg n$ 次。
- **更進階的優先佇列家族**：
  - **Fibonacci Heaps**（Fredman & Tarjan）：`INSERT` 與 `DECREASE-KEY` 降到攤還 $O(1)$；**Strict Fibonacci Heaps**（Brodal 等）更做到最壞時間 $O(1)$。
  - **van Emde Boas Trees**：若鍵值是 $\{0, \dots, n-1\}$ 的唯一整數，全部操作降到 $O(\lg \lg n)$。
  - **Radix Heaps（單調優先佇列）**：當連續 `EXTRACT-MIN` 結果單調遞增（例如 Dijkstra 演算法）且鍵值為 $1 \dots C$ 的整數時，可再壓低時間界線。

> **原文引用（PDF p.253）**
> "The heapsort algorithm was invented by Williams [456], who also described how to implement a priority queue with a heap. The BUILD-MAX-HEAP procedure was suggested by Floyd [145]."

> **原文引用（PDF p.253）**
> "An important special case of priority queues occurs when the sequence of EXTRACT-MIN operations is monotone, that is, the values returned by successive EXTRACT-MIN operations are monotonically increasing over time. This case arises in several important applications, such as Dijkstra's single-source shortest-paths algorithm..."

---

## 精選習題／思考題

- **Exercise 6.2-6**（PDF p.236）：把遞迴版 `MAX-HEAPIFY` 改寫成迴圈（iterative）版本以消除遞迴開銷。
- **Exercise 6.4-3 & ★ 6.4-5**（PDF p.243）：當輸入已經正序、反序，或所有元素互異時，Heapsort 的最佳／最壞時間依然是 $\Omega(n \lg n)$ 嗎？（考驗是否真的懂 Heapsort 不會因已排序而加速。）
- **Exercise 6.5-11**（PDF p.251）：用 min-heap 在 $O(n \lg k)$ 時間內合併 $k$ 條已排序串列（對應經典面試題 Merge k Sorted Lists）。
- **Problem 6-1（Building a heap using insertion）**（PDF p.251）：比較由下而上的 `BUILD-MAX-HEAP` 與逐一插入的 `BUILD-MAX-HEAP'`——兩者產生的 heap 一定一樣嗎？並證明逐一插入最壞需要 $\Theta(n \lg n)$。
- **Problem 6-2（Analysis of $d$-ary heaps）**（PDF p.251–252）：把二元推廣到 $d$ 元堆積，分析樹高 $\Theta(\log_d n)$、Extract-Max（$O(d \log_d n)$）與 Insert／Increase-Key（$O(\log_d n)$）的權衡。

---

## 我的整理：本章帶走的 5 句話

1. **Heap 是用陣列偽裝的完全二元樹**：沒有指標、用位元運算找親子，靠 `A.heap-size` 區分「有效堆積區」與「已排好尾區」。
2. **兩大動作決定一切**：下沉（`MAX-HEAPIFY`，用於建堆、排序、Extract-Max）與上浮（`INCREASE-KEY`，用於改鍵與 Insert），都只走一條樹高路徑 $O(\lg n)$。
3. **由下而上建堆只要 $O(n)$**：因為絕大多數節點靠近底部、高度很小，加總級數 $\sum h/2^h$ 收斂到常數；這比逐一插入的 $O(n \lg n)$ 嚴格更優。
4. **Heapsort 是理論最優的原地排序，但實務王者是 Priority Queue**：Heapsort 最壞也保證 $O(n \lg n)$ 與 $O(1)$ 空間，而 Min-Priority Queue 則是 Huffman、Prim、Dijkstra 的核心引擎。
5. **實作 `INCREASE-KEY`/`DECREASE-KEY` 別忘了索引映射**：沒有 handle 或 hash table 記錄「物件 → 陣列 index」，$O(\lg n)$ 降鍵就會被找元素拖垮成 $O(n)$。

---

## 知識樹定位與對應

- **知識樹位置**：`Ch.2 Getting Started（Loop Invariant）` + `Ch.4 Divide-and-Conquer（Master Theorem）` → **本章 `Ch.6 Heapsort`** → `Ch.7 Quicksort` / `Ch.8 Linear-Time Sorting`（比較排序下界）+ `Ch.15 Greedy（Huffman）` + `Ch.21 MST（Prim）` + `Ch.22 Shortest Paths（Dijkstra）` + `Ch.16 Amortized Analysis`（Fibonacci Heap 背景）
- **另一本書對應**：[Thareja 第 12 章 Heaps](../thareja/ch12-heaps.md)
  - **關鍵差異**：CLRS 第 6 章專注把 **Binary Heap** 講透（$O(n)$ 建堆證明、就地 `HEAPSORT`、Priority Queue 的 handle/hash table 索引映射）；Thareja 第 12 章的 Binary Heap 建堆採逐一插入 $O(n \log n)$（對應 CLRS Problem 6-1），但額外詳細展開了 **Binomial Heap** 與 **Fibonacci Heap** 的完整演算法與逐步範例（CLRS 4e 僅於 Chapter Notes 簡介）。
- **本專案實作對應**：[13-heap/README.md](../../13-heap/README.md)（含 0-based C 實作 `heap.c`、`test_heap.c` 驗證 CLRS Fig. 6.3 與 Thareja Example 12.2，以及 5 題 LeetCode 題解）
