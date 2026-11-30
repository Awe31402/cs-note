# 第 13 章：Red-Black Trees（紅黑樹）

> 對應原書 PDF p.442–477｜**完整版**

## 這章在幹嘛

第 12 章的二元搜尋樹（BST）所有基本動態集合操作都是 $O(h)$，一旦樹退化成細長鏈條，效率就掉到跟鏈結串列一樣的 $O(n)$。本章介紹最經典的「平衡」搜尋樹方案之一——**Red-Black Tree（紅黑樹）**，用每節點僅 **1 bit** 的顏色限制，換取所有基本動態集合操作**最壞情況皆保證 $O(\lg n)$**。

整章分成環環相扣的四個小節：

1. **定義與樹高上界（13.1）**：定義五條紅黑性質、引入單一哨兵 `T.nil` 與**黑高（black-height）**，以數學歸納法證出 $h \le 2\lg(n + 1)$
2. **局部旋轉（13.2）**：用 `LEFT-ROTATE` 與 `RIGHT-ROTATE` 在 $O(1)$ 時間內調整指標結構，同時嚴格保留 BST 排序性質
3. **插入與修復（13.3）**：`RB-INSERT` 一律將新節點著紅插入，再用 `RB-INSERT-FIXUP`（三案例 + 三段式 Loop Invariant 證明）在 $O(\lg n)$ 時間、**最多 2 次旋轉**內修復
4. **刪除與修復（13.4）**：`RB-TRANSPLANT` 與 `RB-DELETE` 追蹤被移走節點的原色，藉「**額外一黑（extra black）**」概念與 `RB-DELETE-FIXUP`（四案例）在 $O(\lg n)$ 時間、**最多 3 次旋轉**內修復

---

## 重點 1：紅黑樹的五大性質與「近似平衡」直覺

**Red-Black Tree（紅黑樹）** 是在普通 BST 的節點上多存 1 bit 顏色（`RED` 或 `BLACK`），每個節點具備五個屬性：`color`、`key`、`left`、`right`、`p`（PDF p.442）。書中把原本的 `NIL` 視為**葉節點（external nodes）**，真正存鍵值的節點稱為**內部節點（internal nodes）**。

> **原文引用（PDF p.442）**
> "A red-black tree is a binary search tree with one extra bit of storage per node: its color, which can be either RED or BLACK. By constraining the node colors on any simple path from the root to a leaf, red-black trees ensure that no such path is more than twice as long as any other, so that the tree is approximately balanced."

合法的紅黑樹必須同時滿足下列 **五條紅黑性質（red-black properties）**（PDF p.443）：

1. **非紅即黑**：每個節點不是紅的就是黑的。
2. **根必為黑**：樹根節點一定是黑色。
3. **葉必為黑**：每一個葉節點（`NIL`）都是黑色。
4. **紅不連紅**：若某節點是紅色，則它的兩個子節點必為黑色（任何路徑不能有連續兩個紅節點）。
5. **黑高相等**：對任意節點而言，從它往下到所有後代葉節點的簡單路徑上，都包含**相同數量的黑節點**。

為什麼這樣就「近似平衡」？性質 5 鎖死每條從根到葉的路徑都有相同的黑節點數 $k$，性質 4 禁止紅節點連續出現，因此最短路徑全黑（長 $k$）、最長路徑頂多紅黑交替（長 $2k$）——**最長路徑絕不超過最短路徑的兩倍**。

**要記住的觀點**：紅黑樹不追求嚴格等高，而是靠「性質 4（不連紅）＋性質 5（黑數相等）」把最長路徑鎖在最短路徑的兩倍以內。

---

## 重點 2：單一哨兵 `T.nil` 的工程設計與黑高 `bh(x)`

實作紅黑樹最麻煩的是滿滿的 `NULL` 邊界檢查。CLRS 採用**單一哨兵（sentinel）`T.nil`** 代表樹中所有葉節點以及樹根的父指標（PDF p.443，Fig. 13.1(b)）：

- `T.nil` 是跟普通節點有相同欄位的物件，其 `color` 固定為 `BLACK`。
- 它的 `p`、`left`、`right`、`key` 可存任意值，演算法可以為了簡化程式碼隨時改寫（特別是 `RB-DELETE-FIXUP` 會直接讀取與寫入 `T.nil.p`）。

> **原文引用（PDF p.443）**
> "Why use the sentinel? The sentinel makes it possible to treat a NIL child of a node x as an ordinary node whose parent is x. An alternative design would use a distinct sentinel node for each NIL in the tree, so that the parent of each NIL is well defined. That approach needlessly wastes space, however. Instead, just the one sentinel T.nil represents all the NILs—all leaves and the root’s parent."

接著定義整章證明的核心量度——**黑高（black-height，記作 $\text{bh}(x)$）**（PDF p.443–444）：
- **節點 $x$ 的黑高 $\text{bh}(x)$**：從節點 $x$ 往下走到任一葉節點的簡單路徑上，**不含 $x$ 本身**的黑節點數（含終點葉 `T.nil`，而 `T.nil` 本身黑高為 `0`）。
- 依性質 5，所有往下路徑的黑數都一樣，因此 $\text{bh}(x)$ 是良定義的；**整棵紅黑樹的黑高**即為樹根的黑高 $\text{bh}(T.\text{root})$。

**要記住的觀點**：共用單一 `T.nil` 既省空間，又讓演算法能把空子樹當成「合法黑節點且可設父指標」統一處理；黑高 $\text{bh}(x)$ 不含 $x$ 自己，但包含葉子 `T.nil`。

---

## 重點 3：Lemma 13.1——樹高上界 $h \le 2\lg(n+1)$ 的證明直覺

這是紅黑樹最壞 $O(\lg n)$ 複雜度的數學基石（PDF p.444, 446）：

> **原文引用（PDF p.444）**
> "A red-black tree with n internal nodes has height at most 2 lg(n + 1)."

> **原文引用（PDF p.446）**
> "According to property 4, at least half the nodes on any simple path from the root to a leaf, not including the root, must be black."

**兩步證明直覺**（不抄繁瑣展開，抓準關鍵一步）：
1. **歸納下界（子樹內部節點數 $\ge 2^{\text{bh}(x)} - 1$）**：對節點 $x$ 的高度作歸納。
   - **基底**：$h(x) = 0$ 時 $x$ 是 `T.nil`，黑高為 $0$，內部節點數 $0 \ge 2^0 - 1 = 0$。
   - **歸納步**：內部節點 $x$ 的兩個子節點，若為黑則黑高是 $\text{bh}(x) - 1$，若為紅則黑高是 $\text{bh}(x)$，兩者都至少是 $\text{bh}(x) - 1$。套歸納假設，左右子樹各至少有 $2^{\text{bh}(x)-1} - 1$ 個內部節點，加上 $x$ 自己剛好湊出：
     $$(2^{\text{bh}(x)-1} - 1) + (2^{\text{bh}(x)-1} - 1) + 1 = 2^{\text{bh}(x)} - 1$$
2. **用性質 4 換算成樹高 $h$**：從根到葉（不含根）不能有連續紅節點，所以黑節點至少佔一半，亦即 $\text{bh}(\text{root}) \ge h/2$。代入第 1 步得：
   $$n \ge 2^{h/2} - 1 \implies \lg(n+1) \ge \frac{h}{2} \implies h \le 2\lg(n+1)$$

**直接推論（PDF p.446）**：第 12 章的唯讀操作 `SEARCH`、`MINIMUM`、`MAXIMUM`、`SUCCESSOR`、`PREDECESSOR`（將 `NIL` 換成 `T.nil`）立刻全部享有最壞 **$O(\lg n)$**；但 `TREE-INSERT` 與 `TREE-DELETE` 會破壞紅黑性質，需要專門的旋轉與修復程序。

**要記住的觀點**：黑高 $\text{bh}$ 像一棵滿二元樹的骨架提供指數級節點下界 $2^{\text{bh}}-1$，再乘上「紅節點最多穿插一半」的係數 2，直接鎖出 $h \le 2\lg(n+1)$。

---

## 重點 4：局部旋轉——`LEFT-ROTATE` 與 `RIGHT-ROTATE`

插入或刪除修改樹結構後，必須同時「調色」與「改指標」來恢復五條性質。改指標的基本原語就是**旋轉（rotation）**（PDF p.447–450）：

> **原文引用（PDF p.448）**
> "The pointer structure changes through rotation, which is a local operation in a search tree that preserves the binary-search-tree property."

> **原文引用（PDF p.448）**
> "Both LEFT-ROTATE and RIGHT-ROTATE run in O(1) time. Only pointers are changed by a rotation, and all other attributes in a node remain the same."

對節點 `x` 做 `LEFT-ROTATE(T, x)`（前置條件：`x.right != T.nil` 且根的父為 `T.nil`），會把 `x` 的右子 `y` 拉上來當新子樹根，`x` 退為 `y` 的左子，而最容易寫漏的一步是把 **`y` 原來的左子樹 $\beta$ 過繼成 `x` 的右子樹**。`RIGHT-ROTATE` 完全對稱。

```text
LEFT-ROTATE(T, x)                          // PDF p.448–449
 1  y = x.right
 2  x.right = y.left                       // y 的左子樹 β 改掛為 x 的右子樹
 3  if y.left != T.nil
 4      y.left.p = x
 5  y.p = x.p                              // y 接手 x 的父節點
 6  if x.p == T.nil
 7      T.root = y
 8  elseif x == x.p.left
 9      x.p.left = y
10  else x.p.right = y
11  y.left = x                             // x 成為 y 的左子
12  x.p = y
```

**要記住的觀點**：旋轉只改常數個指標（$O(1)$）、完全不改中序順序（$\alpha \le x \le \beta \le y \le \gamma$），是所有平衡樹調整樹高而不破壞 BST 性質的共同積木。

---

## 重點 5：`RB-INSERT`——為何新節點必須著紅？

`RB-INSERT(T, z)`（PDF p.451–452）先照普通 BST 下降找到落點插入 `z`，與第 12 章 `TREE-INSERT` 有 **4 處差異**：
1. 所有 `NIL` 換成哨兵 `T.nil`。
2. 明確把 `z.left` 與 `z.right` 設為 `T.nil`。
3. 將新節點 **`z.color = RED`**。
4. 呼叫 `RB-INSERT-FIXUP(T, z)` 修復可能產生的違規。

為什麼新節點要著 **紅** 而不是 **黑**？（對應 Exercise 13.3-1）
- 若著黑，經過 `z` 的所有路徑黑高立刻多 1，**必然違反性質 5**（全域難修）。
- 若著紅，由於 `z` 取代原本的黑葉 `T.nil` 且掛上兩個黑葉 `T.nil`，**性質 1、3、5 全部自動成立**！唯一可能出事的只剩兩者之一：

> **原文引用（PDF p.454）**
> "Thus, the only properties that might be violated are property 2, which requires the root to be black, and property 4, which says that a red node cannot have a red child. Both possible violations may arise because z is colored red. Property 2 is violated if z is the root, and property 4 is violated if z’s parent is red."

**要記住的觀點**：新節點著紅是為了「保住性質 5（黑高）」；如此把違規嚴格限縮成單點局部問題——要嘛根紅（性質 2），要嘛父子連紅（性質 4）。

---

## 重點 6：`RB-INSERT-FIXUP`——三種修復案例、迴圈不變量與「最多 2 次旋轉」

`RB-INSERT-FIXUP(T, z)` 的 `while (z.p.color == RED)` 迴圈分兩個對稱分支：`z.p` 是祖父 `z.p.p` 的左子（lines 3–15）或右子（lines 17–29）。CLRS 用**三段式 Loop Invariant**（PDF p.454–460）嚴格證明正確性：
- **(a)** `z` 永遠是紅色。
- **(b)** 若 `z.p` 是樹根，則 `z.p` 必為黑色（這保證只要進迴圈 `z.p.color == RED`，`z.p` 就不是根，因此祖父 **`z.p.p` 必然存在**！）。
- **(c)** 全樹**最多只違反一條性質**——要嘛性質 2（`z` 是紅根），要嘛性質 4（`z` 與 `z.p` 連紅），絕不同時違反。

以 `z.p == z.p.p.left` 為例，依**叔節點（uncle）`y = z.p.p.right`** 的顏色與 `z` 的左右位置分成三案例（PDF p.452–460）：

| 案例 | 觸發條件（`z.p` 為紅且為左子） | 核心動作 | 後續狀態 |
|---|---|---|---|
| **Case 1** | 叔 `y` 為**紅** | `z.p` 與 `y` 改黑、`z.p.p` 改紅，`z = z.p.p` | 黑度下傳一格，`z` 上移兩層；**唯一重複迴圈的分支（0 旋轉）** |
| **Case 2** | 叔 `y` 為**黑**，且 `z` 是**右子**（折線） | `z = z.p` 後執行 `LEFT-ROTATE(T, z)` | 轉成左子直線，**直落 Case 3**（第 1 旋） |
| **Case 3** | 叔 `y` 為**黑**，且 `z` 是**左子**（直線） | `z.p` 改黑、`z.p.p` 改紅，執行 `RIGHT-ROTATE(T, z.p.p)` | 新子樹根為黑，下輪 `while` 測試**立即終止**（第 2 旋） |

```text
RB-INSERT-FIXUP(T, z)                      // PDF p.452–453（僅列 z.p 為左子，右側對稱）
 1  while z.p.color == RED
 2      if z.p == z.p.p.left
 3          y = z.p.p.right                // y 是 z 的叔節點
 4          if y.color == RED              // Case 1：叔為紅 → 變色上推
 5              z.p.color = BLACK
 6              y.color = BLACK
 7              z.p.p.color = RED
 8              z = z.p.p
 9          else
10              if z == z.p.right          // Case 2：叔為黑且折線 → 左旋拉直
11                  z = z.p
12                  LEFT-ROTATE(T, z)
13              z.p.color = BLACK          // Case 3：叔為黑且直線 → 變色右旋終止
14              z.p.p.color = RED
15              RIGHT-ROTATE(T, z.p.p)
16      else (same as lines 3–15, with "right" and "left" exchanged)
30  T.root.color = BLACK                   // 收尾修復可能的性質 2 違規
```

![紅黑樹旋轉原語與 RB-INSERT-FIXUP 三大修復案例](images/ch13-rotation-and-insert-fixup.png)

**複雜度與旋轉上界（PDF p.460–461）**：只有 Case 1 會讓迴圈繼續，每次 `z` 往上跳 2 層，最多跑 $O(\lg n)$ 次；一旦進入 Case 2 或 Case 3，最多執行 2 次旋轉就終止迴圈。

> **原文引用（PDF p.461）**
> "Thus, RB-INSERT takes a total of O(lg n) time. Moreover, it never performs more than two rotations, since the while loop terminates if case 2 or case 3 is executed."

**要記住的觀點**：紅叔只變色把問題上推兩層（0 旋轉），黑叔最多「折線拉直 + 變色主旋」兩次旋轉就徹底結案；最後一行 `T.root.color = BLACK` 兜底性質 2。

---

## 重點 7：`RB-TRANSPLANT` 與 `RB-DELETE`——追蹤 `y-original-color` 與無條件設 `x.p`

刪除比插入複雜得多，架構延續第 12 章的 `TRANSPLANT` 與 `TREE-DELETE`（PDF p.462–465）。首先客製子程序 `RB-TRANSPLANT(T, u, v)`：

> **原文引用（PDF p.462）**
> "The RB-TRANSPLANT procedure differs from TRANSPLANT in two ways. First, line 1 references the sentinel T.nil instead of NIL. Second, the assignment to v.p in line 6 occurs unconditionally: the procedure can assign to v.p even if v points to the sentinel. We’ll take advantage of the ability to assign to v.p when v = T.nil."

`RB-DELETE(T, z)` 關鍵在同時追蹤三個角色（PDF p.463–464）：
- **`y`（真正被移除或搬離原位的節點）**：若 `z` 至多一個子節點，則 `y = z`；若 `z` 有兩個子節點，則 `y = TREE-MINIMUM(z.right)`（後繼，必無左子），`y` 搬去頂替 `z` 並**繼承 `z` 的顏色**（line 20）。
- **`y-original-color`**：在改色前先存下 `y` 原本的顏色。
- **`x`（頂替 `y` 原位的節點，可能是 `T.nil`）**：特別留意 **line 16 的 `else x.p = y`**——當 `z` 有兩子且 `y == z.right` 時，看似 `x` 本來就是 `y` 的小孩，但如果 `x == T.nil`，就**必須手動設 `x.p = y`**，否則後續 `RB-DELETE-FIXUP` 讀 `x.p` 會讀到錯的父指標！

```text
RB-DELETE(T, z)                            // PDF p.463–464 核心骨架
 1  y = z;  y-original-color = y.color
 3  if z.left == T.nil
 4      x = z.right;  RB-TRANSPLANT(T, z, z.right)
 6  elseif z.right == T.nil
 7      x = z.left;   RB-TRANSPLANT(T, z, z.left)
 9  else
 9      y = TREE-MINIMUM(z.right);  y-original-color = y.color
11      x = y.right
12      if y != z.right
13          RB-TRANSPLANT(T, y, y.right)
14          y.right = z.right;  y.right.p = y
16      else x.p = y                       // 關鍵！當 x 為 T.nil 時仍須指明其父為 y
17      RB-TRANSPLANT(T, z, y)
18      y.left = z.left;  y.left.p = y
20      y.color = z.color
21  if y-original-color == BLACK
22      RB-DELETE-FIXUP(T, x)
```

為什麼 **`y-original-color == RED` 時完全不用修復**？（PDF p.465 三個理由）：
1. 移走或搬動紅節點不會改變任何路徑的黑高（性質 5 仍成立）。
2. 不會產生相鄰紅節點（若 `y == z` 為紅，其父與子必皆黑；若 `z` 有兩子，`y` 繼承 `z` 原色，而原位 `y` 為紅故其右子 `x` 必為黑）。
3. `y` 既然是紅的就不可能是樹根，樹根維持黑色（性質 2 仍成立）。

**要記住的觀點**：刪除真正影響紅黑平衡的不是被刪的 `z`，而是「空出來的那個位置」原本的節點 `y`——只要 `y` 原本是紅的就相安無事，原本是黑的才啟動修復；且即使 `x == T.nil`，`x.p` 也必須精準設好。

---

## 重點 8：刪除黑節點的「額外一黑（Extra Black）」心智模型

當 `y-original-color == BLACK` 時，會冒出三個潛在問題（PDF p.465）：
1. 若 `y` 原為樹根且紅子升為新根 → 違反性質 2。
2. 若 `x` 與新父節點皆為紅 → 違反性質 4。
3. 凡原本經過 `y` 的簡單路徑都**少了 1 個黑節點** → 違反性質 5。

CLRS 用一個極漂亮的抽象把「少一黑」變成「多一黑」：

> **原文引用（PDF p.465）**
> "We can correct the violation of property 5 by saying that when the black node y is removed or moved, its blackness transfers to the node x that moves into y’s original position, giving x an “extra” black. That is, if we add 1 to the count of black nodes on any simple path that contains x, then under this interpretation, property 5 holds. But now another problem emerges: node x is neither red nor black, thereby violating property 1."

在這個心智模型下（PDF p.465–466）：
- 節點的 `color` 欄位**仍然只存 `RED` 或 `BLACK`**；「額外一黑」靠指標 `x` 的位置來隱含表達。
- 若 `x.color == RED`，`x` 稱為 **red-and-black（紅黑）**（貢獻 1 黑）→ 不進迴圈，直接由最後一行 `x.color = BLACK` 吸收，立刻結束！
- 若 `x.color == BLACK`，`x` 稱為 **doubly black（雙黑）**（貢獻 2 黑）→ 進入 `while (x != T.root and x.color == BLACK)` 迴圈，把這層額外一黑往上推，直到：(1) 碰到紅黑節點被吸收、(2) 推到樹根直接蒸發（整棵樹黑高同減 1）、或 (3) 靠旋轉與變色直接消解。
- **關鍵不變量**：迴圈內 `x` 是非根雙黑節點，因此 `x` 的**兄弟節點 `w` 絕不可能是 `T.nil`**（否則從 `x.p` 經單黑 `w` 的黑高必小於經雙黑 `x` 的黑高，矛盾！）。

**要記住的觀點**：把被刪掉的黑度「寄放在 `x` 身上」，就能在全程保住性質 5 的前提下，專心用四個局部案例把這層額外一黑推上根或消化掉。

---

## 重點 9：`RB-DELETE-FIXUP`——四種修復案例、黑數守恆與「最多 3 次旋轉」

`RB-DELETE-FIXUP(T, x)` 同樣左右對稱，以 `x == x.p.left`（lines 3–22，兄弟 `w = x.p.right`）為例，四種案例並不互斥（PDF p.467–471）：

| 案例 | 條件（`x` 雙黑為左子，兄弟 `w` 非空） | 核心動作 | 轉移與旋轉 |
|---|---|---|---|
| **Case 1** | `w` 為**紅**（其兩子必黑） | `w` 改黑、`x.p` 改紅，`LEFT-ROTATE(T, x.p)`，更新 `w = x.p.right` | 換得黑兄弟，**轉入 Case 2 / 3 / 4**（1 旋） |
| **Case 2** | `w` 為**黑**，`w.left` 與 `w.right` **皆黑** | `w` 改紅（從 `x` 與 `w` 各抽一黑），`x = x.p`（把一黑上推父節點） | **唯一會重複迴圈的分支**（0 旋）；若由 Case 1 進入，因 `x.p` 紅而立即終止 |
| **Case 3** | `w` 為**黑**，`w.left` **紅**、`w.right` **黑** | `w.left` 改黑、`w` 改紅，`RIGHT-ROTATE(T, w)`，更新 `w = x.p.right` | 新兄弟為黑且右子為紅，**直落 Case 4**（1 旋） |
| **Case 4** | `w` 為**黑**，`w.right` **紅** | `w.color = x.p.color`、`x.p` 與 `w.right` 改黑，`LEFT-ROTATE(T, x.p)`，`x = T.root` | 額外一黑徹底消解，**立即終止迴圈**（1 旋） |

```text
RB-DELETE-FIXUP(T, x)                      // PDF p.467–468（僅列 x 為左子，右側對稱）
 1  while x != T.root and x.color == BLACK
 2      if x == x.p.left
 3          w = x.p.right
 4          if w.color == RED              // Case 1：紅兄弟 → 轉成黑兄弟
 5              w.color = BLACK;  x.p.color = RED
 7              LEFT-ROTATE(T, x.p);  w = x.p.right
 9          if w.left.color == BLACK and w.right.color == BLACK
10              w.color = RED;  x = x.p    // Case 2：黑兄弟兩黑姪 → 額外一黑上推
12          else
13              if w.right.color == BLACK  // Case 3：近紅遠黑 → 右旋轉成 Case 4
14                  w.left.color = BLACK;  w.color = RED
16                  RIGHT-ROTATE(T, w);  w = x.p.right
18              w.color = x.p.color        // Case 4：遠姪為紅 → 變色左旋終結
19              x.p.color = BLACK;  w.right.color = BLACK
21              LEFT-ROTATE(T, x.p);  x = T.root
23      else (same as lines 3–22, with "right" and "left" exchanged)
44  x.color = BLACK                        // 若因紅黑節點或樹根結束，收尾塗單黑
```

![RB-DELETE-FIXUP 四大修復案例與額外一黑消解流程](images/ch13-delete-fixup-cases.png)

**如何驗證每步都維持性質 5？**（PDF p.467, 470）：定義 $\text{count}(\text{RED}) = 0$、$\text{count}(\text{BLACK}) = 1$（且 `x` 的額外一黑多算 1），逐一核對從子樹根到六棵外部子樹 $\alpha, \beta, \dots, \zeta$ 的黑數在轉換前後完全不變（見 Exercise 13.4-6）。

**複雜度與旋轉上界（PDF p.471）**：最長旋轉鏈是 Case 1 → Case 3 → Case 4，合計僅 3 次旋轉！

> **原文引用（PDF p.471）**
> "Within RB-DELETE-FIXUP, each of cases 1, 3, and 4 lead to termination after performing a constant number of color changes and at most three rotations. Case 2 is the only case in which the while loop can be repeated, and then the pointer x moves up the tree at most O(lg n) times, performing no rotations. Thus, the procedure RB-DELETE-FIXUP takes O(lg n) time and performs at most three rotations, and the overall time for RB-DELETE is therefore also O(lg n)."

**要記住的觀點**：刪除修復一樣遵守「上推迴圈不旋轉（Case 2），一旦旋轉必收尾（Case 1/3/4 最多 3 次旋轉）」——這就是紅黑樹修改極穩定的秘密。

---

## 重點 10：插入與刪除修復總對照，以及三道經典延伸專題（Problems 13-1 至 13-3）

將本章兩大動態修復機制放在一起對照，設計模式高度對稱：

| 維度 | `RB-INSERT` + `RB-INSERT-FIXUP` | `RB-DELETE` + `RB-DELETE-FIXUP` |
|---|---|---|
| 整體時間複雜度 | $O(\lg n)$ | $O(\lg n)$ |
| 最多旋轉次數 | **$\le 2$ 次**（Case 2 → Case 3） | **$\le 3$ 次**（Case 1 → Case 3 → Case 4） |
| 唯一重複迴圈的案例 | Case 1（紅叔），`z` 上移 **2 層**，0 旋轉 | Case 2（黑兄＋雙黑姪），`x` 上移 **1 層**，0 旋轉 |
| 核心參考節點 | 叔節點 `y`（父之兄弟） | 兄弟節點 `w` 及其兩子 |
| 收尾保底行 | Line 30：`T.root.color = BLACK` | Line 44：`x.color = BLACK` |

此外，CLRS 在章末三道 **Problems（PDF p.473–476）** 濃縮了三個重要的平衡樹延伸課題：
1. **Persistent Dynamic Sets（Problem 13-1）**：透過「路徑複製（path copying）」與共享未動子樹來保存歷代版本；**關鍵陷阱**：若節點含 `parent` 指標，複製任一節點會連鎖改動全部節點而退化至 $\Omega(n)$；拿掉 `parent` 並搭配紅黑樹，單次增刪的時間與空間皆可保在 $O(\lg n)$。
2. **Join 操作 `RB-JOIN(T1, x, T2)`（Problem 13-2）**：只需在樹物件額外維護總黑高 `T.bh`（不增加節點空間），就能沿較高那棵樹的邊界下降找到與較矮樹等黑高的黑節點 `y`，掛上著紅的 `x` 與另一棵樹後呼叫修復，全程 $O(\lg n)$。
3. **AVL Trees（Problem 13-3）**：CLRS 將 AVL 樹濃縮在這道大題中——每個節點多存高度 `x.h`，並利用 Fibonacci 數列 $F_h$ 作為高度 $h$ 的最少節點下界來證明高度為 $O(\lg n)$，再用 `BALANCE(x)` 實作 $O(\lg n)$ 的遞迴插入。

> **原文引用（PDF p.475）**
> "An AVL tree is a binary search tree that is height balanced: for each node x, the heights of the left and right subtrees of x differ by at most 1."

**要記住的觀點**：紅黑樹「常數次旋轉」的結構特性不只讓增刪高效，也是它成為第 17 章資料結構擴充首選、並能支援 $O(\lg n)$ 持久化與樹合併的根本原因。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 13 章末的 *Chapter Notes*（PDF p.476–477）串起整個平衡搜尋樹家族的演化地圖：

- **早期先驅**：**Adel’son-Vel’skiĭ 與 Landis**（1962）率先提出 **AVL trees**；**Hopcroft**（1970）提出靠節點度數（2 或 3 子）維持平衡的 **2-3 trees**；**Bayer 與 McCreight** 進一步推廣為第 18 章的 **B-trees**。
- **紅黑樹與精簡變體**：**Bayer** 發明了原名為 *symmetric binary B-trees* 的紅黑樹，**Guibas 與 Sedgewick** 深入分析其性質並引入紅／黑命名慣例。之後出現兩種簡化程式碼的變體——**AA-trees**（Andersson / Weiss，禁止左子為紅）與 **left-leaning red-black trees**（Sedgewick & Wayne，2-3 樹變體，只允許左子為紅）。作者特別警告：左傾紅黑樹雖寫法更精簡，但**不保證單次操作為常數次旋轉**，這點在第 17 章會非常關鍵。
- **其他平衡與替代方案**：**Treaps**（Seidel & Aragon，BST 與 Heap 混合體，LEDA 預設字典）、**weight-balanced trees**、**k-neighbor trees**、**scapegoat trees**；無顯式平衡欄位、每次存取皆旋轉的 **Splay trees**（Sleator & Tarjan，攤還 $O(\lg n)$，見第 16 章）與競爭比最佳的 **Tango Tree**（Demaine 等，見第 27 章）；以及用多層指標鏈結串列達成期望 $O(\lg n)$ 的 **Skip lists**（Pugh）。

> **原文引用（PDF p.476）**
> "Red-black trees were invented by Bayer [38] under the name “symmetric binary B-trees.” Guibas and Sedgewick [202] studied their properties at length and introduced the red/black color convention."

> **原文引用（PDF p.476–477）**
> "Although the code for left-leaning red-black binary search trees is more concise than the red-black tree pseudocode in this chapter, operations on left-leaning red-black binary search trees do not limit the number of rotations per operation to a constant. This distinction will matter in Chapter 17."

---

## 精選習題／思考題

- **Exercise 13.1-4 & 13.1-5**（PDF p.447）：想像每個黑節點把它的紅子節點「吸收」進來，新樹的節點度數與所有葉節點深度有什麼特性？（揭示紅黑樹與 2-3-4 樹的同構）；並直接證明任一節點到葉的最長路徑不超過最短路徑的兩倍。
- **Exercise 13.2-4**（PDF p.450）：證明任意兩棵含 $n$ 個鍵值的 BST 之間，最多只需 $O(n)$ 次旋轉就能互相轉換（提示：先用至多 $n - 1$ 次右旋化成右斜鏈）。
- **Exercise 13.3-1 & 13.3-6**（PDF p.461）：解釋為何新插入節點不直接著黑；並思考若紅黑樹節點**不存 `parent` 指標**，該如何高效實作 `RB-INSERT`。
- **Exercise 13.4-5 & 13.4-8**（PDF p.472）：找出 `RB-DELETE-FIXUP` 中哪些行可能讀取或修改哨兵 `T.nil`；並論證「插入節點 `x` 後立刻刪除 `x`」，紅黑樹是否一定回到原本一模一樣的形態。
- **Problem 13-1, 13-2 & 13-3**（PDF p.473–476）：涵蓋持久化紅黑樹（無 `parent` 達成 $O(\lg n)$ 時空版本控制）、$O(\lg n)$ 合併兩棵紅黑樹 `RB-JOIN`、以及 AVL 樹的 Fibonacci 高度下界與插入實作。

---

## 我的整理：本章帶走的 5 句話

1. **五條性質只為一件事——鎖住 $h \le 2\lg(n+1)$**：性質 5 讓黑節點構成滿樹骨架（至少 $2^{\text{bh}}-1$ 節點），性質 4 限制紅節點最多穿插一半，兩者聯手保證最壞 $O(\lg n)$。
2. **單一哨兵 `T.nil` 是 CLRS 紅黑樹程式碼簡潔的靈魂**：所有葉子與根的父指標指向同一黑節點，更讓 `RB-TRANSPLANT` 與 `RB-DELETE` 能無條件設定 `x.p`，大幅消除空指標特判。
3. **插入著紅、刪除看 `y` 原色**：插入著紅保住性質 5，只修連紅或紅根；刪除移走紅 `y` 不影響黑高免修復，移走黑 `y` 才把「額外一黑」交給 `x` 承接。
4. **上推迴圈都不旋轉，一旋轉就準備結案**：插入修復只有 Case 1 上推（最多 2 旋），刪除修復只有 Case 2 上推（最多 3 旋）——**$O(1)$ 次旋轉**正是標準紅黑樹勝過左傾紅黑樹與嚴格高度平衡樹的關鍵優勢。
5. **旋轉是整個平衡樹家族的通用積木**：單純改常數個指標就能重組樹高且完整維持 BST 中序順序，往後擴充資料結構（第 17 章）也能在 $O(1)$ 內同步維護附加欄位。

---

## 知識樹定位與對應

- **知識樹位置**：`Ch.12 Binary Search Trees（BST 性質、TRANSPLANT 與 O(h) 瓶頸）` → **本章 `Ch.13 Red-Black Trees`** → `Ch.16 Amortized Analysis（Splay Tree 攤還分析）` + `Ch.17 Augmenting Data Structures（依賴紅黑樹 O(1) 旋轉實作順序統計樹與區間樹）` + `Ch.18 B-Trees（從 2-3-4 樹推廣到磁碟多路平衡樹）`
- **另一本書對應**：[Thareja 第 10 章 Efficient Binary Trees](../thareja/ch10-efficient-binary-trees.md)（10.4 AVL Tree、10.5 Red-Black Tree）
  - **關鍵差異**：CLRS 第 13 章專注將標準紅黑樹徹底嚴謹化（單一哨兵 `T.nil`、Lemma 13.1 歸納證明、Loop Invariant、額外一黑模型與常數旋轉上界，AVL 樹放在 Problem 13-3）；Thareja 第 10 章則把 BST、Threaded BT、AVL（10.4，詳述 LL/RR/LR/RL 與刪除 R0/R1/R-1 旋轉）、Red-Black（10.5，以無哨兵 5-case 插入／6-case 刪除搭配直覺圖例說明）與 Splay Tree 整合在同一章橫向比較。
- **本專案實作對應**：
  - [18-red-black-tree/README.md](../../18-red-black-tree/README.md)（完整 CLRS 版哨兵 NIL 紅黑樹 C 實作 `rbtree.c`、`test_rbtree.c` 驗證 CLRS Fig. 13.4、五條性質檢查與 10 萬筆有序鍵高度測試，另附 3 題 LeetCode 有序集合題解）
  - [17-avl-tree/README.md](../../17-avl-tree/README.md)（對應本章 Problem 13-3：完整遞迴版 AVL Tree C 實作、四種旋轉、`1.44 log₂(n+2)` 高度驗證，以及 AVL vs. 紅黑樹實務取捨對照表）
