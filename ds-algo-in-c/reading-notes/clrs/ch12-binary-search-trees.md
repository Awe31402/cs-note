# 第 12 章：Binary Search Trees（二元搜尋樹）

> 對應原書 PDF p.418–441｜**完整版**

## 這章在幹嘛

上一章的雜湊表（Hash Table）擅長精確查找，但不維護鍵值順序；堆積（Heap）擅長取極值，卻無法快速任意搜尋。本章主角 **Binary Search Tree（BST，二元搜尋樹）** 把排序規則直接寫進二元樹的指標結構，一次支援全部 7 大動態集合操作（`SEARCH`、`MINIMUM`、`MAXIMUM`、`PREDECESSOR`、`SUCCESSOR`、`INSERT`、`DELETE`），讓同一份資料結構既可當**字典（dictionary）**也可當**優先佇列（priority queue）**。

整章圍繞一個核心命題展開——**所有基本操作的耗時都正比於樹高 $h$**（完全二元樹為 $\Theta(\lg n)$，退化成單鏈則為 $\Theta(n)$）：

1. **定義與中序走訪（12.1）**：鏈結節點表示、BST 性質，以及用代入法證明 `INORDER-TREE-WALK` 在 $\Theta(n)$ 時間內依序印出所有鍵值
2. **五大查詢操作（12.2）**：搜尋（遞迴 vs. 迴圈展開）、極值、以及**不比較鍵值**即可定位的後繼／前驅，全數 $O(h)$
3. **動態修改操作（12.3）**：靠尾隨父指標完成的 `TREE-INSERT`，以及透過子樹移植原語 `TRANSPLANT` 精細處理四種情況的 `TREE-DELETE`（避免外部指標過期）
4. **延伸專題（Problems 12-1–12-4）**：重複鍵退化陷阱、Radix Tree（Trie）線性時間字串排序、隨機建樹與 `RANDOMIZED-QUICKSORT` 的深度同構、Catalan 數計數

---

## 重點 1：BST 的定位、節點結構與二元搜尋樹性質

CLRS 開篇先點出搜尋樹在動態集合中的全能角色與效能瓶頸：

> **原文引用（PDF p.418）**
> "The search tree data structure supports each of the dynamic-set operations listed on page 250: SEARCH, MINIMUM, MAXIMUM, PREDECESSOR, SUCCESSOR, INSERT, and DELETE. Thus, you can use a search tree both as a dictionary and as a priority queue."

> **原文引用（PDF p.418）**
> "Basic operations on a binary search tree take time proportional to the height of the tree. For a complete binary tree with n nodes, such operations run in Θ(lg n) worst-case time. If the tree is a linear chain of n nodes, however, the same operations take Θ(n) worst-case time."

在記憶體表示上，CLRS 沿用第 10.3 節的鏈結結構（PDF p.419）：每個節點除了 `key` 與附屬資料（satellite data）外，包含三個指標欄位 **`left`、`right`、`p`（parent）**；缺少子節點或父節點時填 `NIL`。整棵樹以 `T.root` 指向根節點（空樹為 `NIL`），且 `T.root` 是樹中唯一滿足 `p == NIL` 的節點。

整棵樹維持唯一的核心不變量——**Binary-Search-Tree Property（二元搜尋樹性質）**：

> **原文引用（PDF p.420）**
> "Let x be a node in a binary search tree. If y is a node in the left subtree of x, then y.key ≤ x.key. If y is a node in the right subtree of x, then y.key ≥ x.key."

幾個容易忽略的細節（Figure 12.1，PDF p.420–421）：
- **允許相等鍵值兩側存在**：CLRS 的定義兩邊都帶等號（`≤` 與 `≥`），例如 Fig. 12.1 中鍵值 `5` 可同時出現在節點 `5` 的右子樹。
- **同一組鍵值不對應唯一的樹形**：同樣是 `{2, 5, 5, 6, 7, 8}`，Fig. 12.1(a) 樹高僅為 `2`，Fig. 12.1(b) 卻拉長到高度 `4`。這預告了第 13 章紅黑樹（Red-Black Tree）的必要性——書中亦先指出：即使不刻意平衡，以隨機順序建樹的期望高度仍為 $O(\lg n)$（第 4 版正文不另作證明，改於 Problem 12-3 證明平均節點深度）。

**要記住的觀點**：BST 性質約束的是「整個左／右子樹」而非僅限直接子節點；且同一集合可以長出高度懸殊的樹，這決定了操作效能的生死。

---

## 重點 2：中序走訪 `INORDER-TREE-WALK` 與 $\Theta(n)$ 代入法證明

因為 BST 性質對每棵子樹遞迴成立，只要按照「先走左子樹 → 印出自己 → 再走右子樹」的 **Inorder Tree Walk（中序走訪）**，就能直接依非遞減順序印出全樹鍵值（PDF p.421；書中同步提及 preorder 先印根、postorder 後印根）：

```text
INORDER-TREE-WALK(x)
1  if x != NIL
2      INORDER-TREE-WALK(x.left)
3      print x.key
4      INORDER-TREE-WALK(x.right)
```

正確性由 BST 性質配合結構歸納法直接得證。至於時間複雜度，CLRS 給出 **Theorem 12.1**：走訪 $n$ 節點子樹必花 $\Theta(n)$ 時間。

> **原文引用（PDF p.421）**
> "It takes Θ(n) time to walk an n-node binary search tree, since after the initial call, the procedure calls itself recursively exactly twice for each node in the tree—once for its left child and once for its right child."

**Theorem 12.1 的代入法（Substitution Method）證明直覺**（PDF p.422）：
- 顯然每個節點都會造訪，故下界 $T(n) = \Omega(n)$。
- 設空子樹耗時 $T(0) = c$；對 $n > 0$，若左子樹有 $k$ 個節點、右子樹有 $n - k - 1$ 個節點，函式本體（不含遞迴）耗時至多 $d$，則遞迴式為：
  $$T(n) \le T(k) + T(n - k - 1) + d$$
- **關鍵一步（為何不能只猜 $T(n) \le a n$？）**：因為每次呼叫都會碰到兩側的 `NIL` 葉端（各有常數成本 $c$），直接猜 $a n$ 會因為多出一個 $+d$ 而扣不掉！CLRS 猜測上界 **$T(n) \le (c + d)n + c$**：
  - 基底 $n = 0$：$(c+d)\cdot 0 + c = c = T(0)$ 成立。
  - 歸納步代入：$((c+d)k + c) + ((c+d)(n-k-1) + c) + d = (c+d)n + c - (c+d) + c + d = (c+d)n + c$，多出來的 $-(c+d)$ 精準把多餘的 $+c + d$ 抵消！

**要記住的觀點**：中序走訪之所以是 $\Theta(n)$，是因為每個節點精確觸發 2 次遞迴呼叫；代入法裡多加的那個常數項 $+c$，正好吸收掉每一步的固定開銷 $d$ 與空子樹成本 $c$。

---

## 重點 3：搜尋與極值查詢——遞迴、迴圈展開與 $O(h)$ 路徑

第 12.2 節介紹五種不改動樹結構的查詢操作，前三個皆沿著「從根往下的單一簡單路徑」推進（PDF p.423–426）：

```text
TREE-SEARCH(x, k)                      ITERATIVE-TREE-SEARCH(x, k)
1  if x == NIL or k == x.key           1  while x != NIL and k != x.key
2      return x                        2      if k < x.key
3  if k < x.key                        3          x = x.left
4      return TREE-SEARCH(x.left, k)   4      else x = x.right
5  else return TREE-SEARCH(x.right, k) 5  return x
```

- **遞迴展開（Unrolling Recursion）的工程意義**：`TREE-SEARCH` 每次只往左或往右其中一邊遞迴（屬於尾遞迴），CLRS 刻意並列 `ITERATIVE-TREE-SEARCH`，用單純 `while` 迴圈省去函式呼叫堆疊開銷。

> **原文引用（PDF p.425）**
> "Since the TREE-SEARCH procedure recurses on either the left subtree or the right subtree, but not both, we can rewrite the algorithm to “unroll” the recursion into a while loop. On most computers, the ITERATIVE-TREE-SEARCH procedure on the facing page is more efficient."

- **最小值與最大值（`TREE-MINIMUM` / `TREE-MAXIMUM`）**：由 BST 性質，只要 `x.left != NIL`，最小值必在左子樹內，因此一路追 `x = x.left` 直到 `x.left == NIL` 即得最小值；`TREE-MAXIMUM` 完全對稱，一路追 `x.right`。
- **複雜度**：三者皆只沿根往下走一條簡單路徑，最多經過 $h + 1$ 個節點，因此最壞時間均為 **$O(h)$**。

**要記住的觀點**：搜尋與極值查詢不需要回溯、每步排除一整側子樹；實務寫法永遠優先用迴圈版 `ITERATIVE-TREE-SEARCH`。

---

## 重點 4：中序後繼 `TREE-SUCCESSOR` 與前驅——「不比較鍵值」的兩類結構定位

若所有鍵值互異，節點 `x` 的**後繼（successor）**就是鍵值嚴格大於 `x.key` 中最小的那個節點；但為了涵蓋重複鍵，CLRS 給出更嚴謹的統一定義：

> **原文引用（PDF p.426）**
> "If all keys are distinct, the successor of a node x is the node with the smallest key greater than x.key. Regardless of whether the keys are distinct, we define the successor of a node as the next node visited in an inorder tree walk."

令人驚豔的是，靠著節點內建的 `p`（父指標），**`TREE-SUCCESSOR` 完全不需要比較任何鍵值**，純粹看樹的拓撲結構分成兩種情況（PDF p.427）：

1. **Case 1（`x` 有右子樹，`x.right != NIL`）**：中序走訪印完 `x` 後緊接著進入 `x.right`，因此後繼就是右子樹最左邊的節點——直接呼叫 `TREE-MINIMUM(x.right)`。
2. **Case 2（`x` 無右子樹，`x.right == NIL`）**：代表以 `x` 為根的子樹已走訪完畢，必須往上回到「還沒印出的最低祖先」——也就是**最低的那個祖先 `y`，使得 `y.left` 也是 `x` 的祖先**（包含 `x` 本身）。做法是沿 `p` 往上爬，只要 `x` 還是 `y` 的右子就繼續爬，一旦脫離右鏈（或爬到 `NIL`，表示 `x` 本身已是全樹最大）即停止。

> **原文引用（PDF p.427）**
> "On the other hand, as Exercise 12.2-6 asks you to show, if the right subtree of node x is empty and x has a successor y, then y is the lowest ancestor of x whose left child is also an ancestor of x. In Figure 12.2(d), the successor of the node with key 13 is the node with key 15. To find y, go up the tree from x until you encounter either the root or a node that is the left child of its parent."

```text
TREE-SUCCESSOR(x)
1  if x.right != NIL
2      return TREE-MINIMUM(x.right)
3  else
4      y = x.p
5      while y != NIL and x == y.right
6          x = y
7          y = y.p
8      return y
```

![BST 查詢路徑與中序後繼的兩種結構情況](images/ch12-bst-queries.png)

`TREE-PREDECESSOR` 與之完全左右對稱。兩種情況不是一路往下就是一路往上，皆走單一簡單路徑，因此總結為 **Theorem 12.2**（PDF p.428）：`SEARCH`、`MINIMUM`、`MAXIMUM`、`SUCCESSOR`、`PREDECESSOR` 在高度為 $h$ 的 BST 上皆於 **$O(h)$** 時間完成。

**要記住的觀點**：找後繼記住口訣——「有右子就進右邊往左到底；沒右子就往上爬到第一次從左邊連上父親」，全程不比一次鍵值。

---

## 重點 5：插入操作 `TREE-INSERT` 與尾隨指標（Trailing Pointer）技巧

插入新節點 `z`（前置假設 `z.key` 已填好，且 `z.left = z.right = NIL`）的流程跟搜尋一樣，從根一路往下找該掛接的 `NIL` 空位（PDF p.430）：

```text
TREE-INSERT(T, z)
 1  x = T.root            // 正在與 z 比較的節點
 2  y = NIL               // 尾隨指標：記錄 x 的父節點
 3  while x != NIL
 4      y = x
 5      if z.key < x.key
 6          x = x.left
 7      else x = x.right
 8  z.p = y
 9  if y == NIL
10      T.root = z        // 原樹為空
11  elseif z.key < y.key
12      y.left = z
13  else y.right = z
```

**為什麼需要額外維護尾隨指標 `y`？**

> **原文引用（PDF p.430）**
> "The procedure needs the trailing pointer y, because by the time it finds the NIL where z belongs, the search has proceeded one step beyond the node that needs to be changed."

這一段的幾個實作重點（PDF p.430–431）：
- 當 `while` 迴圈跳出時，`x` 已經變成 `NIL`，失去指向父節點的線索；尾隨指標 `y` 正好停在要改寫 `left` 或 `right` 的那個目標父節點上。
- `if y == NIL` 優雅地處理了「插入空樹」的邊界，此時直接把 `T.root` 設為 `z` 且 `z.p = NIL`。
- 注意第 5、11 行採用嚴格小於 `<`：**當 `z.key == x.key` 時會一律落進 `else` 往右走**——這維持了 BST 性質，卻會在大量相同鍵值時埋下退化隱患（見重點 9）。
- 由於只沿根往下走一條簡單路徑，時間複雜度為 **$O(h)$**。

**要記住的觀點**：BST 插入永遠把新節點掛在葉端空位；維護尾隨指標 `y` 是「停在 `NIL` 前一步」的標準鏈結技巧。

---

## 重點 6：子樹移植原語 `TRANSPLANT`——把刪除的指標改寫抽離成乾淨模組

進入刪除之前，CLRS 先設計了一個精巧的輔助子程序 **`TRANSPLANT(T, u, v)`**（PDF p.433–434），專門負責「把以 `u` 為根的子樹，整棵替換成以 `v` 為根的子樹」：

```text
TRANSPLANT(T, u, v)
1  if u.p == NIL
2      T.root = v
3  elseif u == u.p.left
4      u.p.left = v
5  else u.p.right = v
6  if v != NIL
7      v.p = u.p
```

> **原文引用（PDF p.433）**
> "The subroutine TRANSPLANT replaces one subtree as a child of its parent with another subtree. When TRANSPLANT replaces the subtree rooted at node u with the subtree rooted at node v, node u’s parent becomes node v’s parent, and u’s parent ends up having v as its appropriate child. TRANSPLANT allows v to be NIL instead of a pointer to a node."

設計 `TRANSPLANT` 時有一個**刻意劃清的職責邊界**：

> **原文引用（PDF p.434）**
> "The procedure TRANSPLANT does not attempt to update v.left and v.right. Doing so, or not doing so, is the responsibility of TRANSPLANT’s caller."

也就是說，`TRANSPLANT` **只管「向上接通 `u.p` 與 `v` 之間的雙向連結」**（涵蓋 `u` 是樹根、左子、右子三種狀況，且安全允許 `v == NIL`）；至於 `v` 自己底下要不要重新接上原本 `u` 的左右子樹，交由呼叫端 `TREE-DELETE` 依情境精準控制。單次呼叫耗時 $\Theta(1)$。

**要記住的觀點**：把「根／左子／右子分支 + `v != NIL` 防護」封裝成 `TRANSPLANT`，能讓 `TREE-DELETE` 的主邏輯縮短到 12 行且不易寫漏父指標。

---

## 重點 7：刪除操作 `TREE-DELETE` 的四種情況（關鍵在 `y` 是否緊貼 `z`）

從概念上看，刪除節點 `z` 分三類（0 個小孩、1 個小孩、2 個小孩）；其中**雙子情況最棘手**——必須找 `z` 的中序後繼 `y` 來頂替 `z`。因為 `z` 有右子樹，其後繼 `y = TREE-MINIMUM(z.right)` **保證沒有左子節點**（Exercise 12.2-5），因此可以輕鬆拔出。

> **原文引用（PDF p.431）**
> "Because y is z’s successor, it cannot have a left child, and y’s original right child moves into y’s original position, with the rest of y’s original right subtree following automatically. This case is the tricky one because, as we’ll see, it matters whether y is z’s right child."

CLRS 把上述三類重新整理成**實作上最簡潔的四種情況**（Figure 12.4，PDF p.432–435）：

| 情況 | 條件 | 指標重接動作 |
|---|---|---|
| **(a) 無左子** | `z.left == NIL` | `TRANSPLANT(T, z, z.right)`（若 `z.right == NIL` 同時涵蓋葉節點！） |
| **(b) 僅有左子** | `z.left != NIL` 且 `z.right == NIL` | `TRANSPLANT(T, z, z.left)` |
| **(c) 雙子且 `y == z.right`** | 後繼 `y` 正好是 `z` 的右子 | `TRANSPLANT(T, z, y)`，再接 `y.left = z.left`（`y.right` 原封不動） |
| **(d) 雙子且 `y != z.right`** | 後繼 `y` 藏在 `z.right` 更深處 | **兩段式**：① 先 `TRANSPLANT(T, y, y.right)` 拔出 `y` 並接 `y.right = z.right`；② 再 `TRANSPLANT(T, z, y)` 頂替 `z` 並接 `y.left = z.left` |

```text
TREE-DELETE(T, z)
 1  if z.left == NIL
 2      TRANSPLANT(T, z, z.right)
 3  elseif z.right == NIL
 4      TRANSPLANT(T, z, z.left)
 5  else y = TREE-MINIMUM(z.right)
 6      if y != z.right
 7          TRANSPLANT(T, y, y.right)
 8          y.right = z.right
 9          y.right.p = y
10      TRANSPLANT(T, z, y)
11      y.left = z.left
12      y.left.p = y
```

![TREE-DELETE 四種情況與 TRANSPLANT 指標重接](images/ch12-bst-delete-cases.png)

為什麼 (c) 跟 (d) 一定要拆開？若 `y == z.right` 卻誤執行第 8 行 `y.right = z.right`，就會造成 `y.right = y`（自我迴圈）的災難！

**Theorem 12.3**（PDF p.435）：`TREE-DELETE` 除第 5 行呼叫 `TREE-MINIMUM` 需 $O(h)$ 外，其餘每行（含 `TRANSPLANT`）皆為 $O(1)$，故 `INSERT` 與 `DELETE` 在高度 $h$ 的 BST 上皆於 **$O(h)$** 時間內完成。

> **原書印刷勘誤備註**：PDF p.434 說明 Case (d)（第 7–9 行）時，括號內寫 `(x in Figure 12.4(c))`，對照圖號實應為 `Figure 12.4(d)`。

**要記住的觀點**：記住 `TREE-DELETE` 的兩個精妙處——「無左子」一網打盡 0 子與僅右子；「雙子」必先判斷 `y != z.right`，決定要不要先拔出 `y` 並接管 `z.right`。

---

## 重點 8：為何 CLRS 用複雜的節點移植，而不用「複製鍵值刪除法」？

許多教科書（甚至包括 CLRS 第 1、2 版！）在刪除雙子節點 `z` 時，會用一種短很多的方法：把後繼 `y` 的 `key` 與附屬資料直接**複製覆蓋**進 `z`，然後真正刪掉節點 `y`。既然更簡單，為何第 4 版要大費周章寫 `TRANSPLANT` 去搬移整個節點？

CLRS 在 *Chapter Notes* 給出了極具工程價值的答案：

> **原文引用（PDF p.441）**
> "Instead of replacing node z by its successor y, delete node y but copy its key and satellite data into node z. The downside of this approach is that the node actually deleted might not be the node passed to the delete procedure. If other components of a program maintain pointers to nodes in the tree, they could mistakenly end up with “stale” pointers to nodes that have been deleted. Although the deletion method presented in this edition of this book is a bit more complicated, it guarantees that a call to delete node z deletes node z and only node z."

換句話說：若系統其他模組（例如優先佇列 handle、外部索引表）直接握著指向節點物件的指標，「複製覆蓋法」會讓原本持有 `y` 指標的呼叫端瞬間拿到**指向已釋放記憶體的過期指標（stale pointer）**，而持有 `z` 指標的人反而悄悄指向了別筆資料。CLRS 的指標移植法確保了「呼叫刪 `z`，被釋放的就嚴格只有 `z` 本尊」，所有其他節點的記憶體位址永久有效。

**要記住的觀點**：複製鍵值法會偷換節點身分並製造 stale pointer；指標移植法雖多寫幾行，但保證了節點位址的穩定性（pointer stability）。

---

## 重點 9：重複鍵值退化陷阱與隨機建樹的 Quicksort 同構

章末 Problems 裡有兩題直接揭示了標準 BST 的效能真相（PDF p.436–439）：

- **Problem 12-1（重複鍵值退化，PDF p.436–437）**：
  - 用原本的 `TREE-INSERT` 連續插入 $n$ 個**相同鍵值**，因為 `z.key < x.key` 永遠為假，每個節點全都往右塞，退化成高度 $n - 1$ 的右偏鏈，總時間暴漲至 **$\Theta(n^2)$**！
  - 書中並列三種補救策略供分析比較：(b) 在每個節點維護布林旗標 `x.b`、遇到相等鍵就左右交替分配（使等值鍵長成近似完全樹）；(c) 在 `x` 處維護一條等值節點的鏈結串列（把等值插入壓回 $O(1)$）；(d) 隨機決定往左或往右。
- **Problem 12-3（隨機建樹的平均節點深度與 Quicksort 同構，PDF p.438–439）**：
  - 定義 **randomly built BST**：從空樹開始，把 $n$ 個鍵值依 $n!$ 種均勻隨機排列之一依序插入。

> **原文引用（PDF p.438）**
> "A randomly built binary search tree on n keys is a binary search tree created by starting with an empty tree and inserting the keys in random order, where each of the n! permutations of the keys is equally likely. In this problem, you will prove that the average depth of a node in a randomly built binary search tree with n nodes is O(lg n). The technique reveals a surprising similarity between the building of a binary search tree and the execution of RANDOMIZED-QUICKSORT from Section 7.3."

  - **核心推導直覺**：定義整棵樹的總路徑長 $P(T) = \sum_{x \in T} d(x, T)$，則 $P(T) = P(T_L) + P(T_R) + n - 1$（每個非根節點深度比在子樹裡多 1）。對所有 $n$ 個等機率的根位置取期望，得到的遞迴式與第 7 章 `RANDOMIZED-QUICKSORT` 的期望比較次數遞迴式（Problem 7-3）完全同型，立得 $P(n) = O(n \lg n)$，故平均節點深度為 **$O(\lg n)$**！
  - 更深一層（小題 f）：BST 的每個節點都在「劃分落進該子樹的鍵值集合」，就像 Quicksort 每一層選出的 pivot——**兩者執行的鍵值比較集合甚至可以完全一模一樣**（只差比較發生的先後次序）。

**要記住的觀點**：插入順序決定 BST 命運——大量重複鍵或有序輸入會退化成 $\Theta(n^2)$；隨機排列建樹則在結構上等價於 `RANDOMIZED-QUICKSORT`，自然收斂到 $O(\lg n)$ 平均深度。

---

## 重點 10：Radix Tree（Trie）與二元樹計數

章末另外兩題把視野從「比較型 BST」往外延伸到「位元前綴樹」與「組合計數」（PDF p.437–440）：

- **Problem 12-2（Radix Trees / Trie，PDF p.437–438）**：
  - 面對一組總位元長度為 $n$ 的相異二進位字串集合 $S$，改用 **Radix Tree（亦稱 Trie）**：從根往下，深度 $i$ 遇字元 `0` 往左、遇 `1` 往右。
  - **節點不必存鍵值**！因為「從根到該節點的唯一路徑」本身就編碼了完整字串；沒有對應輸入字串的中間節點僅作路徑橋樑（Figure 12.5 以藍色標示）。

> **原文引用（PDF p.438）**
> "To determine each node’s key, traverse the simple path from the root to that node. There is no need, therefore, to store the keys in the nodes. The keys appear here for illustrative purposes only. Keys corresponding to blue nodes are not in the tree. Such nodes are present only to establish a path to other nodes."

  - 建樹後只要做一次前序（先輸出自己，再走 `0` 分支、後走 `1` 分支）走訪，就能在 **$\Theta(n)$** 時間內依**字典序（lexicographical order）**排完所有字串（例如 Fig. 12.5 輸出 `0, 011, 10, 100, 1011`），突破比較排序的 $\Omega(n \lg n)$ 限制（與第 8 章 Radix Sort 呼應）。
- **Problem 12-4（$n$ 節點二元樹總數，PDF p.439–440）**：
  - 設 $b_n$ 為 $n$ 個節點可構成的相異二元樹數量，滿足 $b_0 = 1$ 及捲積遞迴 $b_n = \sum_{k=0}^{n-1} b_k b_{n-1-k}$。
  - 透過生成函數 $B(x) = x B(x)^2 + 1$ 搭配泰勒展開（或廣義二項式定理），可解出 $b_n = \frac{1}{n+1}\binom{2n}{n}$——即著名的第 $n$ 個 **Catalan Number（卡特蘭數）**，漸近增長達 $\Theta(4^n / n^{3/2})$。

**要記住的觀點**：Radix Tree 用「路徑即鍵值」把字典序字串排序壓到總長度線性 $\Theta(n)$；而 Catalan 數揭示了 $n$ 節點二元樹形狀數量的指數級多樣性。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 12 章末的 *Chapter Notes*（PDF p.441）交代了四個關鍵脈絡：

1. **歷史起源**：BST 似乎是在 **1950 年代末**由多位學者各自獨立發現；**Knuth [261]**（*TAOCP*）對基本 BST 及其眾多變體（包含 Radix Tree）皆有深入討論。
2. **Trie 字源**：Radix Tree 常被稱為 **"trie"**，源自英文單字 **re*trie*val** 的中間四個字母。
3. **刪除實作演進**：詳述為何捨棄第 1、2 版的「複製後繼鍵值刪除法」改採節點移植——為的就是杜絕外部引用指向已刪節點的 **stale pointers**。
4. **靜態最佳化預告**：若建樹前就已知每個鍵值（以及鍵值間空隙）的查詢頻率，可透過動態規劃構造查詢期望成本最小的 **Optimal Binary Search Tree**（預告 **Section 14.5**）。

> **原文引用（PDF p.441）**
> "Binary search trees seem to have been independently discovered by a number of people in the late 1950s. Radix trees are often called “tries,” which comes from the middle letters in the word retrieval. Knuth [261] also discusses them."

> **原文引用（PDF p.441）**
> "Section 14.5 will show how to construct an optimal binary search tree when you know the search frequencies before constructing the tree. That is, given the frequencies of searching for each key and the frequencies of searching for values that fall between keys in the tree, a set of searches in the constructed binary search tree examines the minimum number of nodes."

---

## 精選習題／思考題

- **Exercise 12.1-2 & 12.1-5**（PDF p.422–423）：比較 BST 性質與 Min-Heap 性質的本質差異（為何 Min-Heap 無法在 $O(n)$ 內依序印出？）；並從比較排序 $\Omega(n \lg n)$ 下界反推「任何比較型演算法從任意序列建構 BST 最壞必花 $\Omega(n \lg n)$」。
- **Exercise 12.2-5 & 12.2-7 & 12.2-8**（PDF p.429）：證明雙子節點的後繼必無左子；並證明「先呼叫 1 次 `TREE-MINIMUM`，再連呼 $n-1$ 次 `TREE-SUCCESSOR`」總共只花 $\Theta(n)$（更一般地，任意起點連呼 $k$ 次後繼只花 $O(k + h)$——每條樹邊最多上下各走一次！）。
- **Exercise 12.3-5 & 12.3-7**（PDF p.436）：檢驗 BST 刪除是否具備交換律（先刪 $x$ 再刪 $y$ 是否等於先刪 $y$ 再刪 $x$？）；並思考改用前驅、或對前驅／後繼採「公平交替策略」對實務樹高的影響。
- **Problem 12-1（Binary search trees with equal keys）**（PDF p.436–437）：量化大量等值鍵插入的 $\Theta(n^2)$ 災難，並比較交替旗標、同鍵串列、隨機分支三種策略的漸近表現。
- **Problem 12-2（Radix trees）& Problem 12-3（Randomly built BST）**（PDF p.437–439）：前者把位元字串字典排序壓至 $\Theta(n)$；後者建立隨機 BST 與 `RANDOMIZED-QUICKSORT` 的精確比較同構。

---

## 我的整理：本章帶走的 5 句話

1. **BST 讓所有動態集合操作都收斂到同一個瓶頸——樹高 $h$**：查詢、極值、後繼、前驅、插入、刪除清一色 $O(h)$，完全樹是 $\Theta(\lg n)$，單鏈則是 $\Theta(n)$。
2. **中序走訪是 BST 的靈魂，連找後繼都只需看結構不必比鍵值**：有右子就取右子樹最左；沒右子就往上找到第一個把你掛在左子樹裡的祖先。
3. **`TREE-DELETE` 的精髓在 `TRANSPLANT` 與「區分 `y == z.right`」**：無左子一併處理 0 子與僅右子；雙子時若後繼 `y` 不緊貼 `z`，必須先拔出 `y` 並接管 `z.right`，避免指標自我成環。
4. **CLRS 堅持節點移植而非複製鍵值，是為了 Pointer Stability**：確保外部模組持有的節點指標不會因為刪除別的節點而變成懸垂過期指標。
5. **不平衡的 BST 在有序或重複鍵下會退化，這直接催生了下一章的平衡樹**：隨機建樹雖有 $O(\lg n)$ 期望深度（同構於 Quicksort），但要拿到**最壞情況保證**，就必須進入第 13 章紅黑樹。

---

## 知識樹定位與對應

- **知識樹位置**：`Ch.7 Quicksort（隨機劃分同構）` + `Ch.8 Linear-Time Sorting（比較下界與 Radix 思維）` + `Ch.10 Elementary Data Structures（鏈結二元樹表示）` → **本章 `Ch.12 Binary Search Trees`** → `Ch.13 Red-Black Trees（保證 O(lg n) 樹高）` + `Ch.14 Dynamic Programming（14.5 Optimal BST）` + `Ch.17 Augmenting Data Structures（在搜尋樹擴充順序統計與區間查詢）` + `Ch.18 B-Trees（磁碟多路搜尋樹）`
- **另一本書對應**：
  - [Thareja 第 10 章 Efficient Binary Trees](../thareja/ch10-efficient-binary-trees.md)（10.1–10.2 BST）
    - **關鍵差異**：Thareja 採無父指標的遞迴 C 實作，刪除雙子節點用「**複製前驅／後繼鍵值再遞迴刪**」（對應 CLRS 4e Chapter Notes 點出的 stale pointer 取捨），且未討論 `TREE-SUCCESSOR` 的父指標定位與隨機建樹分析，但額外補充了樹高／內外節點計數／鏡像樹等輔助遞迴函式；CLRS 則專注 `p` 指標結構、`INORDER-TREE-WALK` 代入法證明、`TRANSPLANT` 指標穩定刪除，以及重複鍵與隨機建樹理論。
  - [Thareja 第 11 章 Multi-way Search Trees](../thareja/ch11-multiway-search-trees.md)（11.5 Trie）
    - **關鍵差異**：Thareja 11.5 專節從實務字串檢索角度講解字母表 Trie 並比較 BST／Hash Table；CLRS 則將位元字串版 Radix Tree（Trie）收錄於 Problem 12-2，聚焦於總長度 $\Theta(n)$ 字典序排序。
- **本專案實作對應**：
  - [16-bst/README.md](../../16-bst/README.md)（完全依 CLRS 第 12 章實作之帶 `parent` 指標 C 語言 BST：`TRANSPLANT` 刪除、min/max、後繼/前驅、floor/ceil、CLRS Fig. 12.2 測試與有序輸入退化驗證）
  - [19-trie/README.md](../../19-trie/README.md)（C 語言 `a–z` 字典樹實作，對應本章 Problem 12-2 Radix Tree 概念）
