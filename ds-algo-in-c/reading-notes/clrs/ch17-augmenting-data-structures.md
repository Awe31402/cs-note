# 第 17 章：Augmenting Data Structures（擴充資料結構）

> 對應原書 PDF p.633–654｜**完整版**

## 這章在幹嘛

實務上遇到新需求時，很少需要從零發明全新的資料結構，更常見也更強大的做法是在既有結構（特別是第 13 章的紅黑樹）的節點上**附加額外資訊（augment）**，讓原有修改操作同步維護這些資訊，進而支援原本做不到的高效率查詢。

全章沿著「**具體範例 → 抽象方法論與定理 → 套用設計新結構**」的三段式結構展開：

1. **動態順序統計（17.1）**：在紅黑樹節點加上子樹大小 `x.size`，打造 **Order-Statistic Tree（順序統計樹）**，把第 9 章靜態陣列的 $O(n)$ 順序統計推進成動態集合的 $O(\lg n)$ `OS-SELECT` 與 `OS-RANK`
2. **擴充方法論與紅黑樹擴充定理（17.2）**：歸納擴充資料結構的**四個標準步驟**，並證明 **Theorem 17.1**——只要附加欄位只依賴節點本身與左右子節點且可 $O(1)$ 算出，紅黑樹的插入與刪除就能自動在 $O(\lg n)$ 內維護它
3. **區間樹（17.3）**：直接套用四步驟與 Theorem 17.1，以左端點為鍵、附加子樹最大端點 `x.max`，設計 **Interval Tree（區間樹）**，並用 **Theorem 17.2** 證明 `INTERVAL-SEARCH` 只需沿單一路徑往下找就能在 $O(\lg n)$ 內精準判定重疊

---

## 重點 1：為什麼擴充既有結構，而不是從頭造輪子？

教科書級的基礎結構（雙向鏈結串列、雜湊表、二元搜尋樹）足以應付多數問題，但遇到需要「額外查詢維度」的應用時，**在現有結構上附加欄位**往往比重新設計整套結構來得直接。然而擴充真正的難點不在於「多存一個欄位」，而在於**原有的插入、刪除等修改操作必須在不破壞原有時間複雜度的前提下，同步維持這個附加欄位的正確性**。

> **原文引用（PDF p.633）**
> "Rarely will you need to create an entirely new type of data structure, though. More often, you can augment a textbook data structure by storing additional information in it. You can then program new operations for the data structure to support your application. Augmenting a data structure is not always straightforward, however, since the added information must be updated and maintained by the ordinary operations on the data structure."

**要記住的觀點**：擴充資料結構的成敗關鍵永遠有兩半——「附加欄位能否加速新查詢」，以及「既有修改操作能否低成本地維護它」。

---

## 重點 2：Order-Statistic Tree（順序統計樹）的結構定義與重複鍵值規約

第 9 章能在無序陣列中以 $O(n)$ 找出第 $i$ 小元素（$i$th order statistic），但若集合不斷有元素插入與刪除，每次重跑 $O(n)$ 太慢。**Order-Statistic Tree（順序統計樹）** 以紅黑樹為底層，在每個節點 `x` 除了原有的 `key`、`color`、`p`、`left`、`right` 外，再加一個屬性 **`x.size`**——記錄以 `x` 為根的子樹中有多少個**內部節點**（包含 `x` 自己，不含哨兵 `T.nil`）。

> **原文引用（PDF p.634）**
> "An order-statistic tree T is simply a red-black tree with additional information stored in each node. Each node x contains the usual red-black tree attributes x.key, x.color, x.p, x.left, and x.right, along with a new attribute, x.size. This attribute contains the number of internal nodes in the subtree rooted at x (including x itself, but not including any sentinels), that is, the size of the subtree."

只要約定哨兵的大小 **`T.nil.size = 0`**，全樹每個內部節點都滿足簡潔的遞迴恆等式（PDF p.634）：

$$x.\text{size} = x.\text{left}.\text{size} + x.\text{right}.\text{size} + 1$$

書中特別處理了**重複鍵值（equal keys）**的邊界問題（例如 Fig. 17.1 同時存在兩個 14 與兩個 21）：若存在相同鍵值，「第 $i$ 小的鍵」會有歧義，因此作者直接用**中序遍歷（inorder walk）的輸出位置**來精確定義排名（rank）：

> **原文引用（PDF p.634）**
> "When equal keys are present, the above notion of rank is not well defined. We remove this ambiguity for an order-statistic tree by defining the rank of an element as the position at which it would be printed in an inorder walk of the tree."

**要記住的觀點**：令 `T.nil.size = 0` 消除空子樹特判，並把 `rank` 定義為中序遍歷次序，同時解決了程式碼邊界與重複鍵值的歧義。

---

## 重點 3：`OS-SELECT` 與 `OS-RANK`——$O(\lg n)$ 雙向查詢與迴圈不變量

有了 `x.size`，兩個動態順序統計查詢都能只沿著一條從根到葉（或從節點到根）的路徑在 **$O(\lg n)$** 內完成：

### 1. `OS-SELECT(x, i)`：查子樹中第 $i$ 小的元素（PDF p.635–636）

對節點 `x` 而言，`x.left.size` 正好是中序遍歷中排在 `x` 之前的節點數，因此 `r = x.left.size + 1` 就是 `x` 在「以 `x` 為根的子樹」中的局部排名：

> **原文引用（PDF p.635）**
> "Line 1 computes r, the rank of node x within the subtree rooted at x. The value of x.left.size is the number of nodes that come before x in an inorder tree walk of the subtree rooted at x. Thus, x.left.size + 1 is the rank of x within the subtree rooted at x."

```text
OS-SELECT(x, i)
1  r = x.left.size + 1          // x 在其子樹中的排名
2  if i == r
3      return x
4  elseif i < r
5      return OS-SELECT(x.left, i)
6  else return OS-SELECT(x.right, i - r)
```

- 若 `i == r`，`x` 即為所求；若 `i < r`，目標在左子樹且名次不變；若 `i > r`，目標在右子樹，扣除排在右子樹前面的 `r` 個節點（左子樹全部 + `x` 本身），改查右子樹中的第 `i - r` 小。
- 每次遞迴下降一層，總時間與紅黑樹高成正比，為 **$O(\lg n)$**。

### 2. `OS-RANK(T, x)`：已知節點指標 `x`，反查其在整棵樹的排名（PDF p.636–638）

從 `x` 出發一路沿著父指標 `y = y.p` 往上爬到 `T.root`，累計所有中序排在 `x` 之前的節點數：

```text
OS-RANK(T, x)
1  r = x.left.size + 1          // x 在以 x 為根子樹中的排名
2  y = x
3  while y != T.root
4      if y == y.p.right        // 若 y 是父節點的右子樹
5          r = r + y.p.left.size + 1
6      y = y.p
7  return r
```

CLRS 用三段式 **Loop Invariant（迴圈不變量）** 證明其正確性（PDF p.637）：

> **原文引用（PDF p.637）**
> "At the start of each iteration of the while loop of lines 3–6, r is the rank of x.key in the subtree rooted at node y."

- **初始（Initialization）**：`y = x` 時，`r = x.left.size + 1` 正好是 `x` 在自身子樹的排名。
- **維持（Maintenance）**：往上擴張到以 `y.p` 為根的子樹時，只需補上 `y` 兄弟子樹與 `y.p` 中排在 `x` 前面的節點——若 `y` 是**左子節點**，`y.p` 和右兄弟都在 `x` 後面，不必加；若 `y` 是**右子節點**，`y.p` 的整個左子樹連同 `y.p` 自己都排在 `x` 前面，故補加 `y.p.left.size + 1`。
- **終止（Termination）**：當 `y == T.root` 結束時，子樹即整棵樹，`r` 即為全域排名。每步 $O(1)$、往上走樹高，總耗時 **$O(\lg n)$**。

**要記住的觀點**：`OS-SELECT` 由上往下「過右子樹就扣 `r`」，`OS-RANK` 由下往上「身為右子就加 `y.p.left.size + 1`」——兩者完全互為逆操作。

---

## 重點 4：紅黑樹插入、刪除與旋轉如何以 $O(\lg n)$ 維護 `size`？

紅黑樹的插入與刪除都分為「**階段一（BST 結構修改）**」與「**階段二（著色與旋轉修復）**」，`size` 的維護完美貼合這兩個階段（PDF p.638–639）：

1. **插入（Insertion）**：
   - **階段一**：從根往下找插入位置的簡單路徑上，沿途每個節點 `x.size` 加 `1`，新節點設 `size = 1` → 路徑長 $O(\lg n)$。
   - **階段二**：唯一改變樹結構的是旋轉（插入最多 **2 次旋轉**）。旋轉是高度局部的操作，只會讓繞轉邊的兩個端點 `x` 與 `y` 的 `size` 失效，其餘子樹 $\alpha, \beta, \gamma$ 內部完全不動。
2. **刪除（Deletion）**：
   - **階段一**：移除節點 `z` 並最多搬動兩個節點（見第 12 章 Fig. 12.4 的 `y` 與 `x`）。只要從「**被搬動位置最深的那個節點（其原位置）**」一路沿父指標往上走到根，沿途每個節點的 `size` 減 `1` → $O(\lg n)$。
   - **階段二**：刪除修復最多 **3 次旋轉**，每次旋轉與插入同樣只花 $O(1)$ 更新兩節點。

> **原文引用（PDF p.638）**
> "In the second phase, the only structural changes to the underlying red-black tree are caused by rotations, of which there are at most two. Moreover, a rotation is a local operation: only two nodes have their size attributes invalidated. The link around which the rotation is performed is incident on these two nodes."

在 `LEFT-ROTATE(T, x)` 尾端只需加這兩行（`RIGHT-ROTATE` 完全對稱，PDF p.638）：

```text
13  y.size = x.size
14  x.size = x.left.size + x.right.size + 1
```

![Order-Statistic Tree：查詢路徑與旋轉時的 O(1) 局部 size 更新](images/ch17-order-statistic-tree-rotation.png)

**要記住的觀點**：插入與刪除的 `size` 維護只沿單一樹高路徑更新（$O(\lg n)$），旋轉只重算兩個節點（$O(1)$），因此整體漸近複雜度與普通紅黑樹完全相同。

---

## 重點 5：擴充資料結構的四步驟方法論（17.2）

CLRS 將剛才打造順序統計樹的過程抽象為一套通用的**四步驟設計與文件化框架**（PDF p.641–642）：

> **原文引用（PDF p.641）**
> "You can break the process of augmenting a data structure into four steps:
> 1. Choose an underlying data structure.
> 2. Determine additional information to maintain in the underlying data structure.
> 3. Verify that you can maintain the additional information for the basic modifying operations on the underlying data structure.
> 4. Develop new operations."

作者特別提醒：實務設計絕不是死板地照 1→2→3→4 單向推進，通常四步並行試錯——如果第 3 步發現附加資訊無法低成本維護，第 2 步就得推翻重選！書中舉了一個極有啟發性的反例：

> **原文引用（PDF p.642）**
> "For example, if each node simply stores its rank in the tree, the OS-SELECT and OS-RANK procedures run quickly, but inserting a new minimum element might cause a change to this information in every node of the tree. Because we chose to store subtree sizes instead, inserting a new element causes information to change in only O(lg n) nodes."

此外，附加資訊不一定是數值，也可以是指標（例如 Exercise 17.2-1 加上指向前後驅的指標）；第 4 步也不一定是發明全新操作，有時是用來**加速既有操作**。

**要記住的觀點**：選附加欄位時，優先選「**只取決於子樹局部**」的量（如 `size`），避開「依賴全域狀態」的量（如直接存全域 `rank` 或 `depth`），否則一次插入就可能牽動 $\Theta(n)$ 個節點。

---

## 重點 6：Theorem 17.1（紅黑樹擴充定理）與「常數次旋轉」的隱藏價值

為了讓第 3 步（驗證維護成本）不必每次重證，CLRS 給出整章最重要的通用定理 **Theorem 17.1**（PDF p.642–644）：

> **原文引用（PDF p.642）**
> "Let f be an attribute that augments a red-black tree T of n nodes, and suppose that the value of f for each node x depends only the information in nodes x, x.left, and x.right (possibly including x.left.f and x.right.f), and that the value of x.f can be computed from this information in O(1) time. Then, the insertion and deletion operations can maintain the values of f in all nodes of T without asymptotically affecting the O(lg n) running times of these operations."
> *(勘誤備註：原書 PDF 此處印為 `depends only the information`，漏印介系詞 `on`。)*

**證明的核心直覺（兩步看懂）**（PDF p.642–643）：
1. **向上傳播性（Ancestors Only）**：既然 `x.f` 只依賴自己與左右小孩，那麼更動 `x.f` 最多只會影響 `x.p.f`，進而影響 `x.p.p.f`……一路只沿著**祖先路徑**往上傳到 `T.root` 為止，絕不會橫向波及其他分支。樹高是 $O(\lg n)$，每步計算 $O(1)$，故單一節點變動的修復上限就是 $O(\lg n)$。
2. **拆解插入與刪除的兩階段**：
   - 階段一：新插入節點（左右皆 `T.nil`）或刪除時搬動的節點，都只需從最深變動點沿一條路徑往上更新到根 → $O(\lg n)$。
   - 階段二：紅黑樹的插入最多 **2 次旋轉**、刪除最多 **3 次旋轉**。即使每次旋轉後最保守地把更新往上傳播到根（每次 $O(\lg n)$），乘上常數次旋轉依然只是 **$O(\lg n)$**！

作者在此補上一記極關鍵的對比（PDF p.644）——為什麼 Theorem 17.1 特別仰賴**紅黑樹「每次修改只需 $O(1)$ 次旋轉」**這個性質？

> **原文引用（PDF p.644）**
> "On the other hand, when an update after a rotation requires a traversal all the way up to the root, it is important that insertion into and deletion from a red-black tree require a constant number of rotations. ... If each operation might require Θ(lg n) rotations and each rotation traverses a path up to the root, then a single operation could require Θ(lg² n) time, rather than the O(lg n) time bound given by Theorem 17.1."

（註：多數常見屬性如 `size`、`max` 或結合律運算子 $\otimes$ 的子樹聚合，見 Exercise 17.2-3，其實旋轉後只需 $O(1)$ 局部更新，連爬到根都不需要。）

**要記住的觀點**：Theorem 17.1 是一張「免死金牌」——只要你的附加欄位滿足「只看自己與左右子、$O(1)$ 可算」，掛在紅黑樹上就自動享有 $O(\lg n)$ 插入／刪除維護；而紅黑樹的 $O(1)$ 旋轉次數更保證即使旋轉需上推到根也不會退化成 $\Theta(\lg^2 n)$。

---

## 重點 7：區間三分律與 Interval Tree（區間樹）的前三步設計

第 17.3 節示範如何用四步驟與 Theorem 17.1 設計 **Interval Tree（區間樹）**，來動態維護一組閉區間 $[t_1, t_2]$（例如事件佔用的時間段），並快速查詢重疊區間。

每個區間物件 `i` 有左端點 `i.low` 與右端點 `i.high`。兩閉區間 `i` 與 `i'` **重疊（overlap）** 的充要條件是 $i \cap i' \neq \emptyset$，也就是 **`i.low <= i'.high` 且 `i'.low <= i.high`**。任意兩個區間必定滿足 **Interval Trichotomy（區間三分律）**（PDF p.645）：

> **原文引用（PDF p.645）**
> "As Figure 17.3 shows, any two intervals i and i' satisfy the interval trichotomy, that is, exactly one of the following three properties holds:
> a. i and i' overlap,
> b. i is to the left of i' (i.e., i.high < i'.low),
> c. i is to the right of i' (i.e., i'.high < i.low)."

直接套用 17.2 節的前三步設計（PDF p.646–648）：

| 設計步驟 | Interval Tree 的具體選擇 | 理由與時間保證 |
|---|---|---|
| **Step 1：底層結構** | 紅黑樹；每節點存區間 `x.int`，以**左端點 `x.int.low` 為 BST 鍵** | 中序遍歷即依左端點由小到大排序 |
| **Step 2：附加資訊** | 每節點多存 **`x.max`** = 以 `x` 為根的子樹中**所有區間端點的最大值** | 讓查詢時能瞬間判斷「整棵左子樹是否都在查詢區間左邊」 |
| **Step 3：驗證維護** | $x.\text{max} = \max\{x.\text{int}.\text{high},\; x.\text{left}.\text{max},\; x.\text{right}.\text{max}\}$ | 只依賴自己與左右子且 $O(1)$ 可算 → **直接套 Theorem 17.1**，插刪維持 $O(\lg n)$（旋轉後實際只需 $O(1)$） |

> **原文引用（PDF p.646）**
> "A red-black tree serves as the underlying data structure. Each node x contains an interval x.int. The key of x is the low endpoint, x.int.low, of the interval. Thus, an inorder tree walk of the data structure lists the intervals in sorted order by low endpoint."

**要記住的觀點**：區間樹把「二維的區間」壓進一維 BST（以 `low` 排序），再用附加欄位 `x.max` 補回右端點的上界資訊，並靠 Theorem 17.1 免費拿到 $O(\lg n)$ 的插刪維護。

---

## 重點 8：`INTERVAL-SEARCH` 演算法與查詢追蹤

第 4 步開發的新操作 `INTERVAL-SEARCH(T, i)` 回傳樹中**任意一個**與 `i` 重疊的節點（找不到則回傳 `T.nil`）。程式碼短得驚人，只有 6 行（PDF p.648）：

```text
INTERVAL-SEARCH(T, i)
1  x = T.root
2  while x != T.nil and i does not overlap x.int
3      if x.left != T.nil and x.left.max >= i.low
4          x = x.left    // 左子樹有重疊，或右子樹必無重疊
5      else x = x.right  // 左子樹必無重疊
6  return x
```

每輪迴圈只花 $O(1)$，每次往下走一層，因此總時間嚴格為 **$O(\lg n)$**。書中以 Fig. 17.4 示範了成功與失敗兩種查詢（PDF p.648–649）：
- **成功範例 `i = [22, 25]`**：根 `[16, 21]` 不重疊，但 `x.left.max = 23 >= 22` → 往左到 `[8, 9]`；不重疊且 `x.left.max = 10 < 22` → 往右到 `[15, 23]` → 與 `[22, 25]` 重疊，命中回傳！
- **失敗範例 `i = [11, 14]`**：根 `[16, 21]` → `23 >= 11` 往左到 `[8, 9]` → `10 < 11` 往右到 `[15, 23]` → 左子為 `T.nil` 再往右到 `T.nil`，回傳 `T.nil`。

> **原文引用（PDF p.649）**
> "To see why INTERVAL-SEARCH is correct, we must understand why it suffices to examine a single path from the root. The basic idea is that at any node x, if x.int does not overlap i, the search always proceeds in a safe direction: the search will definitely find an overlapping interval if the tree contains one."

![Interval Tree：單一路徑查詢與 Theorem 17.2 正確性直覺](images/ch17-interval-tree-search-proof.png)

**要記住的觀點**：`INTERVAL-SEARCH` 從不回溯（no backtracking），每步只憑 `x.left.max >= i.low` 一個條件就決定走左或走右，這正是它能守住 $O(\lg n)$ 的原因。

---

## 重點 9：Theorem 17.2 正確性證明——為何「走左邊」絕不會錯過右子樹的解？

初次看到 `INTERVAL-SEARCH` 的人一定會懷疑：**當 `x.left.max >= i.low` 時程式果斷往左走，萬一左子樹其實沒重疊、真正重疊的區間藏在右子樹怎麼辦？** **Theorem 17.2** 給出這章最精彩的一段證明（PDF p.649–651）：

> **原文引用（PDF p.649）**
> "Any execution of INTERVAL-SEARCH(T, i) either returns a node whose interval overlaps i, or it returns T.nil and the tree T contains no node whose interval overlaps i."

**證明的核心思路（拆成兩個安全分支）**：若回傳非 `T.nil` 顯然重疊正確；只需證「如果回傳 `T.nil`，沿路做的每個左／右選擇都不會錯失任何解」：

1. **情況一：往右走（`x.left == T.nil` 或 `x.left.max < i.low`）**——最直覺
   - 若左子樹非空，左子樹裡任意區間 $i'$ 都滿足 $i'.\text{high} \le x.\text{left}.\text{max} < i.\text{low}$。
   - 由區間三分律，左子樹完全在 $i$ 左側、**不可能有重疊**，往右走絕對安全。
2. **情況二：往左走（`x.left != T.nil` 且 `x.left.max >= i.low`）**——最關鍵的一步！
   - 若左子樹本來就有重疊，往左本來就對；因此假設**左子樹完全沒有重疊**，我們要證明此時**右子樹也保證沒有重疊**！
   - 依 `max` 定義，左子樹裡必定存在某個「證人區間」$i'$，其右端點剛好達到最大值：$i'.\text{high} = x.\text{left}.\text{max} \ge i.\text{low}$。
   - 因為假設左子樹無重疊，所以 $i$ 與 $i'$ 不重疊；但 $i'$ 的右端點已經大於等於 $i.\text{low}$，由**區間三分律**，唯一的可能是 $i$ 整個落在 $i'$ 的左邊：**$i.\text{high} < i'.\text{low}$**！
   - 此時 **BST 以 `low` 為鍵**的性質發威了：$i'$ 在 `x` 的左子樹，故 $i'.\text{low} \le x.\text{int}.\text{low}$；而右子樹中任意區間 $i''$ 都滿足 $x.\text{int}.\text{low} \le i''.\text{low}$。串起整條不等式鏈：
     $$i.\text{high} < i'.\text{low} \le x.\text{int}.\text{low} \le i''.\text{low}$$
   - 再由區間三分律，$i$ 與右子樹中**任何** $i''$ 都不可能重疊！

> **原文引用（PDF p.650）**
> "Therefore, even if x's left subtree contains no interval that overlaps i but the search goes left, it does not make a mistake, because x's right subtree does not contain an interval overlapping i, either."

**要記住的觀點**：這段證明把「`max` 的存在性證人 $i'$」、「區間三分律」與「BST 按 `low` 排序」三塊拼圖扣在一起——往左走即使撲空，也能反證右子樹同樣是空的。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 17 章末的 *Chapter Notes*（PDF p.653–654）簡潔交代了區間樹的文獻脈絡與靜態版本的最優列舉界線：

- **歷史出處**：計算幾何經典教材 **Preparata 與 Shamos** 整理了文獻中多種區間樹變體，並追溯至 **H. Edelsbrunner（1980）** 與 **E. M. McCreight（1981）** 的開創性工作。
- **靜態列舉的更緊界線**：本章的動態區間樹找單一重疊是 $O(\lg n)$（列出全部 $k$ 個重疊在 Exercise 17.3-3 為 $O(\min\{n, k \lg n\})$）；若區間資料庫是**靜態的（static）**，Preparata 與 Shamos 書中的區間樹可將列舉所有 $k$ 個重疊區間壓到更緊的 **$O(k + \lg n)$** 時間。

> **原文引用（PDF p.654）**
> "In their book, Preparata and Shamos [364] describe several of the interval trees that appear in the literature, citing work by H. Edelsbrunner (1980) and E. M. McCreight (1981). The book details an interval tree that, given a static database of n intervals, allows us to enumerate all k intervals that overlap a given query interval in O(k + lg n) time."

---

## 精選習題／思考題

- **Exercise 17.1-7**（PDF p.640）：利用 Order-Statistic Tree 在 $O(n \lg n)$ 時間內計算陣列中的逆序對（inversions）總數（呼應第 2 章 Problem 2-4）。
- **Exercise 17.2-2 & 17.2-3**（PDF p.644）：在紅黑樹中能否不影響漸近效能地維護節點的 **black-height（黑高）**？那 **depth（深度）** 呢？（直擊 Theorem 17.1 的局部依賴條件）；並證明任何具結合律的二元運算子 $\otimes$ 之子樹聚合都能在旋轉後 **$O(1)$** 完成更新。
- **Exercise 17.3-3**（PDF p.652）：設計演算法在 $O(\min\{n, k \lg n\})$ 時間內列出區間樹中**所有**與查詢區間 $i$ 重疊的 $k$ 個區間（思考不修改樹與暫時刪除再插回兩種做法）。
- **★ Exercise 17.3-6**（PDF p.652）：VLSI 晶片版圖檢查——用「掃描線（sweep line）+ 區間樹」在 $O(n \lg n)$ 時間內判斷平面上 $n$ 個軸對齊矩形是否存在任兩個重疊（包含完全覆蓋）。
- **Problem 17-1（Point of maximum overlap）& Problem 17-2（Josephus permutation）**（PDF p.653）：兩道經典擴充樹實戰——前者在端點紅黑樹上對左端點賦 `+1`、右端點賦 `-1` 維護最大前綴和以求最多區間覆蓋點；後者用順序統計樹在 $O(n \lg n)$ 內求任意 $(n, m)$-Josephus 排列。

---

## 我的整理：本章帶走的 5 句話

1. **優先擴充，而非重造**：多數進階動態查詢都能藉由在紅黑樹節點上掛載少量摘要欄位實現，核心挑戰是「讓原有插刪低成本同步維護它」。
2. **選「子樹局部」屬性，別選「全域」屬性**：`x.size` 與 `x.max` 只依賴自身與左右子節點，修改只波及一條祖先鏈；若直接存全域 `rank` 或 `depth`，一次修改就可能牽動 $\Theta(n)$ 個節點。
3. **Theorem 17.1 的威力建立在紅黑樹的 $O(1)$ 旋轉上**：只要附加欄位可從自己與左右子以 $O(1)$ 算出，掛上紅黑樹就自動享有 $O(\lg n)$ 維護；旋轉次數為常數避免最壞上推退化成 $\Theta(\lg^2 n)$。
4. **順序統計樹靠 `size` 做到雙向 $O(\lg n)$**：`OS-SELECT` 往下走（往右就扣 `r`），`OS-RANK` 往上爬（身為右子就加 `y.p.left.size + 1`），並以中序位置統一解決重複鍵值問題。
5. **區間樹單一路徑不漏解的秘密是「證人區間 + 三分律 + BST 鍵序」**：往左走若撲空，左子樹裡撐起 `x.left.max` 的證人區間 $i'$ 會透過 $i.\text{high} < i'.\text{low} \le x.\text{int}.\text{low} \le i''.\text{low}$ 一口氣封死整個右子樹。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.9 Medians and Order Statistics](ch09-medians-and-order-statistics.md)（靜態 $O(n)$ 順序統計動機）+ [Ch.12 Binary Search Trees](ch12-binary-search-trees.md) + [Ch.13 Red-Black Trees](ch13-red-black-trees.md)（底層平衡樹與 $O(1)$ 旋轉保證） → **本章 `Ch.17 Augmenting Data Structures`** → 計算幾何掃描線演算法（VLSI 矩形重疊、最大重疊點）與各類「在平衡樹／分治樹節點維護子樹聚合資訊」的進階結構（如線段樹、Treap、動態區間統計）
- **另一本書對應**：Thareja 無對應章節（Thareja 全書未涵蓋擴充資料結構方法論、順序統計樹與區間樹）。
- **本專案實作對應**：[32-segment-tree/README.md](../../32-segment-tree/README.md)（相關概念：雖然 CLRS 本章是擴充紅黑樹、本專案 32 章為線段樹與 Fenwick Tree，但兩者共享同一核心設計思想——**在樹節點上維護子樹／區間摘要資訊，使查詢與修改皆保持 $O(\log n)$**；本專案另含 [18-red-black-tree/README.md](../../18-red-black-tree/README.md) 作為本章的底層哨兵紅黑樹 C 實作）。
