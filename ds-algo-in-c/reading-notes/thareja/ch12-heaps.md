# 第 12 章：Heaps（堆積）

> 對應原書 p.361–382（PDF p.375–396，換算：`PDF 頁 = 書頁 + 14`）｜**完整版**

## 這章在幹嘛

這章系統性地介紹三種「堆積（Heap）」資料結構，目標是回答：**如何有效率地實作優先佇列（Priority Queue），並在合併（Union）與降鍵（Decrease Value）頻繁的圖論演算法中進一步壓低時間複雜度？**

整章的骨架分成三級演進，從簡單到進階：

1. **Binary Heap（二元堆積，12.1）**：用陣列存的完全二元樹，支援 $O(\log n)$ 插入與刪除最大值，實作最簡單、最省空間
2. **Binomial Heap（二項式堆積，12.2）**：由一組二項式樹組成的森林，把兩個 heap 的合併（Union）從 $O(n)$ 降到 $O(\log n)$
3. **Fibonacci Heap（費氏堆積，12.3）**：放寬結構約束並採「延遲整理」策略，讓插入、合併、降鍵的攤還時間全部壓到 $O(1)$
4. **三者比較與應用（12.4–12.5）**：橫向對照操作複雜度，點出 Heapsort、Selection、Prim／Dijkstra 等核心應用

---

## 重點 1：Binary Heap 的定義與陣列表示法

**Binary Heap（二元堆積）** 是一棵**完全二元樹（complete binary tree）**，每個節點都滿足**堆積性質（heap property）**。它分成兩種：

- **Max-heap（最大堆積）**：每個父節點的值都 $\ge$ 左右子節點，最大值永遠在根
- **Min-heap（最小堆積）**：每個父節點的值都 $\le$ 左右子節點，最小值永遠在根

> **原文引用（p.361）**
> "A binary heap is a complete binary tree in which every node satisfies the heap property which states that: If B is a child of A, then key(A) ≥ key(B)"

因為是完全二元樹（除最後一層外全都填滿），所有元素可以直接**連續存在 1-based 陣列**裡，完全不需要指標：

- 節點位置為 `i` → 左子節點在 `2i`、右子節點在 `2i + 1`、父節點在 `i / 2`
- 樹高為 $\log_2 n$

> **原文引用（p.362）**
> "A binary heap is a useful data structure in which elements can be added randomly but only the element with the highest value is removed in case of max heap and lowest value in case of min heap. A binary tree is an efficient data structure, but a binary heap is more space efficient and simpler."

書中也提到堆積的別名：**partially ordered trees（部分有序樹）**——它只保證父子之間的大小關係，不保證兄弟或整棵樹完全排序。

**要記住的觀點**：Binary Heap 靠「完全二元樹」省掉所有指標，用算術索引換取極高的空間效率與實作簡潔度。

---

## 重點 2：Binary Heap 的插入與建堆（以及本書 $O(n \log n)$ 建堆法）

對一個已有 $n$ 個元素的 max-heap 插入新值，分兩步（p.362）：

1. **放底端**：把新值放到陣列尾端（維持完全二元樹形狀，但暫時可能破壞 heap property）
2. **往上浮（rise）**：反覆跟父節點比較；若比父節點大就交換，直到合法或到達根節點

核心演算法骨架（整理自 Fig. 12.7，p.363，1-based）：

```text
N = N + 1; POS = N; HEAP[N] = VAL
while POS > 1:
    PAR = POS / 2
    if HEAP[POS] <= HEAP[PAR]:
        break
    swap(HEAP[POS], HEAP[PAR])
    POS = PAR
```

作者在分析插入與建堆複雜度時，提出一個直覺解釋：

> **原文引用（p.363）**
> "The complexity of this algorithm in the average case is O(1). This is because a binary heap has O(log n) height. Since approximately 50% of the elements are leaves and 75% are in the bottom two levels, the new element to be inserted will only move a few levels upwards to maintain the heap."

而對最壞情況與建堆（把 `n` 個元素用迴圈逐一插入）：

> **原文引用（p.364）**
> "In the worst case, insertion of a single value may take O(log n) time and, similarly, to build a heap of n elements, the algorithm will execute in O(n log n) time."

（註：本章只介紹「逐一插入」建堆法，未提由下往上的 $O(n)$ 建堆法。）

**要記住的觀點**：插入是「尾端加入 → 往上浮」；若用迴圈逐一插入 $n$ 個元素來建堆，最壞時間是 $O(n \log n)$。

---

## 重點 3：Binary Heap 的刪除（永遠只刪根節點）

Binary Heap 的刪除固定發生在**根節點**（取出最大值或最小值），分三步（p.364）：

1. 用**最後一個節點**的值覆蓋根節點（保住完全二元樹形狀）
2. 刪除最後一個節點（`N = N - 1`）
3. **往下沉（sink down）**：反覆把該節點與**兩個子節點中較大的那個**交換，直到它大於等於左右子節點或到達底部

核心演算法骨架（整理自 Fig. 12.10，p.364，1-based）：

```text
LAST = HEAP[N]; N = N - 1
PTR = 1; LEFT = 2; RIGHT = 3
HEAP[PTR] = LAST
while LEFT <= N:
    if HEAP[PTR] >= HEAP[LEFT] and HEAP[PTR] >= HEAP[RIGHT]:
        break
    if HEAP[RIGHT] <= HEAP[LEFT]:
        swap(HEAP[PTR], HEAP[LEFT]); PTR = LEFT
    else:
        swap(HEAP[PTR], HEAP[RIGHT]); PTR = RIGHT
    LEFT = 2 * PTR; RIGHT = LEFT + 1
```

> **原文引用（p.364）**
> "Sink down the new root node's value so that H satisfies the heap property. In this step, interchange the root node's value with its child node's value (whichever is largest among its children)."

**要記住的觀點**：刪除是「尾端頂替根 → 往下沉，每次跟較大的子節點換」，時間複雜度為 $O(\log n)$。

---

## 重點 4：用 Binary Heap 實作 Priority Queue

書中將優先佇列比喻成一個「裝滿優先權的袋子（bag of priorities）」：任何優先權都能放進去，但每次只拿走最高優先權的那個（Fig. 12.11，p.365）。

作者拿線性陣列對比 Binary Heap：

> **原文引用（p.365）**
> "Though we can easily implement priority queues using a linear array, but we should first consider the time required to insert an element in the array and then sort it. We need O(n) time to insert an element and at least O(n log n) time to sort the array. Therefore, a better way to implement a priority queue is by using a binary heap which allows both enqueue and dequeue of elements in O(log n) time."

**要記住的觀點**：Binary Heap 把 Priority Queue 的 `enqueue` 與 `dequeue` 平衡在穩定的 $O(\log n)$。

---

## 重點 5：Binomial Tree 與 Binomial Heap 的結構

如果要頻繁**合併兩個 Heap**，Binary Heap 得花 $O(n)$ 重建。**Binomial Heap（二項式堆積）** 正是為了加速合併而設計，它是由多棵 **Binomial Tree（二項式樹）** 組成的集合。

**Binomial Tree $B_i$（階數 order 為 $i$）的遞迴定義**（p.365）：
- $B_0$ 只有 1 個節點
- $B_i$ 由兩棵 $B_{i-1}$ 連結而成：把其中一棵的根接成另一棵根的最左子節點
- 因此 $B_i$ 根的子節點依序是 $B_{i-1}, B_{i-2}, \dots, B_1, B_0$
- **$B_i$ 共有 $2^i$ 個節點，樹高為 $i$**

![Binomial Trees 二項式樹遞迴結構](images/ch12-binomial-trees.png)

**Binomial Heap $H$ 必須滿足兩個性質**（p.365–366）：

> **原文引用（p.365）**
> "A binomial heap H is a collection of binomial trees that satisfy the following properties:
> • Every binomial tree in H satisfies the minimum heap property (i.e., the key of a node is either greater than or equal to the key of its parent).
> • There can be one or zero binomial trees for each order including zero order."

這條「每個階數最多一棵樹」的規則對應二進位表示法（例如 13 個節點 $= 1101_2$，就由 $B_3, B_2, B_0$ 組成），因此：

> **原文引用（p.366）**
> "The second property, on the other hand, implies that a binomial heap H having N nodes contains at most log(N + 1) binomial trees."

**節點鏈結表示法（Left-Child Right-Sibling）**（p.366）：每個節點存 `Val`、`Degree`（子節點數），外加三個指標 `P[N]`（父）、`Child[N]`（最左子）、`Sibling[N]`（右鄰兄弟）。所有樹的根以 `Sibling` 串成單向鏈結串列（root list），依 `Degree` 遞增排列，由 `Head[H]` 指向開頭。

**要記住的觀點**：Binomial Heap 的根串列就像二進位數字——$n$ 個節點最多只有 $\log(n+1)$ 棵樹，這直接決定了所有操作都是 $O(\log n)$。

---

## 重點 6：Binomial Heap 的核心——Union（進位式合併）

在 Binomial Heap 裡，**`Union_Binomial-Heap(H1, H2)` 是幾乎所有操作（插入、取出最小值）的底層引擎**。

先看 $O(1)$ 的子程序 `Link_Binomial-Tree(Y, Z)`（Fig. 12.17，p.367）：把兩棵同階數 $B_{i-1}$ 的樹合併成一棵 $B_i$，讓較小鍵值的根 `Z` 成為 `Y` 的父節點，`Y` 插到 `Z` 的最左子節點，`Degree[Z]` 加 1。

接著 `Union_Binomial-Heap(H1, H2)` 分兩階段（p.368）：
1. **合併根串列（`Merge_Binomial-Heap`）**：像 Merge Sort 合併兩條已排序串列一樣，把 $H_1, H_2$ 的根依 `Degree` 單調遞增串在一起，耗時 $O(\log n)$。
2. **掃描並消除重複階數**：用三個指標 `PREV`、`PTR`、`NEXT` 走訪合併後的根串列，處理三種情況：
   - **情況 1**：`Degree[PTR] != Degree[NEXT]` → 階數不同，直接往前移
   - **情況 2**：連續三個根同階（`Degree[PTR] == Degree[NEXT] == Degree[Sibling[NEXT]]`）→ 先不動，往前移一步（留待下一輪合併後面兩個，維持遞增序，就像二進位加法 $1+1+1$ 保留一個 1、進位一個 1）
   - **情況 3**：恰好兩個根同階 → 比較 `Val[PTR]` 與 `Val[NEXT]`，鍵值小者當父節點，呼叫 `Link_Binomial-Tree` 合併成高一階的樹

> **原文引用（p.368）**
> "The running time of Union_Binomial-Heap() can be given as O(log n), where n is the total number of nodes in binomial heaps H1 and H2."

**要記住的觀點**：合併兩個 Binomial Heap 在本質上就是**二進位加法**，同階樹相加就連結並「進位」到下一階，全程 $O(\log n)$。

---

## 重點 7：Binomial Heap 的其他操作（全建構在 Union 與上浮之上）

只要有了 $O(\log n)$ 的 `Union`，其餘操作都非常乾淨（p.366–372）：

- **Find Min（`Min_Binomial-Heap`）**：掃過所有根找最小值。最多 $\log(n+1)$ 個根 → $O(\log n)$。
- **Insert（`Insert_Binomial-Heap`）**：建一個只有單一節點 $x$ 的臨時 heap $H'$，呼叫 `Union(H, H')` → $O(\log n)$。
- **Extract Min（`Min-Extract_Binomial-Heap`）**：
  1. 找出最小根 $R$ 並從 $H$ 的根串列移除
  2. 把 $R$ 的子節點串列**反轉順序**（原本是 $B_{k-1} \to \dots \to B_0$，反轉後剛好變成階數遞增的合法 Binomial Heap $H'$）
  3. 呼叫 `Union(H, H')` → $O(\log n)$
- **Decrease Value（`Binomial-Heap_Decrease_Val`）**：把節點值改小後，若小於父節點就與父節點交換鍵值一路往上浮；最大深度 $\log n$ → $O(\log n)$。
- **Delete Node（`Binomial-Heap_Delete-Node`）**：兩行搞定——先把該節點降成 $-\infty$（浮到某棵樹的根），再呼叫 `Min-Extract_Binomial-Heap` → $O(\log n)$。

> **原文引用（p.372）**
> "The Binomial-Heap_Delete-Node procedure sets the value of x to -∞, which is a unique minimum value in the entire binomial heap. The Binomial-Heap_Decrease_Val algorithm bubbles this key upto a root and then this root is removed from the heap by making a call to the Min-Extract_Binomial-Heap procedure."

**要記住的觀點**：Binomial Heap 幾乎所有操作都是 `Union` 的變形，其中「刪任一節點 = 降成 $-\infty$ + Extract-Min」是堆結構的經典通用技巧。

---

## 重點 8：Fibonacci Heap 的動機與結構（用「懶惰」換取 $O(1)$）

圖論演算法（如 Dijkstra、Prim）常會對每條邊呼叫一次 `Decrease-Value`，遠多於 `Extract-Min` 次數。**Fibonacci Heap（費氏堆積）** 正是針對這種場景，放寬樹形限制，把不涉及刪除的操作壓到**攤還（amortized）$O(1)$**。

> **原文引用（p.373）**
> "Fibonacci heaps which support the same operations but have the advantage that operations that do not involve deleting an element run in O(1) amortized time. So, theoretically, Fibonacci heaps are especially desirable when the number of extract-minimum and delete operations is small relative to the number of other operations performed. This situation arises in many applications, where algorithms for graph problems may call the decrease-value once per edge. However, the programming complexity of Fibonacci heaps makes them less desirable to use."

**核心設計哲學**：

> **原文引用（p.374）**
> "The underlying principle of operations on Fibonacci heaps is to delay the work as long as possible."

**資料結構細節**（p.373–374）：
- 由一組**無序（unordered）**且滿足 min-heap 性質的樹組成
- 根串列（root list）與每個節點的子節點串列（child list）都採**環狀雙向鏈結串列（circular doubly linked list）**——確保刪除節點與串接兩條串列都是 $O(1)$
- 維護指標 `min[H]` 直接指向最小根，並記錄總節點數 `n[H]`
- 每個節點除 `Parent`、`Child`、`Left`、`Right`、`Degree` 外，多一個關鍵布林欄位 **`mark[x]`**：標記「節點 $x$ 自從成為別人子節點後，是否已經失去過一個子節點」

![Fibonacci Heap 結構與 Cascading Cut 機制](images/ch12-fibonacci-structure.png)

**要記住的觀點**：Fibonacci Heap 的祕訣是「能拖就拖」——靠環狀雙向串列 + `min[H]` 指標，讓平時插入與合併只動指標不做整理。

---

## 重點 9：Fibonacci Heap 的 Insert、Find-Min、Union 與 Extract-Min（Consolidate）

因為「延遲整理」原則，前三個操作幾乎不做任何樹合併（p.374–375）：
- **Find Min**：直接回傳 `min[H]` → **$O(1)$**
- **Insert**：直接把新節點插進根串列，必要時更新 `min[H]`，**完全不合併樹** → **$O(1)$**
- **Union**：直接把 $H_1, H_2$ 兩條環狀雙向根串列接在一起，更新 `min[H]` 與 `n[H]` → **$O(1)$**

> **原文引用（p.375）**
> "Note that unlike the insert operation in the case of a binomial heap, when we insert a node in a Fibonacci heap, no attempt is made to consolidate the trees within the Fibonacci heap. So, even if k consecutive insert operations are performed, then k single-node trees are added to the root list."

欠的債全部在 **`Extract-Min_Fib-Heap`** 一次清算（p.376–377）：
1. 把 `min[H]` 的所有子節點全部拉上來加進根串列，並移除 `min[H]`
2. 呼叫 **`Consolidate(H)`** 整理根串列：開一個輔助陣列 `A[0..D(n[H])]`（`A[d]` 記錄目前度數為 `d` 的根）；逐一檢查根串列，只要發現兩個根有相同 `Degree`，就把鍵值大的連成鍵值小的子節點（`Link_Fib-Heap`，並清除子節點的 `mark`），直到**每個度數最多只剩一個根**，最後重建根串列並重找 `min[H]`

> **原文引用（p.376）**
> "Till now, we had been delaying the work of consolidating the trees, but in this operation, we will finally implement the consolidation process."

**要記住的觀點**：Insert 與 Union 把工作推遲到 $O(1)$，只有 Extract-Min 時才透過 `Consolidate` 把同度數的樹合併整理，均攤下來 Extract-Min 仍是 $O(\log n)$。

---

## 重點 10：Fibonacci Heap 的 Decrease-Value、Cascading Cut 與 Delete

降鍵（`Decrease-Val_Fib-Heap`，p.378）不走 Binomial Heap 那種一路往上交換的路，而是直接「**剪枝**」：

1. 把 `Val[PTR]` 改成較小的新值 `v`
2. 若新值沒有破壞父子順序（已是根，或 `Val[PTR] >= Val[PAR]`），直接結束
3. 若破壞了 min-heap 性質：
   - 呼叫 **`Cut(H, PTR, PAR)`**：把 `PTR` 從父節點 `PAR` 剪下來直接丟進根串列，`mark[PTR] = FALSE`
   - 呼叫 **`Cascading-Cut(H, PAR)`**（級聯剪枝）：
     - 若 `PAR` 原本沒標記（`mark == FALSE`）→ 把它標記成 `TRUE`（代表它失去了第一個子節點），結束
     - 若 `PAR` 已經標記過（`mark == TRUE`）→ 代表它**失去了第二個子節點**，立刻把 `PAR` 也剪成根，再對 `PAR` 的父節點遞迴執行 `Cascading-Cut`，直到遇到根或未標記節點為止

```text
Decrease-Val(H, PTR, v):
    Val[PTR] = v
    PAR = Parent[PTR]
    if PAR != NULL and Val[PTR] < Val[PAR]:
        Cut(H, PTR, PAR)
        Cascading-Cut(H, PAR)
    if Val[PTR] < Val[min[H]]:
        min[H] = PTR
```

> **原文引用（p.378）**
> "Note that when PTR will lose its second child, it will be cut from its parent to form a new root. mark[PTR] is set to TRUE when cases 1 and 2 occur and PTR has lost one of its child by the Cut operation."

實際耗時為 $O(c)$（$c$ 為級聯次數），但**攤還時間為 $O(1)$**。而刪除任意節點 `Del_Fib-Heap(H, x)`（p.379）一樣是兩步：`Decrease-Val(H, x, -∞)` + `Extract-Min(H)`，攤還時間為 $O(D(n))$。

**要記住的觀點**：`mark` 旗標與 `Cascading-Cut` 是「不讓樹長太瘦」的保險機制——每個非根節點最多只被允許失去一個小孩，失去第二個就整棵剪回根串列，藉此維持樹的規模下界與 $O(1)$ 攤還降鍵。

---

## 重點 11：三種 Heap 的複雜度對照與實務應用（Table 12.1）

書中 12.4 節列出三種堆積的複雜度比較表（照抄 Table 12.1，p.379）：

| Operation（操作） | Description（說明） | Binary | Binomial | Fibonacci |
|---|---|---|---|---|
| Create Heap | Creates an empty heap | $O(n)$* | $O(n)$* | $O(n)$* |
| Find Min | Finds the node with minimum value | $O(1)$ | $O(\log n)$ | $O(n)$* |
| Delete Min | Deletes the node with minimum value | $O(\log n)$ | $O(\log n)$ | $O(\log n)$ |
| Insert | Inserts a new node in the heap | $O(\log n)$ | $O(\log n)$ | $O(1)$ |
| Decrease Value | Decreases the value of a node | $O(\log n)$ | $O(\log n)$ | $O(1)$ |
| Union | Unites two heaps into one | $O(n)$ | $O(\log n)$ | $O(1)$ |

> **原書表格勘誤提醒**：上表忠實照抄 Table 12.1（p.379）原文，但與本書前文有兩處矛盾——前文已明確寫明 `Create_Binomial-Heap`（p.366）與 `Create_Fib-Heap`（p.374）皆為 $O(1)$，且 Fibonacci Heap 的 Find Min 靠 `min[H]` 指標只需 $O(1)$（p.375）。閱讀時應以各節正文分析為準。

書中 12.5 節（p.379–380）總結堆積的三大應用場景：
1. **Heap Sort**：沒有最壞 $O(n^2)$ 情況的排序法（詳見第 14 章）
2. **Selection Algorithms**：以線性或次線性時間找最大／最小值
3. **Graph Algorithms**：做為內部走訪結構，將圖演算法複雜度降階（如 Prim MST 與 Dijkstra 最短路徑）

> **原文引用（p.380）**
> "Heaps can be used as internal traversal data structures. This guarantees that runtime is reduced by an order of polynomial. Heaps are therefore used for implementing Prim's minimal spanning tree algorithm and Dijkstra's shortest path problem."

---

## 本章總結（原書收尾）

本書第 12 章末的 *Points to Remember*（p.380）收斂出三個記憶錨點：
1. **Binary Heap** 是滿足 heap property（min 或 max）的完全二元樹。
2. **Binomial Tree $B_i$** 高為 $i$、有 $2^i$ 個節點，其根的子樹依序為 $B_{i-1} \dots B_0$；**Binomial Heap** 是滿足 min-heap 性質且「每個階數最多一棵樹」的二項式樹集合。
3. **Fibonacci Heap** 透過放寬結構限制，換取比 Binomial Heap 更好的漸近時間界線。

> **原文引用（p.380）**
> "A Fibonacci heap is a collection of trees. Fibonacci heaps differ from binomial heaps, as they have a more relaxed structure, allowing improved asymptotic time bounds."

---

## 精選習題／思考題

- **Review Question 3**（p.380）：比較 binary trees 與 binary heaps 的差異。
- **Review Question 10 & 12**（p.380）：比較 binary、binomial、Fibonacci heaps 的差異，並說明為何理論上在某些情境會偏好 Fibonacci heaps。
- **Review Question 13 & 16**（p.380）：分析 `Union_Binomial-Heap()` 與 `Min-Extract_Binomial-Heap()` 為何都是 $O(\log n)$。
- **Review Question 28**（p.381）：畫出一棵**同時是 Heap 又是 Binary Search Tree** 的樹。（思考：節點數上限是多少？）
- **MCQ 3**（p.381）：依本章寫法，最壞情況下建立 $n$ 個元素的 binary heap 要多久？（本書對應答案為 $O(n \log n)$，留意與 CLRS $O(n)$ 建堆的差異）

---

## 我的整理：本章帶走的 4 句話

1. **三種 Heap 是「複雜度 vs. 實作成本」的三個階梯**：Binary（陣列最簡、單點操作 $O(\log n)$）→ Binomial（支援 $O(\log n)$ 合併）→ Fibonacci（延遲整理，讓 Insert／Union／Decrease-Value 均攤 $O(1)$，但實作複雜度高）。
2. **Binary Heap 的全部魔力來自「完全二元樹」**：無須指標即可算術定位親子，插入是尾端上浮、刪除是尾端頂根再下沉。
3. **Binomial Heap 就是二進位加法**：每個階數最多一棵 $B_i$（$2^i$ 節點），任何插入與提取最後都化約成「合併根串列 + 同階進位連結」。
4. **Fibonacci Heap 用「延遲合併 + 級聯剪枝」換時間**：平時只塞進環狀雙向根串列，拖到 `Extract-Min` 才 `Consolidate`，降鍵時用 `mark` 控制最多失一子，失第二子就剪回根串列。

---

## 知識樹定位與對應

- **知識樹位置**：`Ch.8 Queues（Priority Queue 概念）` + `Ch.9 Trees（完全二元樹）` → **本章 `Ch.12 Heaps`** → `Ch.13 Graphs（Prim / Dijkstra）` + `Ch.14 Searching and Sorting（14.13 Heap Sort）`
- **另一本書對應**：[CLRS 第 6 章 Heapsort](../clrs/ch06-heapsort.md)
  - **關鍵差異**：Thareja 橫向展開了 **Binary / Binomial / Fibonacci 三種堆積**，但 Binary Heap 只講「逐一插入 $O(n \log n)$ 建堆」；CLRS 第 6 章專攻 **Binary Heap**，給出由下而上的 **$O(n)$ 線性時間 `BUILD-MAX-HEAP`** 與完整數學證明、就地 `HEAPSORT`，以及優先佇列物件與陣列索引對應（handle / hash table）的工程設計（CLRS 4e 已將 Binomial / Fibonacci Heap 移出正文，僅在 Chapter Notes 提及）。
- **本專案實作對應**：[13-heap/README.md](../../13-heap/README.md)（0-based C 實作 Binary Heap、$O(n)$ `build`、`heap_sort` 與 5 題 LeetCode；Binomial / Fibonacci Heap 本專案未實作）
