# 第 18 章：B-Trees（B 樹）

> 對應原書 PDF p.655–682｜**完整版**

## 這章在幹嘛

前面第 12–13 章的二元搜尋樹與紅黑樹都假設資料全住在主記憶體裡；但資料庫與檔案系統動輒處理無法一次塞進 RAM 的海量資料，必須存放在**磁碟（disk drives）**或固態硬碟等次級儲存體。本章的核心問題是：**如何設計一種專為「以區塊為單位讀寫、延遲極高」的磁碟量身打造的平衡搜尋樹，把磁碟存取次數壓到最低？**

整章以「硬體成本模型 → 形式定義與樹高定理 → 單趟基本操作」三段式推進：

1. **次級儲存體模型（前言）**：拆開計算**磁碟存取次數**與 **CPU 時間**，建立 `DISK-READ` / `DISK-WRITE` 與區塊對應節點的設計目標
2. **形式定義與高度定理（18.1）**：以**最小度數（minimum degree）$t \ge 2$** 定義 B-Tree 五大性質，並以 Theorem 18.1 證明樹高 $h \le \log_t \frac{n+1}{2}$
3. **單趟搜尋與插入（18.2）**：`B-TREE-SEARCH`、`B-TREE-CREATE`，以及往下走遇滿節點即先拆的「**單趟主動分裂**」`B-TREE-INSERT`
4. **單趟刪除（18.3）**：將搜尋與刪除合一，確保每次遞迴進入子節點前至少有 $t$ 個鍵，分三大情形（六種動作）完成無回溯刪除

---

## 重點 1：為什麼需要 B-Tree？次級儲存體的延遲鴻溝與雙成本模型

**B-Tree（B 樹）** 是專為磁碟或其他直接存取次級儲存裝置設計的平衡搜尋樹。它與第 13 章紅黑樹一樣，都是樹高為 $O(\lg n)$ 的平衡搜尋樹，但 B-Tree 的**分支因子（branching factor）**遠大於 2（可從幾個到數千個），把對數底數放大，樹高因而大幅壓低（PDF p.655）。

> **原文引用（PDF p.655）**
> "B-trees are balanced search trees designed to work well on disk drives or other direct-access secondary storage devices. B-trees are similar to red-black trees (Chapter 13), but they are better at minimizing the number of operations that access disks. (We often say just 'disk' instead of 'disk drive.') Many database systems use B-trees, or variants of B-trees, to store information."

**為什麼不能拿分析 RAM 資料結構的方法來評量磁碟結構？**（PDF p.656–659）：
- **速度差距超過 5 個數量級**：傳統機械磁碟包含盤片旋轉（常見 5400–15,000 RPM）與讀寫臂移動。以 7200 RPM 桌機磁碟為例，轉一圈需 **8.33 毫秒**，平均存取時間約 **4 毫秒**；相較主記憶體約 **50 奈秒**，等磁碟轉一圈的時間足以存取主記憶體超過 **100,000 次**（註腳 2 指出 SSD 雖比機械硬碟快，但延遲仍遠高於主記憶體且同樣以區塊存取）。
- **以區塊（block）為單位攤提延遲**：磁碟將磁軌（track）上的資料切成等大區塊（常見 512–4096 bytes），一次讀寫就是一整塊。
- **雙成本分析模型**：讀進一個區塊往往比在 CPU 裡處理完這整個區塊還慢，因此本章分開衡量兩項成本：

> **原文引用（PDF p.658）**
> "Often, accessing a block of information and reading it from a disk drive takes longer than processing all the information read. For this reason, in this chapter we'll look separately at the two principal components of the running time: the number of disk accesses, and the CPU (computing) time."

**磁碟存取原語與節點大小原則**（PDF p.659–660）：
- B-Tree 演算法在任何時刻只需在主記憶體維持**常數個區塊**（不再使用的區塊假設由系統自動寫回／清除），故主記憶體大小不會限制 B-Tree 的總容量。
- 存取磁碟物件 `x` 的標準樣板為：先 `DISK-READ(x)`（若已在記憶體則為 no-op）→ 讀寫屬性 → 若有修改則 `DISK-WRITE(x)`。
- 為讓每次磁碟讀寫盡可能帶回最多資訊，**一個 B-Tree 節點的大小通常設成剛好等於一整個磁碟區塊**（分支度常見 50–2000）。

> **原文引用（PDF p.660）**
> "Since in most systems the running time of a B-tree algorithm depends primarily on the number of DISK-READ and DISK-WRITE operations it performs, we typically want each of these operations to read or write as much information as possible. Thus, a B-tree node is usually as large as a whole disk block, and this size limits the number of children a B-tree node can have."

**實戰震撼例（Figure 18.3，PDF p.660）**：一棵分支因子 1001（每節點 1000 個鍵）、高度僅 **2** 的 B-Tree，深度 1 有 1,001 個節點、深度 2 有超過 100 萬片葉子，總共可存**超過 10 億個鍵**；只要根節點常駐主記憶體，查找任意鍵**最多只需 2 次磁碟存取**！

**要記住的觀點**：磁碟瓶頸在「存取次數」而非「單次讀多少位元組」；把一個節點塞滿一整個磁碟區塊，就能用極大分支度換來極矮樹高。

---

## 重點 2：B-Tree 的五大形式性質、最小度數 $t$ 與常見變體（18.1）

CLRS 假設與鍵值關聯的**衛星資料（satellite information）**（或指向衛星資料區塊的指標）會隨著鍵值一起搬移。書中也順勢點出兩個經典實務變體：
- **B⁺-tree（PDF p.661）**：把所有衛星資料全部下放到葉節點，內部節點只放鍵值與子指標，藉此把內部節點的分支因子撐到最大。
- **B\*-tree（PDF p.682 註腳 3）**：要求每個內部節點至少 **2/3 滿**，而不是一般 B-Tree 的至少半滿。

> **原文引用（PDF p.661）**
> "A common variant on a B-tree, known as a B+-tree, stores all the satellite information in the leaves and stores only keys and child pointers in the internal nodes, thus maximizing the branching factor of the internal nodes."

一棵以 `T.root` 為根的 B-Tree 必須同時滿足以下**五大性質**（PDF p.661–662）：

1. **節點基本屬性**：每個節點 $x$ 包含三項屬性：
   - `x.n`：目前儲存在 $x$ 內的鍵數。
   - `x.key_1 ≤ x.key_2 ≤ ... ≤ x.key_{x.n}`：遞增排序的 `x.n` 個鍵。
   - `x.leaf`：布林值，葉節點為 `TRUE`、內部節點為 `FALSE`。
2. **子節點指標**：每個內部節點 $x$ 另有 `x.n + 1` 個子指標 `x.c_1, ..., x.c_{x.n+1}`；葉節點沒有子節點，其 `c_i` 屬性未定義。
3. **鍵值區間分隔**：若 $k_i$ 是子樹 `x.c_i` 中的任意鍵值，則必滿足：
   $$k_1 \le x.\text{key}_1 \le k_2 \le x.\text{key}_2 \le \dots \le x.\text{key}_{x.n} \le k_{x.n+1}$$
4. **全葉同深**：所有葉節點都在相同深度，也就是整棵樹的高度 $h$。
5. **最小度數（minimum degree）$t \ge 2$ 界定上下限**：
   - **下限**：除根以外，每個節點至少有 **$t - 1$ 個鍵**（故每個非根內部節點至少有 **$t$ 個子節點**）；若樹非空，根節點至少有 **1 個鍵**。
   - **上限**：每個節點最多有 **$2t - 1$ 個鍵**（內部節點最多有 **$2t$ 個子節點**）；恰有 $2t - 1$ 個鍵的節點稱為**滿節點（full）**。

當 $t = 2$ 時，每個內部節點恰有 2、3 或 4 個子節點，即經典的 **2-3-4 tree**（PDF p.662）。

![B-Tree 節點區間分隔結構與 Theorem 18.1 最壞樹高推導](images/ch18-btree-structure-height.png)

**要記住的觀點**：CLRS 用**最小度數 $t \ge 2$** 鎖定「鍵數在 $[t-1, 2t-1]$、子數在 $[t, 2t]$」，再配上「全葉同深」，天然杜絕樹退化成歪斜長鏈。

---

## 重點 3：Theorem 18.1——B-Tree 的最壞高度上界

多數 B-Tree 操作的磁碟存取次數正比於樹高 $h$。**Theorem 18.1** 給出最壞情況的嚴格上界（PDF p.662–663）：

> **Theorem 18.1（PDF p.662）**：若 $n \ge 1$，對任意含 $n$ 個鍵、高度為 $h$、最小度數 $t \ge 2$ 的 B-Tree $T$，皆滿足：
> $$h \le \log_t \frac{n + 1}{2}$$

**證明白話直覺與關鍵一步（對應 Figure 18.4，PDF p.662–663）**：
- 要讓 $n$ 個鍵「撐出最高（最瘦）」的樹，就把每個節點都塞到**法定最少鍵數**：根只放 1 個鍵（分出 2 個子節點），其餘所有節點只放 $t - 1$ 個鍵（每個內部節點分出 $t$ 個子節點）。
- 逐層清點最少節點數：深度 0 有 1 個根；深度 1 至少 2 個節點；深度 2 至少 $2t$ 個；…；深度 $h$ 至少 $2t^{h-1}$ 個。
- 把所有層的鍵數加總，利用等比級數收斂：
  $$n \ge 1 + (t - 1) \sum_{i=1}^{h} 2 t^{i-1} = 1 + 2(t - 1)\left(\frac{t^h - 1}{t - 1}\right) = 2t^h - 1$$
- 關鍵一步在於 $(t - 1)$ 剛好約掉！整理得 $t^h \le (n + 1)/2$，兩邊取以 $t$ 為底的對數即得 $h \le \log_t \frac{n+1}{2}$。

> **原文引用（PDF p.663）**
> "You can see the power of B-trees as compared with red-black trees. Although the height of the tree grows as O(log n) in both cases (recall that t is a constant), for B-trees the base of the logarithm can be many times larger. Thus, B-trees save a factor of about lg t over red-black trees in the number of nodes examined for most tree operations. Because examining an arbitrary node in a tree usually entails accessing the disk, B-trees avoid a substantial number of disk accesses."

**要記住的觀點**：對數底數從 2 拉大到 $t$，讓 B-Tree 在查詢與修改時省下約 **$\lg t$ 倍**的磁碟節點存取（例如 $t = 1024$ 就少讀約 10 倍層數）。

---

## 重點 4：基本操作兩大慣例、`B-TREE-SEARCH` 與 `B-TREE-CREATE`（18.2）

18.2 節定義的所有操作遵守**兩大實作慣例**（PDF p.664）：
1. **根節點常駐主記憶體**：任何程序都不需對根執行 `DISK-READ`，但只要改動了根，仍必須呼叫 `DISK-WRITE`。
2. **參數皆已讀入記憶體**：凡作為參數傳入程序的節點，呼叫端都已先執行過 `DISK-READ`。

這讓所有基本演算法都能寫成**單趟（one-pass）**由根往葉直落，完全不需回頭：

> **原文引用（PDF p.664）**
> "The procedures are all 'one-pass' algorithms that proceed downward from the root of the tree, without having to back up."

### `B-TREE-SEARCH(x, k)`（PDF p.664–665）

將二元搜尋樹的 2 路分支推廣為 **$(x.n + 1)$ 路分支**，找到時回傳有序對 `(y, i)` 使 `y.key_i == k`，否則回傳 `NIL`：

```text
B-TREE-SEARCH(x, k)
1  i = 1
2  while i <= x.n and k > x.key_i
3      i = i + 1
4  if i <= x.n and k == x.key_i
5      return (x, i)
6  elseif x.leaf
7      return NIL
8  else DISK-READ(x.c_i)
9      return B-TREE-SEARCH(x.c_i, k)
```

- **磁碟存取次數**：沿根到葉走一條簡單路徑，最多存取 **$O(h) = O(\log_t n)$** 個區塊。
- **CPU 時間**：每個節點最多 $x.n < 2t$ 個鍵，線性掃描花 $O(t)$，總計 **$O(th) = O(t \log_t n)$**（註：Exercise 18.2-6 指出若在節點內改用二分搜尋，CPU 時間可壓至與 $t$ 無關的 $O(\lg n)$）。

### `B-TREE-CREATE(T)`（PDF p.665–666）

透過輔助原語 `ALLOCATE-NODE()` 在 $O(1)$ 時間配置一個新磁碟區塊（剛配置的新節點尚無舊資料，**不需 `DISK-READ`**），設 `x.leaf = TRUE`、`x.n = 0`，呼叫 `DISK-WRITE(x)` 並令 `T.root = x`。整體僅需 **$O(1)$ 磁碟操作與 $O(1)$ CPU 時間**。

**要記住的觀點**：搜尋就是多路版 `TREE-SEARCH`——每下降一層才呼叫一次 `DISK-READ(x.c_i)`，把 I/O 嚴格鎖在樹高 $O(\log_t n)$。

---

## 重點 5：插入為何不能直接長葉子？單趟「主動分裂」的設計哲學（18.2）

在 BST 裡插入新鍵，只要走到空指標處長出新葉節點即可；但在 B-Tree 中**不能新建葉節點掛在底部**，否則會破壞「全葉同深」性質，因此新鍵必須插進**既有葉節點**（PDF p.666）。

如果目標葉節點已經滿了（有 $2t - 1$ 個鍵），就必須以它的**中位數鍵 `y.key_t`** 為界拆成兩個各含 $t - 1$ 個鍵的節點，再把中位數鍵往上推進父節點。若採「走到滿葉才分裂」的被動做法，父節點也可能滿，導致一路向上連鎖分裂（得維護回溯路徑）。

CLRS 的解法極為漂亮——**單趟主動分裂（proactive splitting）**：

> **原文引用（PDF p.666）**
> "To avoid having to go back up the tree, just split every full node you encounter as you go down the tree. In this way, whenever you need to split a full node, you are assured that its parent is not full. Inserting a key into a B-tree then requires only a single pass down the tree from the root to a leaf."

這個設計順帶揭露了 B-Tree 與 BST 最本質的結構反差——**B-Tree 只會在分裂根節點時長高，也就是「從頂部長高」而非從底部長高**，因此所有葉節點永遠自動保持在同一深度！

> **原文引用（PDF p.669）**
> "Splitting the root, illustrated in Figure 18.6, is the only way to increase the height of a B-tree. Unlike a binary search tree, a B-tree increases in height at the top instead of at the bottom."

**要記住的觀點**：往下走時「見滿就拆」，保證每個要分裂的節點都有非滿父節點可接住上升的中位數；而只有根滿分裂時，整棵樹才從頂部統一長高一層。

---

## 重點 6：節點分裂 `B-TREE-SPLIT-CHILD` 與根分裂 `B-TREE-SPLIT-ROOT`（18.2）

`B-TREE-SPLIT-CHILD(x, i)` 接收一個**非滿內部節點 `x`** 與索引 `i`，且 `y = x.c_i` 是**已滿子節點**（$x$ 與 $y$ 皆已在主記憶體）。它用直觀的「剪貼法」把 `y` 拆成左右兩半（PDF p.667–668）：

1. 配置新節點 `z`，繼承 `y.leaf`，並搬走 `y` 最大的 **$t - 1$ 個鍵**（`y.key_{t+1} .. y.key_{2t-1}`）；若非葉節點，同步搬走對應的 **$t$ 個子指標**（`y.c_{t+1} .. y.c_{2t}`）。
2. 把 `y.n` 縮減為 $t - 1$（保留較小的 $t - 1$ 個鍵與前 $t$ 個子指標）。
3. 在父節點 `x` 中把 `i + 1` 以後的子指標與 `i` 以後的鍵各右移一格，插入 `z` 作為 `x.c_{i+1}`，把 `y` 的中位數鍵 `y.key_t` 升入 `x.key_i`，並將 `x.n` 加 1。
4. 呼叫 `DISK-WRITE(y)`、`DISK-WRITE(z)`、`DISK-WRITE(x)` 落盤。

```text
B-TREE-SPLIT-CHILD(x, i)                // x 非滿、y = x.c_i 為滿節點
 1  y = x.c_i
 2  z = ALLOCATE-NODE()
 3  z.leaf = y.leaf;  z.n = t - 1
 4  for j = 1 to t - 1                  // 搬移後半 t-1 個鍵到 z
 5      z.key_j = y.key_{j+t}
 6  if not y.leaf
 7      for j = 1 to t                  // 搬移後半 t 個子指標到 z
 8          z.c_j = y.c_{j+t}
 9  y.n = t - 1
10  shift x.c[i+1..x.n+1] right by 1;  x.c_{i+1} = z
11  shift x.key[i..x.n]   right by 1;  x.key_i = y.key_t
12  x.n = x.n + 1
13  DISK-WRITE(y);  DISK-WRITE(z);  DISK-WRITE(x)

B-TREE-SPLIT-ROOT(T)
 1  s = ALLOCATE-NODE()
 2  s.leaf = FALSE;  s.n = 0;  s.c_1 = T.root
 3  T.root = s
 4  B-TREE-SPLIT-CHILD(s, 1)
 5  return s
```

- **根分裂技巧（`B-TREE-SPLIT-ROOT`）**：根沒有父節點，因此先造一個空的新根 `s` 把舊根掛成 `s.c_1`，直接複用 `B-TREE-SPLIT-CHILD(s, 1)`，樹高立刻加 1（PDF p.667, 670）。
- **複雜度**：`B-TREE-SPLIT-CHILD` 的 CPU 時間為 **$\Theta(t)$**，磁碟操作為 **$O(1)$**（3 次 `DISK-WRITE`）。

![B-Tree 單趟維護核心：主動分裂與主動補足](images/ch18-split-and-delete-cases.png)

**要記住的觀點**：分裂一個 $2t - 1$ 鍵的滿節點剛好得到「左 $t-1$ 鍵 + 上升 1 個中位數鍵 + 右 $t-1$ 鍵」，兩半恰好都滿足合法下限且各有成長空間。

---

## 重點 7：單趟插入 `B-TREE-INSERT` 與尾遞迴空間保證（18.2）

有了兩個分裂工具，整套插入流程非常簡潔（PDF p.669–673）：
- **`B-TREE-INSERT(T, k)`**：先看根節點 `r = T.root` 是否已滿（`r.n == 2t - 1`）；若滿就呼叫 `s = B-TREE-SPLIT-ROOT(T)`，否則沿用 `r`，最後一律把**非滿根**交給 `B-TREE-INSERT-NONFULL`。
- **`B-TREE-INSERT-NONFULL(x, k)`**（前置不變量：傳入的 `x` **必然非滿**）：

```text
B-TREE-INSERT-NONFULL(x, k)
 1  i = x.n
 2  if x.leaf                             // 葉節點：由右向左找位置並右移插入
 3      while i >= 1 and k < x.key_i
 4          x.key_{i+1} = x.key_i
 5          i = i - 1
 6      x.key_{i+1} = k
 7      x.n = x.n + 1
 8      DISK-WRITE(x)
 9  else while i >= 1 and k < x.key_i     // 內部節點：找目標子樹 x.c_i
10          i = i - 1
11      i = i + 1
12      DISK-READ(x.c_i)
13      if x.c_i.n == 2t - 1              // 若目標子樹已滿，立刻先分裂
14          B-TREE-SPLIT-CHILD(x, i)
15          if k > x.key_i                // 比較剛升上來的中位數，決定走左或右
16              i = i + 1
17      B-TREE-INSERT-NONFULL(x.c_i, k)
```

- **細緻的 I/O 細節（PDF p.671）**：第 16 行若把 `i` 加 1 改走右半邊新子節點，**不需要再呼叫 `DISK-READ(x.c_i)`**，因為該節點剛由 `B-TREE-SPLIT-CHILD` 在記憶體裡建立出來！
- **複雜度與 $O(1)$ 記憶體證明（PDF p.673）**：每層只做 $O(1)$ 次磁碟讀寫與 $O(t)$ CPU 工作，故總磁碟存取 **$O(h)$**、CPU 時間 **$O(th) = O(t \log_t n)$**。更重要的是它屬於**尾遞迴（tail-recursive）**：

> **原文引用（PDF p.673）**
> "Since B-TREE-INSERT-NONFULL is tail-recursive, you can instead implement it with a while loop, thereby demonstrating that the number of blocks that need to be in main memory at any time is O(1)."

**要記住的觀點**：主動分裂把「往下找葉」與「向上拆滿」合進單趟尾遞迴，同時達成 $O(h)$ 磁碟 I/O 與 $O(1)$ 主記憶體區塊用量。

---

## 重點 8：單趟刪除的設計不變量——搜尋與刪除合一（18.3）

刪除比插入棘手兩處：第一，待刪鍵 $k$ 可能在**內部節點**而非葉節點，刪掉後必須重排其子樹；第二，必須防止非根節點鍵數跌破下限 $t - 1$（**欠載 underfull**）（PDF p.675）。

注意一個介面關鍵差異：第 12 章 `TREE-DELETE` 與第 13 章 `RB-DELETE` 都由外部先搜好節點再傳進來刪；但 **`B-TREE-DELETE(T, k)` 刻意把搜尋與刪除合而為一**。原因是為了跟插入對稱，在單趟往下找 $k$ 的路上**預先補足**過瘦的節點，免得刪完才發現欠載而必須往回修補。

**整套刪除演算法的唯一核心不變量（PDF p.675–676）**：

> **原文引用（PDF p.675）**
> "To prevent any node from becoming underfull, the design of B-TREE-DELETE guarantees that whenever it calls itself recursively on a node x, the number of keys in x is at least the minimum degree t at the time of the call."

**為什麼是「至少 $t$ 個鍵」而不是法定下限 $t - 1$？**
- 因為只要 $x$（非根）進入時手上握有**至少 $t$ 個鍵**，就比法定下限多出「1 個餘裕鍵」：
  - 若 $x$ 是葉節點，直接刪掉 $k$ 仍剩至少 $t - 1$ 個鍵，完全合法。
  - 若 $x$ 是內部節點，就算為了拯救下一層過瘦的子節點而把一個鍵從 $x$ 下推，剩餘的 $x$ 也依然滿足 $\ge t - 1$ 鍵！
- 唯一例外是**根節點**（本身可能少於 $t$ 個鍵），但程式只會從根發起遞迴、**永不對根做遞迴呼叫**。

**要記住的觀點**：插入靠「進子節點前先拆掉滿節點（$< 2t-1$）」防溢位；刪除完全鏡像，靠「進子節點前先補足瘦節點（$\ge t$）」防欠載。

---

## 重點 9：`B-TREE-DELETE` 的三大情形與六種動作（18.3）

CLRS 18.3 以清楚的案例拆解（搭配 Figure 18.8）說明 `B-TREE-DELETE` 的全部邏輯（不列冗長偽代碼，PDF p.676–679）。依搜尋抵達的節點 $x$ 分為**三大情形**：

| 情形 | 觸發條件（前提：非根 $x$ 皆有 $\ge t$ 鍵） | 處理動作 | 結果與後續 |
|---|---|---|---|
| **Case 1** | $x$ 是**葉節點** | 若 $k \in x$ 則直接移除 $k$；否則 $k$ 不在樹中，直接結束 | $x$ 仍剩 $\ge t - 1$ 鍵，完成 |
| **Case 2a** | $x$ 是內部節點且 $k = x.\text{key}_i$；左子 `x.c_i` 有 **$\ge t$ 鍵** | 在 `x.c_i` 子樹中找 $k$ 的**前驅（predecessor）$k'$**，遞迴刪除 $k'$，並以 $k'$ 取代 $x$ 中的 $k$ | 找與刪 $k'$ 可在單趟向下完成 |
| **Case 2b** | $x$ 是內部節點且 $k = x.\text{key}_i$；`x.c_i` 僅 $t-1$ 鍵，右子 `x.c_{i+1}` 有 **$\ge t$ 鍵** | 與 2a 對稱：在 `x.c_{i+1}` 子樹找**後繼（successor）$k'$**，遞迴刪除 $k'$，並以 $k'$ 取代 $x$ 中的 $k$ | 找與刪 $k'$ 可在單趟向下完成 |
| **Case 2c** | $x$ 是內部節點且 $k = x.\text{key}_i$；`x.c_i` 與 `x.c_{i+1}` **皆僅 $t-1$ 鍵** | 把 $k$ 與整個 `x.c_{i+1}` **合併**進 `x.c_i`（$x$ 失去 $k$ 與 `x.c_{i+1}` 指標，釋放 `x.c_{i+1}`），再遞迴從 `x.c_i` 刪 $k$ | 合併後 `x.c_i` 恰有 $2t-1$ 鍵，安全下降 |
| **Case 3a** | $x$ 是內部節點且 $k \notin x$；目標子樹 `x.c_i` 僅 $t-1$ 鍵，但**某立即兄弟有 $\ge t$ 鍵** | **向兄弟借鍵（旋轉）**：將 $x$ 的分隔鍵下移至 `x.c_i`，把兄弟相鄰鍵上移至 $x$，並把兄弟對應子指標移給 `x.c_i` | `x.c_i` 增為 $t$ 鍵，安全遞迴下降 |
| **Case 3b** | $x$ 是內部節點且 $k \notin x$；`x.c_i` 與其**所有立即兄弟皆僅 $t-1$ 鍵** | **與一立即兄弟合併**：將 $x$ 中分隔兩者的鍵下移作為合併後節點的中位數鍵，合併成 $2t-1$ 鍵 | 合併後有 $2t-1 \ge t$ 鍵，安全遞迴下降 |

（註：在 Case 3 中，若目標子樹 `x.c_i` 原本就已有 $\ge t$ 個鍵，則跳過 3a/3b 直接遞迴進入 `x.c_i`。）

**三個極易忽略的關鍵細節（PDF p.678–679）**：
1. **樹高縮減的唯一途徑（Case 2c / 3b）**：當 $x$ 剛好是只有 1 個鍵的根節點，該鍵被下推合併後根會變成 0 鍵；此時釋放舊根，並讓它唯一的子節點 `x.c_1` 成為新根，**樹高減 1**！

> **原文引用（PDF p.678）**
> "In cases 2c and 3b, if node x is the root, it could end up having no keys. When this situation occurs, then x is deleted, and x's only child x.c1 becomes the new root of the tree. This action decreases the height of the tree by one and preserves the property that the root of the tree contains at least one key (unless the tree is empty)."

2. **Case 2a / 2b 取代 $k$ 不需逐層回溯**：雖然要回去把 $x$ 的 $k$ 換成 $k'$，但程式只要手邊保留指向 $x$ 與該鍵位置的指標即可直接寫入，不必沿原路徑逐層爬回去（PDF p.679）。
3. **複雜度與實務特性**：B-Tree 絕大多數鍵都落在葉節點，因此多數刪除一趟直達葉層解決；每兩次遞迴之間只做 $O(1)$ 次 `DISK-READ`/`DISK-WRITE`，故總磁碟操作仍是 **$O(h)$**，總 CPU 時間為 **$O(th) = O(t \log_t n)$**（PDF p.679）。

**要記住的觀點**：B-Tree 刪除與插入完美對稱——遇瘦先借（3a）或合併（2c/3b），且只有在根的唯一鍵被下推合併時，整棵樹才從頂部縮矮一層。

---

## 重點 10：B-Tree 操作複雜度與紅黑樹的核心對照

把整章所有操作與設計取捨濃縮為一張總表（PDF p.655–679）：

| 操作 | 磁碟存取次數 | CPU 時間（節點內線性搜尋） | 主記憶體區塊需求 | 樹高變化條件 |
|---|---|---|---|---|
| `B-TREE-CREATE` | $O(1)$ | $O(1)$ | $O(1)$ | 建立空根（$h = 0$） |
| `B-TREE-SEARCH` | $O(h) = O(\log_t n)$ | $O(th) = O(t \log_t n)$ | $O(1)$ | 不變 |
| `B-TREE-INSERT` | $O(h) = O(\log_t n)$ | $O(th) = O(t \log_t n)$ | $O(1)$（尾遞迴改迴圈） | **僅根滿分裂時 $+1$** |
| `B-TREE-DELETE` | $O(h) = O(\log_t n)$ | $O(th) = O(t \log_t n)$ | $O(1)$ | **僅根因合併清空時 $-1$** |

**與第 13 章 Red-Black Tree 的本質比較**：
- **優化對象**：紅黑樹優化主記憶體中的二元比較與常數次旋轉；B-Tree 優化磁碟區塊 I/O，藉由把 $t$ 放大到配合區塊大小，換取約 **$\lg t$ 倍**的磁碟存取縮減。
- **當 $t = 2$ 的橋樑**：2-3-4 tree 就是 $t = 2$ 的 B-Tree；如 Exercise 18.1-5 所揭示，把紅黑樹每個黑節點吸收它的紅子節點，正好對應一棵 2-3-4 tree！

**要記住的觀點**：所有 B-Tree 動態操作都鎖死在 $O(\log_t n)$ 磁碟 I/O 與 $O(1)$ 記憶體駐留區塊；用較高節點內 CPU 掃描成本，換取極低次級儲存體存取，是標準的硬體導向演算法取捨。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 18 章末的 *Chapter Notes*（PDF p.682）簡明梳理了平衡多路樹的起源、文獻與現代記憶體階層延伸：

- **經典文獻與理論關聯**：Knuth、Aho–Hopcroft–Ullman、Sedgewick–Wayne 與 Comer 的綜述皆深入討論平衡樹與 B-Tree；**Guibas 與 Sedgewick** 闡明了紅黑樹與 2-3-4 tree 等平衡樹方案之間的結構對應。
- **歷史起源**：**J. E. Hopcroft（1970）** 先發明了 **2-3 tree**（B-Tree 與 2-3-4 tree 的前驅）；**Bayer 與 McCreight（1972）** 正式提出 **B-Tree**，但並未在論文中解釋「B」字命名的由來。
- **現代記憶體階層演進**：**Bender、Demaine 與 Farach-Colton** 研究如何讓 B-Tree 在多層記憶體階層下表現更佳，發展出 **cache-oblivious（快取無感知）** 演算法——無需事先知道各層快取／磁碟的資料傳輸區塊大小，即可自動達到高效能。

> **原文引用（PDF p.682）**
> "In 1970, J. E. Hopcroft invented 2-3 trees, a precursor to B-trees and 2-3-4 trees, in which every internal node has either two or three children. Bayer and McCreight [39] introduced B-trees in 1972 with no explanation of their choice of name."

> **原文引用（PDF p.682）**
> "Bender, Demaine, and Farach-Colton [47] studied how to make B-trees perform well in the presence of memory-hierarchy effects. Their cache-oblivious algorithms work efficiently without explicitly knowing the data transfer sizes within the memory hierarchy."

---

## 精選習題／思考題

- **Exercise 18.1-1 & 18.1-5**（PDF p.663–664）：為什麼最小度數不允許 $t = 1$？（鍵數下限 $t-1=0$ 失去意義。）以及把紅黑樹每個黑節點吸收其紅子節點後，會得到什麼資料結構？（連結紅黑樹與 2-3-4 tree 的經典同構。）
- **Exercise 18.2-3 & ★ 18.2-4**（PDF p.674）：證明以 $t = 2$ 依序插入 $\{1, \dots, 15\}$ 無論何種順序都無法得到理論最小高度的 B-Tree（因為主動分裂會提早拆開節點）；以及當 $t = 2$ 按序插入 $\{1, \dots, n\}$ 時最終會有幾個節點。
- **Exercise 18.2-6 & 18.2-7**（PDF p.674–675）：若 `B-TREE-SEARCH` 在節點內改用二分搜尋，證明 CPU 時間降為獨立於 $t$ 的 $O(\lg n)$；以及當讀取區塊耗時為 $a + bt$（例：$a = 5\text{ ms}, b = 10\ \mu\text{s}$）時，如何挑選使搜尋時間近似最小的最佳最小度數 $t$。
- **Problem 18-1（Stacks on secondary storage）**（PDF p.679–681）：在磁碟上實作每塊含 $m$ 個 word 的堆疊，比較「0 塊緩衝」「1 塊緩衝（邊界反覆 PUSH/POP 會抖動）」與「2 塊緩衝」的差異，設計讓攤還磁碟存取達 $O(1/m)$、攤還 CPU 時間達 $O(1)$ 的雙區塊管理策略。
- **Problem 18-2（Joining and splitting 2-3-4 trees）**（PDF p.681）：在 2-3-4 tree 節點維護子樹高度 `x.height`，實作 $O(1 + |h' - h''|)$ 時間的合併（join）與利用伸縮求和（telescoping）達成 $O(\lg n)$ 的分裂（split）。

---

## 我的整理：本章帶走的 5 句話

1. **B-Tree 是為磁碟區塊 I/O 而生的寬矮平衡樹**：把節點對齊磁碟區塊、將分支度拉高到數百上千，把對數底數從 2 放大到 $t$，省下約 $\lg t$ 倍磁碟存取。
2. **最小度數 $t \ge 2$ 與「全葉同深」鎖死樹高**：非根節點鍵數必在 $[t-1, 2t-1]$，由最瘦樹求和直接導出 $h \le \log_t \frac{n+1}{2}$。
3. **B-Tree 只從頂部增減高度**：根滿分裂讓樹高 $+1$、根因合併清空讓樹高 $-1$，這是所有葉節點永遠自動維持同深的根本原因。
4. **插入與刪除是一對完美鏡像的單趟演算法**：插入往下遇滿節點（$2t-1$）就先拆，保證父節點非滿；刪除往下遇瘦節點（$t-1$）就先借或合併，保證進入的子節點至少 $t$ 鍵——兩者都免回溯、只需 $O(1)$ 記憶體區塊。
5. **實務延伸從磁碟走向資料庫與快取階層**：衛星資料全下沉葉層得到 B⁺-tree、提高填充率下限至 2/3 得到 B\*-tree，而現代則進一步延伸為不依賴硬體區塊參數的 cache-oblivious B-tree。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.12 Binary Search Trees](ch12-binary-search-trees.md) + [Ch.13 Red-Black Trees](ch13-red-black-trees.md)（2-3-4 tree 同構與平衡樹基礎）+ [Ch.16 Amortized Analysis](ch16-amortized-analysis.md)（Problem 18-1 攤還分析背景） → **本章 `Ch.18 B-Trees`** → [Ch.19 Data Structures for Disjoint Sets](ch19-disjoint-sets.md)（同屬 Part V 進階資料結構）及資料庫系統索引／外存演算法
- **另一本書對應**：[Thareja 第 11 章 Multi-way Search Trees](../thareja/ch11-multiway-search-trees.md)（11.2 B Trees、11.3 B+ Trees）與 [Thareja 第 16 章 Files and Their Organization](../thareja/ch16-files.md)（16.7.6 B-Tree 索引）
  - **關鍵差異**：Thareja 第 11 章以「階數 $m$（最多 $m$ 子）」定義 B-Tree、採**自底向上分裂**插入，並詳述 B⁺-Tree、2-3 Tree 與 Trie，第 16 章則從檔案系統視角概覽索引；CLRS 第 18 章改以**最小度數 $t \ge 2$** 建模，嚴格分析 `DISK-READ`/`DISK-WRITE` 雙成本、證明 Theorem 18.1 樹高界，並設計**單趟由上而下**的主動分裂插入與主動補足刪除。
- **本專案實作對應**：[31-b-tree/README.md](../../31-b-tree/README.md)（完整實作可調參數 $t$ 的 `btree.h` / `btree.c`——含單趟主動分裂插入與 CLRS 18.3 全部六種刪除情形，附 `test_btree.c` 隨機壓測驗證 Theorem 18.1 與 2 題 LeetCode 實戰）
