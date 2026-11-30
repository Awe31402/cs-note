# 第 9 章：Trees（樹）

> 對應原書 p.279–297（PDF p.293–311，換算：`PDF 頁 = 書頁 + 14`）｜**完整版**

## 這章在幹嘛

前面各章處理的都是線性結構（陣列、字串、鏈結串列、堆疊、佇列），元素只有「前後」關係；一旦資料具備**階層（hierarchical）**特性，線性結構就不敷使用。本章正式引入第一個**非線性（non-linear）**資料結構——**Tree（樹）**，並聚焦於後續 BST、平衡樹與堆積的共同地基：**Binary Tree（二元樹）**。

整章的脈絡由抽象定義一路推進到實戰壓縮演算法：

1. **樹的基本定義與分類（9.1–9.2）**：釐清樹與森林的術語、二元樹的幾何邊界、兩種記憶體配置，以及 Expression / Tournament 等特化樹種
2. **一般樹轉二元樹（9.3）**：用三條規則把任意分支數的一般樹壓平成二元樹，複用所有二元樹演算法
3. **二元樹走訪與重建（9.4）**：系統比較 Pre-order、In-order、Post-order、Level-order 四種走訪，並說明如何用「中序 + 前／後序」唯一還原整棵樹
4. **Huffman's Tree 與應用總覽（9.5–9.6）**：透過路徑長恆等式與優先佇列建構最優變長編碼樹，最後整理樹在作業系統、資料庫與編譯器中的核心用途

---

## 重點 1：樹的遞迴定義與核心術語（9.1）

**Tree（樹）** 是天生遞迴的階層結構：指定一個**根節點（root node）**，其餘節點切分成若干互斥非空集合，每個集合本身又是一棵**子樹（sub-tree）**。若根指標 `R = NULL`，代表空樹。

> **原文引用（p.279）**
> "A tree is recursively defined as a set of one or more nodes where one node is designated as the root of the tree and all the remaining nodes can be partitioned into non-empty sets each of which is a sub-tree of the root."

本章建立後續所有樹章節共用的術語表（p.279–280）：

| 術語（英文） | 定義（依原書） |
|---|---|
| **Root node**（根節點） | 樹最頂端的節點；唯一沒有父節點、且 **in-degree = 0** 的節點 |
| **Leaf / Terminal node**（葉節點） | 沒有任何子節點的節點，其 **degree = 0** |
| **Path**（路徑） | 一連串相鄰邊（consecutive edges）組成的序列 |
| **Ancestor / Descendant**（祖先／後代） | 從根到節點路徑上的所有前驅皆為祖先（根無祖先）；從節點往下到葉路徑上的所有後繼皆為後代（葉無後代） |
| **Level number**（層號） | 根節點定義為 **Level 0**，每個子節點的層號為 `parent's level + 1` |
| **Degree / In-degree / Out-degree** | 節點的**度數（degree）**＝子節點個數；**in-degree**＝連入邊數；**out-degree**＝連出邊數 |

**要記住的觀點**：樹的定義本身就是遞迴——每個節點都是某棵子樹的根，這也是後續幾乎所有樹演算法都能自然寫成遞迴的原因。

---

## 重點 2：General Trees（一般樹）與 Forests（森林）（9.2.1–9.2.2）

本書將樹分為 6 大類（p.280）：General trees、Forests、Binary trees、Binary search trees、Expression trees、Tournament trees。

- **General Tree（一般樹，9.2.1）**：每個節點可以有**任意個（0 個或多個）子樹**，不同節點的分支數也不必一致（若固定每節點 3 棵子樹則稱 **ternary tree**）。實作上的痛點在於分支數不固定：一旦節點超過預設上限就難以擴充，搜尋、走訪、增刪演算法都得處理多重分支；改用圖（graph）表示又會失去樹的操作優勢，因此最佳做法是**轉換成二元樹**。

> **原文引用（p.280）**
> "To overcome the complexities of a general tree, it may be represented as a graph data structure (to be discussed later), thereby losing many of the advantages of the tree processes. Therefore, a better option is to convert general trees into binary trees."

- **Forest（森林，9.2.2）**：多棵互斥樹的聯集（disjoint union of trees），或定義為「0 棵或多棵一般樹的有序集合」。樹與森林可雙向互轉：
  - **樹 → 森林**：刪掉根節點與連往 Level 1 的所有邊（或任一節點正下方的所有子樹即構成一座森林）
  - **森林 → 樹**：新增一個共同根節點，把森林中每棵樹的根接成它的子節點

> **原文引用（p.281）**
> "A forest can also be defined as an ordered set of zero or more general trees. While a general tree must have a root, a forest on the other hand may be empty because by definition it is a set, and sets can be empty."

**要記住的觀點**：一般樹因為分支度不固定而難寫演算法；森林則是「允許為空」的多棵樹集合，加一顆根就能收斂成單一樹。

---

## 重點 3：Binary Tree（二元樹）的定義、形狀性質與高度上下界（9.2.3）

**Binary Tree（二元樹）** 限制每個節點最多只有 2 個子節點（**left child** 與 **right child**），分別領著左子樹 $T_1$ 與右子樹 $T_2$。即使是葉節點，也視為擁有「空的左子樹」與「空的右子樹」。

> **原文引用（p.281）**
> "A binary tree is recursive by definition as every node in the tree contains a left sub-tree and a right sub-tree. Even the terminal nodes contain an empty left sub-tree and an empty right sub-tree."

除了基本親子與兄弟（**siblings / brothers**：同層且同父）之外，原書特別區分幾個容易混淆的幾何名詞（p.282）：

- **Similar binary trees（相似二元樹）**：兩棵樹具有**相同結構**（節點內容可不同）
- **Copies（複製樹）**：結構相同，且每個對應節點的**內容也完全相同**
- **Edge（邊）**：$n$ 個節點的二元樹**恰好有 $n - 1$ 條邊**（除根以外每個節點各有一條邊連向父節點）
- **Depth（深度）**：從根到節點 $N$ 的**路徑長度（邊數）**，故**根的深度為 0**
- **Height（樹高）**：從根到最深節點路徑上的**節點總數**，故**只有根節點的樹高度為 1**（留意：本書的 Depth 算邊數從 0 起跳，Height 算節點數從 1 起跳）

> **原文引用（p.282）**
> "A binary tree of n nodes has exactly n – 1 edges because every node except the root node is connected to its parent via an edge."

> **原文引用（p.282）**
> "Height of a tree It is the total number of nodes on the path from the root node to the deepest node in the tree. A tree with only a root node has a height of 1."

**高度與節點數的數學上下界**（p.282）：
- 高度為 $h$ 的二元樹，**最少有 $h$ 個節點**（每層 1 個，退化成鏈結串列），**最多有 $2^h - 1$ 個節點**（每層 $r$ 塞滿 $2^r$ 個節點，等比級數 $1 + 2 + 4 + \dots + 2^{h-1} = 2^h - 1$）。
- 反推：擁有 $n$ 個節點的二元樹，高度 $h$ 落在 **$\lceil \log_2(n+1) \rceil \le h \le n$**（原書記為至少 $\log_2(n+1)$、至多 $n$）。

> **原書文字勘誤備註**：p.282 內文在解釋 $2^h - 1$ 時寫成 *"every level will have at least one node and can have at most 2 nodes"*，應為「每個節點最多有 2 個子節點（第 $r$ 層最多 $2^r$ 個節點）」之筆誤；另 p.283 稱 1,000,000 個節點的完全二元樹高度為 21，實則 $\lceil \log_2(10^6 + 1) \rceil = 20$（$2^{20} = 1{,}048{,}576$）。

**要記住的觀點**：二元樹的效能落差全看形狀——平衡時樹高壓在 $O(\log n)$，最壞退化成單邊斜樹時高度暴增至 $n$。

---

## 重點 4：Complete Binary Tree（完全二元樹）與 Extended Binary Tree（擴展二元樹）（9.2.3）

二元樹有兩種在後續章節反覆出現的特殊形態（p.282–283）：

1. **Complete Binary Tree（完全二元樹）**：
   - 除了最後一層之外，**每一層都完全填滿**（第 $r$ 層有 $2^r$ 個節點）
   - 最後一層的所有節點都**盡量靠左排列**（中間不可跳空）
   - 若將 $n$ 個節點由上而下、由左而右以 **1-based 編號 $1 \dots n$**，親子索引可直接用算術算出，完全不需指標：
     - 節點 $K$ 的左子 $= 2K$、右子 $= 2K + 1$
     - 節點 $K$ 的父節點 $= \lfloor K / 2 \rfloor$
     - 樹高為 $H_n = \lceil \log_2(n + 1) \rceil$（原書以 $T_{13}$ 示範，4 層高）

> **原文引用（p.282）**
> "A complete binary tree is a binary tree that satisfies two properties. First, in a complete binary tree, every level, except possibly the last, is completely filled. Second, all nodes appear as far left as possible."

2. **Extended Binary Tree（擴展二元樹，又稱 2-tree）**：
   - 每個節點要嘛**沒有子節點（0 個）**，要嘛**恰好有 2 個子節點**。
   - 把任意普通二元樹的**每一個空子樹（NULL 位置）都補上一個新節點**，就得到擴展二元樹：原本的節點稱為 **internal nodes（內部節點，圖中畫圓形）**，新補上的節點稱為 **external nodes（外部節點，圖中畫方形）**。這個概念是後面 9.5 節計算外部路徑長與 Huffman Tree 的基礎。

> **原文引用（p.283）**
> "A binary tree T is said to be an extended binary tree (or a 2-tree) if each node in the tree has either no child or exactly two children."

**要記住的觀點**：Complete Binary Tree 是 Heap 用陣列無指標儲存的基礎；Extended Binary Tree（2-tree）則把「空指標」具象化成外部節點，方便分析路徑長。

---

## 重點 5：Binary Tree 的兩種記憶體表示法：Linked vs. Sequential（9.2.3）

在主記憶體中維護二元樹有兩種標準做法（p.283–285）：

### 1. Linked Representation（鏈結表示法）
每個節點由三欄構成（`left`、`data`、`right`），外加指向根節點的 `ROOT` 指標（空子樹為 `NULL`）：

```c
struct node {
    struct node *left;
    int data;
    struct node *right;
};
```

書中 Fig. 9.11 與 Example 9.1（p.284）亦展示以三條平行陣列 `LEFT[]`、`DATA[]`、`RIGHT[]` 模擬鏈結配置（`-1` 表 `NULL`，另維護 `AVAIL` 指向空閒槽位串列），方便在無動態指標的環境中追蹤節點位址。

### 2. Sequential Representation（循序陣列表示法）
使用單一一維 1-based 陣列 `TREE[]`：
- 根節點放 `TREE[1]`（若 `TREE[1] == NULL` 代表空樹）
- 位於索引 `K` 的節點，其左右子節點固定放 `TREE[2*K]` 與 `TREE[2*K + 1]`
- 若樹高為 $h$，陣列最大需開到 **$2^h - 1$** 格；缺席的節點以 `NULL` 佔位

> **原文引用（p.285）**
> "Sequential representation of trees is done using single or one-dimensional arrays. Though it is the simplest technique for memory representation, it is inefficient as it requires a lot of memory space."

| 比較項目 | Linked Representation | Sequential Representation |
|---|---|---|
| 空間效率 | 只為實際存在的節點配置記憶體（多兩支指標開銷） | 高度 $h$ 需預留 $2^h - 1$ 格；非完全二元樹（尤其斜樹）浪費極大 |
| 實作難度 | 需動態配置與指標管理 | 最簡單，純陣列索引運算 |
| 適用樹形 | 任意形狀的二元樹（BST、運算式樹等） | 緊密填滿的樹（如 Complete Binary Tree / Binary Heap） |

**要記住的觀點**：循序陣列只對 Complete Binary Tree 省空間；一般形狀不規則的二元樹應一律採用 Linked 表示法。

---

## 重點 6：Binary Tree 的三大特化家族：BST、Expression Tree 與 Tournament Tree（9.2.4–9.2.6）

本章先簡介三種以二元樹為骨架的應用結構（p.285–286）：

1. **Binary Search Tree（二元搜尋樹，9.2.4）**：又稱 **ordered binary tree（有序二元樹）**，節點依大小順序排列（詳見第 10 章）。
2. **Expression Tree（運算式樹，9.2.5）**：用來表示代數運算式，**運算元（operands）在葉節點、運算子（operators）在內部節點**，層級自然反映運算子優先權與括號（不需另外存括號）。
   - 例：`Exp = (a - b) + (c * d)`（Fig. 9.13），根為 `+`，左子樹為 `a - b`，右子樹為 `c * d`。
   - 例：`a + b / c * d - e`（Example 9.4），依優先權先括號化為 `((a + ((b / c) * d)) - e)` 再建樹，最後執行的 `-` 在樹根。
3. **Tournament Tree（錦標賽樹，9.2.6）**：又稱 **selection tree（選擇樹）** 或 **winner tree（勝者樹）**，模擬淘汰賽流程——所有外部節點代表參賽者，每個內部節點記錄左右子節點對決後的勝者，樹根即總冠軍（若改記敗者則稱 **loser tree**）。例如 8 位選手 $a \dots h$ 共打 3 輪，4 → 2 → 1 場（Fig. 9.14）。

> **原文引用（p.286）**
> "In a tournament tree (also called a selection tree), each external node represents a player and each internal node represents the winner of the match played between the players represented by its children nodes."

**要記住的觀點**：同一個「左右兩指標」的二元樹骨架，只要賦予節點不同語意，就能分別化身搜尋結構、編譯器語法樹與多路選擇樹。

---

## 重點 7：General Tree 轉 Binary Tree（Left-Child Right-Sibling 規則）（9.3）

為了對任意一般樹套用二元樹演算法，9.3 節給出精確的三條轉換規則（p.286–287）：

- **Rule 1**：二元樹的根 ＝ 一般樹的根（因根沒有右兄弟，轉換後**根的右子節點必為 NULL**）
- **Rule 2**：節點在二元樹的**左子節點** ＝ 該節點在一般樹的**最左子節點（leftmost child）**
- **Rule 3**：節點在二元樹的**右子節點** ＝ 該節點在一般樹的**右鄰兄弟（right sibling）**

> **原文引用（p.286）**
> "The rules for converting a general tree to a binary tree are given below. Note that a general tree is converted into a binary tree and not a binary search tree."

![General Tree 轉 Binary Tree（Left-Child Right-Sibling 規則）](images/ch09-general-to-binary.png)

對照上圖（Example 9.5，p.286–287）的轉換直覺：原樹裡每條「連到最左小孩」的邊保留成**左子邊（藍）**，同一層兄弟由左到右串成**右子鏈（橘）**，其餘非最左小孩對父節點的邊全部斷開。轉換後的二元樹未必飽滿，但保有 100% 原階層資訊且每個節點只需兩支指標。

**要記住的觀點**：「左連長子、右連兄弟」把任意分支度的樹無損壓縮進標準二元樹結構，代價僅是樹高可能變深。

---

## 重點 8：Binary Tree 的四種走訪（Pre-order / In-order / Post-order / Level-order）（9.4.1–9.4.4）

**Tree Traversal（樹走訪）** 是以系統化方式拜訪樹中每個節點恰好一次。因為樹是非線性結構，拜訪順序不只一種（p.287–289）。

> **原文引用（p.287）**
> "Traversing a binary tree is the process of visiting each node in the tree exactly once in a systematic way. Unlike linear data structures in which the elements are traversed sequentially, tree is a non-linear data structure in which the elements can be traversed in many different ways."

前三種深度走訪的差異全在於**「何時存取根節點（Node）」**（左子樹永遠先於右子樹）：

| 走訪名稱 | 別名 | 順序 | 核心遞迴動作 | 書中代表應用 |
|---|---|---|---|---|
| **Pre-order**（前序，9.4.1） | Depth-first / **NLR** | 根 → 左 → 右 | 先印 `DATA`，再走 `LEFT`、`RIGHT` | 從 Expression Tree 取出 **prefix（前序）表示式** |
| **In-order**（中序，9.4.2） | Symmetric / **LNR** | 左 → 根 → 右 | 先走 `LEFT`，印 `DATA`，再走 `RIGHT` | 依大小遞增列出 **BST** 所有元素（第 10 章） |
| **Post-order**（後序，9.4.3） | **LRN** | 左 → 右 → 根 | 先走 `LEFT`、`RIGHT`，最後印 `DATA` | 從 Expression Tree 取出 **postfix（後序）表示式** |
| **Level-order**（層序，9.4.4） | Breadth-first | 逐層由左至右 | 該層全部拜訪完才進入下一層 | 按階層廣度展開（書中以圖例示範，未給佇列偽代碼） |

三種遞迴走訪的統一骨架（整理自 Figs. 9.16–9.18，p.288–289；以 Pre-order 為例，只需調換 `Write` 位置即得 In-order / Post-order）：

```text
PREORDER(TREE):
    if TREE != NULL:
        Write TREE->DATA          // Pre-order 放這；In-order 放中間；Post-order 放最後
        PREORDER(TREE->LEFT)
        PREORDER(TREE->RIGHT)
```

> **原書勘誤備註**：Figs. 9.16–9.18（p.288–289）將遞迴終止條件寫成 `Repeat Steps 2 to 4 while TREE != NULL`（帶 `[END OF LOOP]`），實作時應為單次判斷 `if (TREE != NULL)`，否則不會結束；另 Example 9.6(b)（p.288）的解答多印了一個 `D`（印成 `A, B, D, C, D, E, F, G, H, I`，正確應為 `A, B, D, C, E, F, G, H, I`）。

**要記住的觀點**：前／中／後序說的都是「根節點相對於左右子樹的拜訪時機」，套在運算式樹上剛好直接吐出前序、中序、後序運算式。

---

## 重點 9：由走訪結果重建 Binary Tree（9.4.5）

單靠一種走訪序列無法唯一還原一棵二元樹。9.4.5 節指出：**至少需要兩種走訪結果，且其中一種必須是 In-order，另一種可為 Pre-order 或 Post-order**（p.290）。

> **原文引用（p.290）**
> "We can construct a binary tree if we are given at least two traversal results. The first traversal must be the in-order traversal and the second can be either pre-order or post-order traversal. The in-order traversal result will be used to determine the left and the right child nodes, and the pre-order/post-order can be used to determine the root node."

重建的遞迴步驟（以 Pre-order + In-order 為例，Fig. 9.20）：
1. **定根**：取 Pre-order 的**第一個元素**作為當前子樹的根（若是 Post-order，則取**最後一個元素**，Fig. 9.21）
2. **切左右**：在 In-order 序列中找到該根的位置——其**左側全部元素**組成左子樹，**右側全部元素**組成右子樹
3. **遞迴還原**：依相同方式對左右子樹各自的序列區段遞迴切分，直到子序列為空

以書中範例 `In-order: D B E A F C G`、`Pre-order: A B D E C F G` 為例：Pre-order 首元 `A` 為根 → 在 In-order 切出左子樹 `DBE` 與右子樹 `FCG` → 下一元素 `B` 為左子樹根（再切出左 `D`、右 `E`），接著 `C` 為右子樹根（切出左 `F`、右 `G`）。

**要記住的觀點**：Pre/Post-order 負責「指認誰是根」，In-order 負責「劃清左邊與右邊」——兩者分工互補，缺了 In-order 就無法決定左右邊界。

---

## 重點 10：Huffman's Tree、路徑長恆等式與變長資料編碼（9.5）

**Huffman Coding（霍夫曼編碼）** 是 David A. Huffman 提出的**無失真資料壓縮（lossless data compression）**熵編碼演算法。相較於 **fixed-length code（定長編碼）**（用 $r$ 個 bit 編 $2^r$ 種字元，不論出現頻率全佔相同長度，Tables 9.1–9.2），Huffman 採用 **variable-length code（變長編碼）**：**出現頻率高的字元配短碼，頻率低的字元配長碼**，大幅壓低總位元數（p.290, 294）。

> **原文引用（p.290）**
> "Huffman coding is an entropy encoding algorithm developed by David A. Huffman that is widely used as a lossless data compression technique. The Huffman coding algorithm uses a variable-length code table to encode a source character where the variable-length code table is derived on the basis of the estimated probability of occurrence of the source character."

### 1. 路徑長與核心恆等式（p.291）
在擴展二元樹（含 $n$ 個內部節點與 $n + 1$ 個外部葉節點；若樹有 $m$ 個葉節點則有 $m - 1$ 個內部節點）中：
- **Internal path length（內部路徑長 $L_I$）**：根到所有內部節點的路徑長總和
- **External path length（外部路徑長 $L_E$）**：根到所有外部節點的路徑長總和
- **恆等式**：$L_E = L_I + 2n$（其中 $n$ 為內部節點數；白話直覺：每把一個葉展開成 1 個內部節點 + 2 個新葉，深度為 $d$ 的該節點會讓 $L_I$ 增加 $d$，而 $L_E$ 失去 $d$ 再加上 $2(d+1)$、淨增 $d + 2$，故每多 1 個內部節點，$L_E - L_I$ 固定多 2）
- **Weighted path length（加權路徑長 $P$）**：若每個外部節點 $N_i$ 帶有權重（頻率）$W_i$、路徑長 $L_i$，則

$$P = W_1 L_1 + W_2 L_2 + \dots + W_n L_n$$

### 2. Huffman 建樹演算法（Priority Queue，p.291–293）
目標是找出**加權外部路徑長 $P$ 最小**的二元樹（這直接等價於總編碼位元數最少）。演算法把所有節點放進**優先佇列（最小權重優先權最高）**，反覆合併最小的兩棵樹（Fig. 9.23）：

```text
Step 1: 為每個字元建立葉節點，連同權重（頻率）放入 Priority Queue
Step 2: while 佇列中的節點數 > 1:
Step 3:     取出權重最小（優先權最高）的兩個節點
Step 4:     建立新內部節點，以這兩節點為左右子節點，權重 = 兩者權重之和
Step 5:     將新內部節點放回 Priority Queue
```

> **原文引用（p.291）**
> "Given n nodes and their weights, the Huffman algorithm is used to find a tree with a minimum-weighted path length. The process essentially begins by creating a new node whose children are the two nodes with the smallest weight, such that the new node's weight is equal to the sum of the children's weight."

### 3. 由樹讀出變長編碼（p.294）
慣例上**往左子節點走標 `0`、往右子節點走標 `1`**；所有字元都在外部葉節點，內部節點只存累計權重，從根走到某字元葉節點的 `0`/`1` 序列即為其編碼：

![Huffman's Tree 變長編碼結構與建樹流程](images/ch09-huffman-coding.png)

**要記住的觀點**：Huffman 演算法永遠優先把「最不常出現的兩個節點」往下推並合併，藉此把高頻字元留在靠近根的淺層，最小化加權外部路徑長 $P = \sum W_i L_i$。

---

## 重點 11：樹的實務應用總覽（9.6）

書末 9.6 節（p.294–295）歸納樹在系統軟體與資料工程中的 9 大用途，同時預告後續章節的主角：

- **通用資料儲存與高階容器**：存放簡單型別或複雜 `struct` 紀錄；作為實作 **hash tables、sets、maps** 的底層結構
- **作業系統核心排程**：自平衡樹 **Red-black tree（紅黑樹）** 用於多處理器作業系統的 kernel scheduling（詳見第 10 章）
- **磁碟儲存與資料庫索引**：**B-trees** 專門在磁碟上維護樹狀結構、索引大量紀錄，並支援資料庫次要索引（secondary indexes）的**範圍查詢（range criteria）**（詳見第 11 章）
- **編譯器與系統架構**：編譯器建構（語法分析與運算式樹）、**symbol tables（符號表）**資訊存取、資料庫設計、**file system directories（檔案系統目錄）**

> **原文引用（p.295）**
> "A self-balancing tree, Red-black tree is used in kernel scheduling, to preempt massively multi-processor computer operating system use. (We will study red-black trees in next chapter.)"

> **原文引用（p.295）**
> "Another variation of tree, B-trees are prominently used to store tree structures on disc. They are used to index a large number of records. (We will study B-Trees in Chapter 11.)"

**要記住的觀點**：本章學的二元樹只是起點——加上有序性、自平衡與多路分支後，樹便撐起了 OS 排程器、資料庫索引與檔案系統。

---

## 本章總結（原書收尾）

第 9 章末的 *Points to Remember*（p.295）濃縮了全章的關鍵記憶點：

1. **樹與二元樹結構**：樹以遞迴方式表達階層資料；二元樹每節點最多 2 個後繼，葉節點 degree 為 0，$n$ 個節點必有 $n - 1$ 條邊。
2. **高度與節點數邊界**：高度 $h$ 的二元樹有 $h \sim 2^h - 1$ 個節點；$n$ 節點二元樹高度介於 $\log_2(n+1) \sim n$；根深度為 0 且為唯一 in-degree 為 0 的節點。
3. **特殊二元樹**：Complete Binary Tree 除最後一層全滿且盡量靠左；Extended Binary Tree（2-tree）每節點必為 0 或 2 子節點。
4. **三種深度走訪與 Huffman**：Pre-order（NLR，抽前序式）、In-order（LNR）、Post-order（LRN）；Huffman coding 依字元估計出現機率建立變長碼表。

> **原文引用（p.295）**
> "A tree is a data structure which is mainly used to store hierarchical data. A tree is recursively defined as collection of one or more nodes where one node is designated as the root of the tree and the remaining nodes can be partitioned into non-empty sets each of which is a sub-tree of the root."

---

## 精選習題／思考題

- **Review Question 2**（p.295）：二元樹在記憶體中有哪兩種表示法？你偏好哪一種，為什麼？（比較 Linked vs. Sequential 在稀疏／完全二元樹上的空間浪費）
- **Review Question 3 & 13**（p.295–296）：分別列出擁有 3 個節點與 4 個節點的所有「不相似（non-similar）」二元樹。（體驗結構組合數，即 Catalan 數的直覺）
- **Review Question 4 & 8**（p.295–296）：將後序式 `AB+C*D-` 畫成運算式樹；將前序式 `-/ab*+bcd` 轉成中序式並畫出運算式樹。
- **Review Question 10–12**（p.296）：100 個節點的 BST 最多有幾層？32 個節點的樹最大高度是多少？二元樹第 3、4、12 層最多各有幾個節點？（檢驗 $2^r$ 與斜樹邊界）
- **Review Question 16–17 & True/False 8**（p.297）：計算給定三棵樹 $T_1, T_2, T_3$ 的加權路徑長並求各字元的 Huffman 編碼；並判斷「內部路徑長是否為根到外部節點之路徑長總和」（辨別 $L_I$ 與 $L_E$ 定義）。

---

## 我的整理：本章帶走的 4 句話

1. **樹把資料從「一條線」升級成「階層」**：$n$ 節點必有 $n - 1$ 條邊，形狀決定生死——二元樹高度落在 $\lceil \log_2(n+1) \rceil$ 到 $n$ 之間。
2. **「左連長子、右連兄弟」統一了所有樹**：任何一般樹都能無損轉成二元樹，不必為不固定的分支度重寫演算法；而 Complete Binary Tree 更能直接壓平進 1-based 陣列。
3. **四種走訪 + 雙序重建是二元樹的基本功**：前／中／後序決定根的拜訪時機（對應前／中／後序運算式），而「中序劃左右 + 前／後序定樹根」可唯一還原整棵樹。
4. **Huffman 樹用貪心合併最小化加權路徑長**：藉優先佇列反覆合併權重最小的兩節點，讓高頻字元靠近根拿短碼、低頻字元沉入深層拿長碼，直接達成無失真壓縮。

---

## 知識樹定位與對應

- **知識樹位置**：`Ch.6 Linked Lists`（動態節點與指標）+ `Ch.7 Stacks`（遞迴與運算式前中後序）+ `Ch.8 Queues`（層序與優先佇列概念） → **本章 `Ch.9 Trees`** → `Ch.10 Efficient Binary Trees（BST / AVL / Red-Black / Splay）` + `Ch.11 Multi-way Search Trees（B-Tree / Trie）` + `Ch.12 Heaps（完全二元樹應用）`
- **另一本書對應**：
  - [CLRS 第 10 章 Elementary Data Structures（10.3 Representing rooted trees）](../clrs/ch10-elementary-data-structures.md)：CLRS 在 10.3 節專講 **Left-Child, Right-Sibling** 指標表示法（對應本章 9.3 節一般樹轉二元樹），語法精煉且不帶大量實例圖解；二元樹幾何定義則收納在 CLRS 附錄 B.5。
  - [CLRS 第 15 章 Greedy Algorithms（15.3 Huffman codes）](../clrs/ch15-greedy-algorithms.md)：Thareja 以直覺步驟與手動追蹤示範 Huffman 建樹與編碼表，**未證明最優性**；CLRS 則把 Huffman 放在貪心演算法章節，完整證明 **Greedy-Choice Property（貪心選擇性質）** 與 **Optimal Substructure（最優子結構）**，並明確分析搭配 min-heap 的 $O(n \log n)$ 時間複雜度。
- **本專案實作對應**：[15-binary-tree/README.md](../../15-binary-tree/README.md)（C 語言實作二元樹節點、由層序陣列建樹、四種走訪的遞迴與迴圈版、計算大小與高度、`build_pre_in` 前序＋中序重建與 5 題 LeetCode；Huffman 編碼與 Tournament Tree 本專案未獨立實作）
