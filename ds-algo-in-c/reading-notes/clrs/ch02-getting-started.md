# 第 2 章：Getting Started（入門：插入排序、迴圈不變量與合併排序）

> 對應原書 PDF p.44–84｜**完整版**

## 這章在幹嘛

這一章建立了貫穿整本 CLRS 的「**演算法設計、正確性證明與複雜度分析**」核心思考框架。作者不直接堆砌抽象理論，而是透過兩個經典排序演算法，一步步帶出日後 30 多章反覆使用的基礎工具：

1. **Incremental 設計與迴圈不變量（2.1）**：以 **Insertion Sort（插入排序）**為例，引入本書偽代碼慣例，並用 **Loop Invariant（迴圈不變量）**嚴格證明演算法正確性。
2. **演算法分析基礎（2.2）**：定義單處理器 **RAM 計算模型**，從精細的逐行成本計算過渡到**最壞情況（worst-case）分析**與忽略常數／低階項的**成長階（order of growth，$\Theta$ 記號）**。
3. **Divide-and-Conquer 分治法與遞迴分析（2.3）**：設計出最壞 $\Theta(n \lg n)$ 的 **Merge Sort（合併排序）**，建立**遞迴式（recurrence）**，並用**遞迴樹（recursion tree）**直覺推出 $\Theta(n \lg n)$ 上界。

---

## 重點 1：排序問題的形式化定義、Key 與 Satellite Data

CLRS 先將第 1 章提到的排序問題精確形式化（PDF p.44）：
- **Input**：含 $n$ 個數字的序列 $\langle a_1, a_2, \dots, a_n \rangle$（實務上以長度 $n$ 的陣列傳入）。
- **Output**：輸入序列的一個置換（permutation）$\langle a'_1, a'_2, \dots, a'_n \rangle$，滿足 $a'_1 \le a'_2 \le \dots \le a'_n$。

在實務場景裡，被排序的數字通常只是用來決定順序的**鍵值（key）**，背後還綁著整筆**附屬資料（satellite data）**，兩者合稱一筆**紀錄（record）**（例如試算表裡的學生資料，依年齡或 GPA 排序時，整列資料要跟著移動）。描述排序演算法時我們聚焦在 key，但實作時必須記得 satellite data 往往隨之搬移。

> **原文引用（PDF p.45）**
> "When we want to sort numbers, it's often because they are the keys associated with other data, which we call satellite data. Together, a key and satellite data form a record."

---

## 重點 2：Insertion Sort 的撲克牌直覺與演算法骨架

**Insertion Sort（插入排序）**適合處理**小規模資料**，運作方式完全等同整理手上的撲克牌（PDF p.45–46）：
- 左手一開始是空的，牌堆面朝下放在桌上；先拿第一張牌放進左手。
- 每次右手從桌上摸一張新牌（`key = A[i]`），由右往左與左手已排好的牌逐一比較。
- 凡是比新牌大的牌都往右挪一格，直到遇到第一張 $\le \text{key}$ 的牌（或挪到最左端），就把新牌插進空位。

偽代碼骨架（PDF p.46–47）：

```text
INSERTION-SORT(A, n)
1  for i = 2 to n
2      key = A[i]
3      // Insert A[i] into the sorted subarray A[1 : i - 1].
4      j = i - 1
5      while j > 0 and A[j] > key
6          A[j + 1] = A[j]
7          j = j - 1
8      A[j + 1] = key
```

> **原文引用（PDF p.45）**
> "We start with insertion sort, which is an efficient algorithm for sorting a small number of elements. Insertion sort works the way you might sort a hand of playing cards."

**要記住的觀點**：Insertion Sort 採用**漸進法（incremental method）**——每輪把前 $i-1$ 個已排序元素往右擴張一格成前 $i$ 個，原地完成且常數因子極小。

---

## 重點 3：Loop Invariant（迴圈不變量）三段式正確性證明

寫出程式不代表它一定對。CLRS 用 **Loop Invariant（迴圈不變量）**來嚴格證明迴圈演算法的正確性（PDF p.47–49）。對 `INSERTION-SORT` 而言，不變量如下：

> **原文引用（PDF p.47）**
> "At the start of each iteration of the for loop of lines 1–8, the subarray A[1 : i – 1] consists of the elements originally in A[1 : i – 1], but in sorted order."

使用迴圈不變量證明正確性，必須固定驗證三個性質：
1. **Initialization（初始）**：第一次進迴圈前成立（相當於數學歸納法的 base case）。在 `i = 2` 時，`A[1 : 1]` 只有原本的 `A[1]`，單一元素天生已排序。
2. **Maintenance（維持）**：若某輪開始前成立，則下一輪開始前仍成立（相當於歸納步驟 inductive step）。內層 `while` 把比 `key` 大的元素逐格右移並插入 `A[i]`，使 `A[1 : i]` 保持為原元素且已排序，接著 `i` 加 1。
3. **Termination（終止）**：迴圈必終止，且把終止條件代回不變量能直接推出演算法正確。當 `i` 超過 `n`（即 `i = n + 1`）時迴圈結束，代入不變量立得 `A[1 : n]` 包含原本所有元素且已排好序。

![Insertion Sort 迴圈不變量與插入過程](images/ch02-insertion-sort-invariant.png)

> **原文引用（PDF p.48）**
> "A loop-invariant proof is a form of mathematical induction, where to prove that a property holds, you prove a base case and an inductive step."

> **原文引用（PDF p.48）**
> "Mathematical induction typically applies the inductive step infinitely, but in a loop invariant the 'induction' stops when the loop terminates."

**要記住的觀點**：迴圈不變量就是「會在迴圈終止時停下來的數學歸納法」——三段裡最關鍵的是 **Termination**，它把不變量與迴圈結束條件結合，收網證明最終輸出正確。

---

## 重點 4：CLRS 4e 偽代碼慣例（給 C 工程師的快速對照）

本書偽代碼故意略過資料抽象、模組化與錯誤處理，以最精簡的方式傳達演算法本質（有時甚至直接夾雜英文句子）。對熟 C 語言的讀者，只需特別留意與 C 不同的幾個慣例（PDF p.49–52、Footnotes 5–8）：

| 語法項目 | CLRS 4e 偽代碼慣例 | 與 C 語言的關鍵差異／注意事項 |
|---|---|---|
| 區塊結構 | 靠**縮排**界定，無 `{ }` | 閱讀時直接看縮排層級 |
| `for` 迴圈計數器 | `to`（+1）、`downto`（-1）、可選 `by`；**離開後保留剛超出邊界的值** | 例如 `for i = 2 to n` 結束後 `i = n + 1`，Termination 證明會用到 |
| 陣列索引與切片 | 多數採 **1-origin**（會明寫邊界）；`A[i : j]` **含頭含尾**（含 `A[j]`） | 寫 C 時需自行減 1（或配置多 1 格忽略索引 0）；注意不同於 Python 右開切片 |
| 物件與參數傳遞 | 皆為 pass by value，但**物件／陣列變數本身即指標**；空指標為 `NIL` | 函式內改 `x.f` 或 `A[i]` 對呼叫端可見，改參數變數本身（`x = y`）不可見；支援串接 `x.f.g` |
| 回傳、布林與錯誤 | `return` 可一次**回傳多值**；`and`/`or` 採**短路求值**；`error` 立即終止 | `x != NIL and x.f = y` 安全無虞；錯誤處理留給呼叫端 |

> **原文引用（PDF p.50）**
> "Although many programming languages enforce 0-origin indexing for arrays (0 is the smallest valid index), we choose whichever indexing scheme is clearest for human readers to understand. Because people usually start counting at 1, not 0, most—but not all—of the arrays in this book use 1-origin indexing."

---

## 重點 5：計算模型——單處理器 RAM 模型與輸入規模

要預測演算法資源（最常看計算時間）而又不綁死在特定電腦或編譯器上，必須先約定一個抽象硬體模型。CLRS 全書多數章節採用通用單處理器 **Random-Access Machine（RAM，隨機存取機）模型**（PDF p.54–56）：

- **順序執行**：指令一條接一條執行，**沒有並行（concurrency）**。
- **常數成本指令集**：貼近真實電腦的算術（加、減、乘、除、餘數、floor、ceiling）、資料搬移（load、store、copy）與控制流（條件／無條件分支、副程式呼叫與返回），以及每次資料存取（包含陣列索引定位），皆假設耗費**常數時間**。（不可濫用模型加入「單步排序」之類不切實際的指令。）
- **字組長度限制（word size）**：處理規模 $n$ 的輸入時，假設整數以 $c \log_2 n$ bits 表示（$c \ge 1$ 為常數）。$c \ge 1$ 保證單一 word 裝得下索引 $n$；限制 $c$ 為常數則避免把海量資料塞進單一 word 偷渡成 $O(1)$ 操作。
- **灰區處理**：一般整數次方 $x^n$ 不是常數時間（需對數時間），但計算 $2^n$ 或乘以 $2^n$（結果不溢位時）可透過硬體左移指令視為常數時間。
- **不考慮記憶體階層**：RAM 模型**不模擬 cache 與虛擬記憶體**，但實務上仍是非常準確的效能預測器。

> **原文引用（PDF p.54）**
> "Most of this book assumes a generic one-processor, random-access machine (RAM) model of computation as the implementation technology, with the understanding that algorithms are implemented as computer programs. In the RAM model, instructions execute one after another, with no concurrent operations."

> **原文引用（PDF p.55）**
> "The RAM model does not account for the memory hierarchy that is common in contemporary computers. It models neither caches nor virtual memory."

至於**輸入規模（input size）**的定義則依問題而定（PDF p.57）：排序或傅立葉轉換看元素個數 $n$；兩大整數相乘看二進位**總位元數**；圖論演算法常同時以**頂點數與邊數**兩個量來描述。

---

## 重點 6：Insertion Sort 逐行分析與為何專注最壞情況

直接跑程式測時間會受機器、編譯器、背景程序與單一測資干擾，無法推論換資料或換機器後的表現（PDF p.56–57）。在 RAM 模型下，我們改為假設第 $k$ 行偽代碼每次耗時常數 $c_k$，乘上執行次數加總得到 $T(n)$（PDF p.58–60）。

令 $t_i$ 為外層第 $i$ 輪時，第 5 行 `while` 測試執行的次數（迴圈正常結束時，條件測試會比迴圈本體多執行 1 次）：
- **Best Case（輸入已排好序）**：每輪一比就發現 `A[j] <= key`，故 $t_i = 1$（$i = 2 \dots n$），總時間化簡為 $T(n) = a n + b$，是 $n$ 的**線性函數**。
- **Worst Case（輸入完全反序）**：每個 `A[i]` 都要與前面全部元素比較，$t_i = i$。利用 $\sum_{i=2}^n i = \frac{n(n+1)}{2} - 1$ 與 $\sum_{i=2}^n (i-1) = \frac{n(n-1)}{2}$，總時間化簡為 $T(n) = a n^2 + b n + c$，是 $n$ 的**二次函數**。
- **Average Case（輸入為隨機排列）**：平均而言 `A[1 : i - 1]` 中一半比 `A[i]` 小、一半比它大，$t_i \approx i/2$，加總後**同樣是二次函數**。

本書後續大多聚焦於 **Worst-Case Running Time（最壞情況執行時間）**，理由有三（PDF p.61）：
1. **保證上界**：確定任何輸入都不會跑得比它更久，對有死線要求的**即時運算（real-time computing）**尤為關鍵。
2. **最壞情況其實常見**：例如資料庫搜尋常查「不存在的資料」，每次都觸發最壞情況。
3. **平均情況通常一樣糟**：就像 Insertion Sort，平均與最壞同為二次成長；況且很多問題難以定義什麼叫「平均輸入」（此時反而是用隨機化演算法做期望時間分析，詳見第 5 章）。

> **原文引用（PDF p.61）**
> "The worst-case running time of an algorithm gives an upper bound on the running time for any input. If you know it, then you have a guarantee that the algorithm never takes any longer."

---

## 重點 7：成長階（Order of Growth）與 $\Theta$-Notation 直覺

寫出 $an^2 + bn + c$ 已經把繁瑣的 $c_k$ 藏掉了，但還可以再抽一層——真正決定大輸入效能的是**成長速率（rate of growth / order of growth）**（PDF p.62–63）：
- **只留最高階項**（leading term）：當 $n$ 夠大時，低階項微不足道。
- **丟掉最高階項的常數係數**：常數因子對大輸入的影響遠小於成長階。

書中舉了一個很直觀的數字例子：若某演算法耗時 $n^2/100 + 100n + 17$ 微秒，儘管係數 $1/100$ 與 $100$ 差了四個數量級，只要 $n > 10{,}000$，二次項 $n^2/100$ 就會反超線性項 $100n$。

> **原文引用（PDF p.62）**
> "We therefore consider only the leading term of a formula (e.g., an2), since the lower-order terms are relatively insignificant for large values of n. We also ignore the leading term's constant coefficient, since constant factors are less significant than the rate of growth in determining computational efficiency for large inputs."

我們用希臘字母 **$\Theta$（theta）記號**凸顯成長階：Insertion Sort 最壞時間寫作 $\Theta(n^2)$、最佳時間寫作 $\Theta(n)$（正式定義見第 3 章）。雖然小輸入時常數因子可能讓高階演算法較快，但**無論隱藏常數多大，總存在門檻 $n_0$，使所有 $n \ge n_0$ 時成長階較低的演算法必然勝出**。

> **原文引用（PDF p.63）**
> "For now, think of Θ-notation as saying 'roughly proportional when n is large,' so that Θ(n2) means 'roughly proportional to n2 when n is large' and Θ(n) means 'roughly proportional to n when n is large'"

**要記住的觀點**：演算法效率評比看的是「$n$ 變大時的成長階」而非單機跑分；常數再小也救不了高階項在大規模資料下的爆炸。

---

## 重點 8：Divide-and-Conquer（分治法）與 `MERGE` 程序

不同於 Insertion Sort 的漸進法，許多高效演算法採用遞迴結構的 **Divide-and-Conquer（分治法）**：遇到夠小的**基底情況（base case）**直接解，否則走固定三步驟（PDF p.64–65）：

> **原文引用（PDF p.65）**
> "Divide the problem into one or more subproblems that are smaller instances of the same problem. Conquer the subproblems by solving them recursively. Combine the subproblem solutions to form a solution to the original problem."

**Merge Sort（合併排序）**將這三步套在子陣列 `A[p : r]` 上：
- **Divide**：算出中點 $q = \lfloor (p + r)/2 \rfloor$，切成左右兩半 `A[p : q]`（長 $\lceil n/2 \rceil$）與 `A[q + 1 : r]`（長 $\lfloor n/2 \rfloor$）。
- **Conquer**：遞迴對左右兩半各跑一次 `MERGE-SORT`（切到只剩 1 個元素 `p >= r` 時自動已排序，觸發 base case）。
- **Combine**：呼叫 `MERGE(A, p, q, r)`，把兩個已排好序的相鄰子陣列合併回 `A[p : r]`。

`MERGE` 就像把桌上兩疊正面朝上、已排好序的撲克牌合併成一疊：每步只看兩疊最上面那張，挑較小的放進輸出，重複到其中一疊拿空，再把另一疊剩下的整批接在後面。在 CLRS 4e 中，`MERGE` 先把兩半複製到 **0-origin** 暫存陣列 `L[0 : nL - 1]` 與 `R[0 : nR - 1]`（Footnote 12 指出改用 0-origin 讓 Exercise 2.3-3 的迴圈不變量更簡潔），再以三個 `while` 迴圈寫回 `A[p : r]`（PDF p.67）：

```text
MERGE(A, p, q, r)
 1  nL = q - p + 1                 // length of A[p : q]
 2  nR = r - q                     // length of A[q + 1 : r]
 3  let L[0 : nL - 1] and R[0 : nR - 1] be new arrays
 4  for i = 0 to nL - 1            // copy A[p : q] into L
 5      L[i] = A[p + i]
 6  for j = 0 to nR - 1            // copy A[q + 1 : r] into R
 7      R[j] = A[q + j + 1]
 8  i = 0;  j = 0;  k = p
 9  while i < nL and j < nR        // 挑較小者寫回 A[k]
10      if L[i] <= R[j]
11          A[k] = L[i];  i = i + 1
12      else A[k] = R[j];  j = j + 1
13      k = k + 1
14  while i < nL                   // 複製 L 剩餘元素（若有）
15      A[k] = L[i];  i = i + 1;  k = k + 1
16  while j < nR                   // 複製 R 剩餘元素（若有）
17      A[k] = R[j];  j = j + 1;  k = k + 1
```

**為什麼 `MERGE` 耗時 $\Theta(n)$（其中 $n = r - p + 1$）？**複製到 `L`、`R` 花 $\Theta(n_L + n_R) = \Theta(n)$；後面的三個 `while` 迴圈每跑一輪就恰好搬回 1 個元素，且每個元素**只會被搬回一次**，三者合計正好 $n$ 輪，故總時間為 $\Theta(n)$。

> **原文引用（PDF p.69）**
> "To account for the three while loops of lines 12–18, 20–23, and 24–27, observe that each iteration of these loops copies exactly one value from L or R back into A and that every value is copied back into A exactly once."

---

## 重點 9：`MERGE-SORT` 與分治遞迴式（Recurrence）的建立

把 `MERGE` 放進分治骨架，就得到極精練的 `MERGE-SORT`（初始呼叫 `MERGE-SORT(A, 1, n)`，PDF p.70）：

```text
MERGE-SORT(A, p, r)
1  if p >= r                       // zero or one element?
2      return
3  q = floor((p + r) / 2)          // midpoint of A[p : r]
4  MERGE-SORT(A, p, q)             // recursively sort A[p : q]
5  MERGE-SORT(A, q + 1, r)         // recursively sort A[q + 1 : r]
6  MERGE(A, p, q, r)               // merge sorted halves back into A[p : r]
```

含有遞迴呼叫的演算法，常用**遞迴式（recurrence）**來描述其最壞執行時間 $T(n)$（PDF p.70–71）：若把規模 $n$ 切成 $a$ 個大小為 $n/b$ 的子問題，切割耗時 $D(n)$、合併耗時 $C(n)$，小於常數 $n_0$ 時基底耗時 $\Theta(1)$，則：

$$T(n) = \begin{cases} \Theta(1) & \text{if } n < n_0 \\ a T(n/b) + D(n) + C(n) & \text{otherwise} \end{cases}$$

書中接著訂立兩條貫穿全書的**簡化慣例**（PDF p.72–73，嚴謹證明留待第 4 章）：
1. **忽略 floor / ceiling**：將 $\lceil n/2 \rceil$ 與 $\lfloor n/2 \rfloor$ 直接寫成 $n/2$（兩者最多差 1，不影響漸近成長階）。
2. **省略基底情況**：因為常數規模輸入一律花 $\Theta(1)$，通常直接只寫遞迴那一行。

套用到 Merge Sort：$D(n) = \Theta(1)$、Conquer 貢獻 $2T(n/2)$、$C(n) = \Theta(n)$，兩者相加 $D(n) + C(n) = \Theta(n)$，因此得到經典遞迴式：

$$T(n) = 2T(n/2) + \Theta(n)$$

> **原文引用（PDF p.70）**
> "When an algorithm contains a recursive call, you can often describe its running time by a recurrence equation or recurrence, which describes the overall running time on a problem of size n in terms of the running time of the same algorithm on smaller inputs."

> **原文引用（PDF p.73）**
> "Compared with insertion sort, whose worst-case running time is Θ(n2), merge sort trades away a factor of n for a factor of lg n. Because the logarithm function grows more slowly than any linear function, that's a good trade."

---

## 重點 10：遞迴樹直覺——為什麼 $T(n) = 2T(n/2) + c_2 n$ 解出 $\Theta(n \lg n)$

不必等第 4 章的 Master Theorem，用**遞迴樹（recursion tree）**就能一眼看穿為什麼 Merge Sort 是 $\Theta(n \lg n)$（PDF p.74–77）。

為求直覺，假設 $n$ 是 $2$ 的冪次、規模 1 的基底耗時為 $c_1 > 0$、每層切割＋合併每元素耗時 $c_2 > 0$，遞迴式寫成 $T(n) = 2T(n/2) + c_2 n$（$n > 1$）與 $T(1) = c_1$：

1. **逐層展開**：根節點放頂層切割＋合併成本 $c_2 n$，長出兩個子樹 $T(n/2)$；每個 $T(n/2)$ 再拆成成本 $c_2(n/2)$ 與兩個 $T(n/4)$，一路展開直到大小降為 1（葉節點各花 $c_1$）。
2. **逐層加總**：頂層下第 $i$ 層有 $2^i$ 個節點，每點耗時 $c_2(n/2^i)$，**節點數倍增與單點成本減半剛好抵銷**，因此每層內部總成本恆為 $2^i \cdot c_2(n/2^i) = c_2 n$；最底層有 $n$ 片葉子，總成本為 $c_1 n$。
3. **計算樹高**：以歸納法可知含 $n = 2^k$ 片葉子的遞迴樹共有 **$\lg n + 1$ 層**（$\lg n$ 層內部節點 + 1 層葉節點）。
4. **全樹加總**：$\lg n$ 層各花 $c_2 n$，加上葉層 $c_1 n$，總計 $c_2 n \lg n + c_1 n = \Theta(n \lg n)$。

![Merge Sort 遞迴樹分析](images/ch02-merge-sort-recursion-tree.png)

> **原文引用（PDF p.74）**
> "Each level has twice as many nodes as the level above, but each node contributes only half the cost of a node from the level above. From one level to the next, doubling and halving cancel each other out, so that the cost across each level is the same: c2n."

**要記住的觀點**：Merge Sort 快在「把一個 $\Theta(n^2)$ 的平方工作，重組成了 $\lg n$ 層各自 $\Theta(n)$ 的線性合併」——這就是分治法用 $\lg n$ 換掉 $n$ 的幾何圖像。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 2 章末的 *Chapter Notes*（PDF p.81–82）交代了演算法分析、排序與正確性證明的歷史源頭：

- **演算法分析的現代起點**：Donald Knuth 於 1968 年出版《The Art of Computer Programming》第一卷，開啟以執行時間分析為核心的現代演算法研究；Knuth 亦指出 "algorithm" 一詞源自九世紀波斯數學家 **al-Khowârizmî**。
- **漸近分析與遞迴式**：Aho、Hopcroft 與 Ullman 提倡使用漸近記號（含 $\Theta$ 記號）比較演算法相對效能，並普及用遞迴關係描述遞迴演算法的執行時間。
- **排序演算法史**：Knuth 對多種排序給出精確步數分析，並整理 Insertion Sort 的重要變體——**Shell's sort**（D. L. Shell 提出，對週期性子陣列跑插入排序以加速）；至於 Merge Sort，早在 1938 年就出現能單趟合併兩疊打孔卡的機械卡片分類機（mechanical collator），而電腦科學先驅 **John von Neumann** 據信於 1945 年就在 EDVAC 電腦上寫出 Merge Sort 程式。
- **正確性證明史**：Gries 記錄了程式正確性證明的早期歷史，將首篇論文歸功於 **P. Naur**，而 **Loop Invariant** 則歸功於 **R. W. Floyd**。

> **原文引用（PDF p.81–82）**
> "Aho, Hopcroft, and Ullman [5] advocated the asymptotic analysis of algorithms—using notations that Chapter 3 introduces, including Θ-notation—as a means of comparing relative performance. They also popularized the use of recurrence relations to describe the running times of recursive algorithms."

> **原文引用（PDF p.82）**
> "J. von Neumann, one of the pioneers of computer science, apparently wrote a program for merge sort on the EDVAC computer in 1945."

---

## 精選習題／思考題

- **Exercise 2.2-2（Selection Sort）**（PDF p.63–64）：寫出選擇排序的偽代碼與迴圈不變量，解釋為何外層只需跑前 $n - 1$ 個元素，並分析其最壞與最佳時間（兩者皆為 $\Theta(n^2)$，不像 Insertion Sort 在已排序時能降到 $\Theta(n)$）。
- **Exercise 2.3-6 & 2.3-7（Binary Search 與二分搜尋版 Insertion Sort）**（PDF p.78）：寫出針對已排序子陣列的 Binary Search 並論證其最壞時間為 $\Theta(\lg n)$；接著思考——若把 Insertion Sort 內層的線性掃描換成 Binary Search，能把整體最壞時間壓到 $\Theta(n \lg n)$ 嗎？（關鍵陷阱：比較次數雖降，但陣列元素右移仍需最壞 $\Theta(n^2)$。）
- **Exercise 2.3-8（Two-Sum in $\Theta(n \lg n)$）**（PDF p.78）：給定含 $n$ 個整數的集合 $S$ 與目標值 $x$，設計最壞 $\Theta(n \lg n)$ 的演算法判斷 $S$ 中是否存在兩元素和恰好等於 $x$。
- **Problem 2-1（Insertion sort on small arrays in merge sort）**（PDF p.78–79）：利用 Insertion Sort 小輸入常數小的優勢，在 Merge Sort 遞迴葉層將長度 $k$ 的 $n/k$ 個子串列改用 Insertion Sort，分析總時間 $\Theta(nk + n \lg(n/k))$，求出不破壞 $\Theta(n \lg n)$ 漸近界的最大 $k$，以及實務上如何挑選 $k$。
- **Problem 2-4（Inversions 逆序對）**（PDF p.81）：定義 $i < j$ 且 $A[i] > A[j]$ 為一個逆序對；探討逆序對總數與 Insertion Sort 執行時間的精確關聯，並修改 Merge Sort 在最壞 $\Theta(n \lg n)$ 內算出任意排列的逆序對總數。

---

## 我的整理：本章帶走的 5 句話

1. **Loop Invariant 是證明迴圈正確性的標準武器**：依序檢查 Initialization、Maintenance、Termination，尤其靠終止條件把不變量轉成最終正確性結論。
2. **RAM 模型 + Worst-Case + $\Theta$ 成長階 = 本書分析三件套**：剝離硬體與常數干擾，以最壞情況上界和最高階項決定大規模輸入下的演算法勝負。
3. **Insertion Sort 是漸進法的代表**：原地排序、常數極小、已排序時只要 $\Theta(n)$，但最壞與平均皆為 $\Theta(n^2)$，適合小規模或近乎有序的資料。
4. **Merge Sort 示範分治法如何打破平方瓶頸**：透過 $T(n) = 2T(n/2) + \Theta(n)$ 與遞迴樹「每層節點 $\times 2$、成本 $\div 2$ 抵銷」的結構，在最壞情況穩定拿到 $\Theta(n \lg n)$（代價是合併時需要額外線性暫存空間）。
5. **理論與實務的結合點藏在習題裡**：Problem 2-1（小陣列切回 Insertion Sort）與 Exercise 2.3-7（二分搜尋救不了陣列搬移成本），提醒我們永遠要同時看清漸近階與資料移動成本。

---

## 知識樹定位與對應

- **知識樹位置**：`Ch.1 The Role of Algorithms in Computing` → **本章 `Ch.2 Getting Started`** → `Ch.3 Characterizing Running Times`（漸近記號嚴格定義）+ `Ch.4 Divide-and-Conquer`（Master Theorem 與遞迴式求解）+ `Ch.5 Probabilistic Analysis`（平均／隨機分析）+ `Part II Ch.6–8`（Heapsort、Quicksort、線性時間排序）
- **另一本書對應**：[Thareja 第 14 章 Searching and Sorting](../thareja/ch14-searching-and-sorting.md)（涵蓋 Insertion Sort、Merge Sort 與 Binary Search）
  - **關鍵差異**：CLRS 第 2 章以 Insertion Sort 與 Merge Sort 作為載體，重點建立 **Loop Invariant 證明、RAM 模型、遞迴式與遞迴樹分析**的理論框架（Binary Search 僅出現在 Exercise 2.3-6）；Thareja 第 14 章則將所有基礎搜尋與排序演算法集中在單章，以 C 語言實作與逐步數值範例為主。
- **本專案實作對應**：
  - [10-insertion-sort/README.md](../../10-insertion-sort/README.md)（Insertion Sort 完整 C 實作與測試）
  - [11-merge-sort/README.md](../../11-merge-sort/README.md)（Merge Sort 完整 C 實作與測試）
  - [09-binary-search/README.md](../../09-binary-search/README.md)（對應本章 Exercise 2.3-6 的 Binary Search C 實作）
