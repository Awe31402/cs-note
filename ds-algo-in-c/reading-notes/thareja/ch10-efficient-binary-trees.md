# 第 10 章：Efficient Binary Trees（高效率二元樹）

> 對應原書 p.298–343（PDF p.312–357，換算：`PDF 頁 = 書頁 + 14`）｜**完整版**

## 這章在幹嘛

上一章（第 9 章）介紹了一般二元樹的定義與走訪，但一般二元樹沒有排序規則、也沒有限制樹高，搜尋仍須走訪整棵樹。本章針對「**如何讓二元樹在搜尋、走訪與動態更新上都真正高效率**」，循序展開五種進階二元樹結構：

1. **Binary Search Tree（二元搜尋樹，10.1–10.2）**：加入左小右大的排序規則，平均搜尋降至 $O(\log_2 n)$，但遇偏斜會退化成 $O(n)$
2. **Threaded Binary Tree（引線二元樹，10.3）**：回收浪費的 `NULL` 指標指向中序前驅／後繼，實現無需堆疊的線性中序走訪
3. **AVL Tree（AVL 樹，10.4）**：靠平衡因子與旋轉嚴格維持左右子樹高度差 $\le 1$，保證最壞時間也是 $O(\log n)$
4. **Red-Black Tree（紅黑樹，10.5）**：以紅黑五條性質換取「最長路徑 $\le 2 \times$ 最短路徑」的寬鬆平衡，降低插入刪除旋轉成本
5. **Splay Tree（伸展樹，10.6）**：不存任何額外平衡欄位，每次存取都把目標旋轉至樹根，以攤還 $O(\log n)$ 換取極佳的時間局部性（快取友好）

---

## 重點 1：Binary Search Tree 的定義與為何快（以及為何會退化）

**Binary Search Tree（BST，二元搜尋樹，又稱 ordered binary tree）** 在一般二元樹上加上遞迴排序不變量：對樹中每個節點 $N$，其左子樹所有節點值皆小於 $N$，右子樹所有節點值皆大於（或依實作允許大於等於）$N$。

> **原文引用（p.298）**
> "A binary search tree, also known as an ordered binary tree, is a variant of binary trees in which the nodes are arranged in an order. In a binary search tree, all the nodes in the left sub-tree have a value less than that of the root node. Correspondingly, all the nodes in the right sub-tree have a value either equal to or greater than the root node. The same rule is applicable to every sub-tree in the tree."

這條規則讓每次比較都能直接排除一整半子樹，因此**平均搜尋時間為 $O(\log_2 n)$**，特別適合需要頻繁插入、刪除與依鍵值查詢的**字典問題（dictionary problems）**。作者將 BST 與排序陣列、鏈結串列做對比，同時點出其致命弱點——**偏斜樹（left-skewed / right-skewed）**：

> **原文引用（p.299）**
> "Binary search trees are considered to be efficient data structures especially when compared with sorted linear arrays and linked lists. In a sorted array, searching can be done in O(log2n) time, but insertions and deletions are quite expensive. In contrast, inserting and deleting elements in a linked list is easier, but searching for an element is done in O(n) time. However, in the worst case, a binary search tree will take O(n) time to search for an element."

當資料以遞增或遞減順序插入時，BST 會退化成單向線性鏈（Fig. 10.2），所有操作都退化回 $O(n)$——這正是後半章引入自平衡樹的直接動機。

**要記住的觀點**：BST 兼顧排序陣列的快速查詢與鏈結串列的動態增刪，但性能完全取決於樹高，一旦偏斜就退化成 $O(n)$。

---

## 重點 2：BST 的搜尋、插入與三種刪除情境

BST 的核心動態操作皆沿著「比較鍵值 → 往左或往右走」的路徑推進（p.300–303）：

- **Search（10.2.1，Fig. 10.8）**：若 `TREE == NULL` 或 `TREE->DATA == VAL` 直接回傳；否則依 `VAL < TREE->DATA` 決定遞迴左或右子樹。
- **Insert（10.2.2，Fig. 10.9）**：與搜尋走法相同，一路往下直到遇到 `NULL` 位置才配置新節點，因此**新節點永遠插在葉端**；平均 $O(\log n)$、最壞 $O(n)$。
- **Delete（10.2.3，Fig. 10.11–10.15）**：找到目標節點後分三種情況處理，核心目標是不破壞 BST 排序性質且不遺失子樹：
  1. **Case 1（無子節點）**：直接移除並釋放記憶體。
  2. **Case 2（僅有一個子節點）**：直接用該子節點頂替被刪節點的位置。
  3. **Case 3（同時有左右子節點）**：找其**中序前驅（in-order predecessor，左子樹最大值）**或**中序後繼（in-order successor，右子樹最小值）**覆蓋其值，再遞迴刪除原本那個前驅或後繼節點——如此就把 Case 3 化約為 Case 1 或 Case 2。

> **原文引用（p.302）**
> "To handle this case, replace the node’s value with its in-order predecessor (largest value in the left sub-tree) or in-order successor (smallest value in the right sub-tree). The in-order predecessor or the successor can then be deleted using any of the above cases."

核心刪除演算法骨架（整理自 Fig. 10.15，p.303，採中序前驅）：

```text
Delete(TREE, VAL):
    if TREE == NULL: report "not found"
    else if VAL < TREE->DATA: Delete(TREE->LEFT, VAL)
    else if VAL > TREE->DATA: Delete(TREE->RIGHT, VAL)
    else if TREE->LEFT != NULL and TREE->RIGHT != NULL:
        TEMP = findLargestNode(TREE->LEFT)
        TREE->DATA = TEMP->DATA
        Delete(TREE->LEFT, TEMP->DATA)
    else:
        TEMP = TREE
        TREE = (TREE->LEFT != NULL) ? TREE->LEFT : TREE->RIGHT
        free(TEMP)
```

> **原書印刷勘誤提醒**：p.303 正文寫刪除最壞時間為 `W(n)`，實為 Symbol 字型將 `Ω(n)` 錯印成 `W(n)`（最壞時間上界為 $O(n)$）；此外 p.309–311 的 Programming Example 1 在 `deleteElement` 與 `mirrorImage` 函式中有多處指標印刷錯誤，實作時應以偽代碼邏輯為準。

**要記住的觀點**：BST 刪除的精髓是用「左子樹最大（或右子樹最小）」頂替雙子節點，把複雜情況直接降階成葉節點或單子節點刪除。

---

## 重點 3：BST 的輔助遞迴操作（樹高、統計、鏡像、釋放與極值）

書中 10.2.4–10.2.9 節（p.303–306）用六個簡潔的遞迴結構展現「分治於左右子樹」的樹形操作模式：

| 操作（小節） | 基底條件（Base Case） | 遞迴合併邏輯 |
|---|---|---|
| **Height（10.2.4）** | 空樹回傳 `0` | `max(Height(L), Height(R)) + 1` |
| **Total Nodes（10.2.5）** | 空樹回傳 `0` | `totalNodes(L) + totalNodes(R) + 1` |
| **Internal Nodes（10.2.5）** | 空樹或葉節點回傳 `0` | `totalInternal(L) + totalInternal(R) + 1` |
| **External / Leaf Nodes（10.2.5）** | 空樹回傳 `0`；葉節點回傳 `1` | `totalExternal(L) + totalExternal(R)` |
| **Mirror Image（10.2.6）** | 空樹不動作 | 先遞迴左右子樹，再交換 `LEFT` 與 `RIGHT` 指標 |
| **Delete Entire Tree（10.2.7）** | 空樹不動作 | **後序（post-order）**：先刪左、再刪右、最後 `free(TREE)` |

找極值（10.2.8–10.2.9）則不需走訪兩側，直接沿單側走到底即可：
- **Smallest Node**：沿 `LEFT` 走到最左節點（`TREE->LEFT == NULL`）。
- **Largest Node**：沿 `RIGHT` 走到最右節點（`TREE->RIGHT == NULL`）。

> **原文引用（p.305）**
> "Mirror image of a binary search tree is obtained by interchanging the left sub-tree with the right sub-tree at every node of the tree."

**要記住的觀點**：釋放整棵樹一定要走**後序（先子後父）**才不會釋放後迷失子指標；而找極值只需一路向左或向右，完全利用 BST 的偏序性質。

---

## 重點 4：Threaded Binary Tree——把浪費的 NULL 指標變成走訪捷徑

一般二元樹的鏈結表示法中，大量節點的 `left` 或 `right` 欄位都填滿了浪費空間的 `NULL` 指標，且中序走訪必須依賴遞迴呼叫堆疊或顯式堆疊。**Threaded Binary Tree（引線二元樹，10.3）** 把這些 `NULL` 指標改存指向**中序前驅（in-order predecessor）**或**中序後繼（in-order successor）**的特殊指標，稱為 **thread（引線）**。

> **原文引用（p.312）**
> "In the linked representation, a number of nodes contain a NULL pointer, either in their left or right fields or in both. This space that is wasted in storing a NULL pointer can be efficiently used to store some other useful piece of information. For example, the NULL entries can be replaced to store a pointer to the in-order predecessor or the in-order successor of the node. These special pointers are called threads and binary trees containing threads are called threaded trees."

依引線方向分成兩大類（p.312–313）：
- **One-way / Single-threaded（單向引線）**：
  - **Left-threaded**：僅將空的 `left` 指向中序前驅。
  - **Right-threaded**：僅將空的 `right` 指向中序後繼（最常見；最後一個中序節點仍維持 `NULL`）。
- **Two-way / Double-threaded / Fully threaded（雙向引線）**：同時利用空的 `left`（指向前驅）與 `right`（指向後繼）；唯有中序首節點的 `left` 與末節點的 `right` 保留 `NULL`。

為了區分指標究竟是指向「真正的子節點」還是「引線」，C 結構需額外加一個旗標欄位（如右引線樹的 `int thread;`，p.315）。走訪時先一路往左到底印出節點，若 `thread == 1` 就直接順著 `right` 跳到中序後繼並印出，否則進入右子樹重複往左到底，全程**零堆疊、線性時間**（Programming Example 2，p.315–316）：

```c
// 右引線二元樹的無堆疊中序走訪核心（整理自 p.315–316）
void inorder(struct tree *root) {
    struct tree *ptr = root, *prev;
    do {
        while (ptr != NULL) { prev = ptr; ptr = ptr->left; }
        if (prev != NULL) {
            printf(" %d", prev->val);
            ptr = prev->right;
            while (prev != NULL && prev->thread) {
                printf(" %d", ptr->val);
                prev = ptr;
                ptr = ptr->right;
            }
        }
    } while (ptr != NULL);
}
```

書中總結四大優點（p.314）：線性走訪、省去堆疊的時間與記憶體、無須父指標也能反推父節點、雙向引線可直接做中序正向與反向走訪。

> **原文引用（p.314）**
> "Thus, we see the basic difference between a binary tree and a threaded binary tree is that in binary trees a node stores a NULL pointer if it has no child and so there is no way to traverse back."

**要記住的觀點**：引線二元樹把原本浪費的 `NULL` 指標改裝成「往回跳的傳送門」，用 1 個旗標位元就消滅了中序走訪的遞迴堆疊。

---

## 重點 5：AVL Tree 的定義與平衡因子（Balance Factor）

為了徹底根除 BST 偏斜退化的問題，G.M. Adelson-Velsky 與 E.M. Landis 於 1962 年提出第一種自平衡二元搜尋樹——**AVL Tree（高度平衡樹，height-balanced tree）**。

> **原文引用（p.316）**
> "AVL tree is a self-balancing binary search tree invented by G.M. Adelson-Velsky and E.M. Landis in 1962. The tree is named AVL in honour of its inventors. In an AVL tree, the heights of the two sub-trees of a node may differ by at most one. Due to this property, the AVL tree is also known as a height-balanced tree. The key advantage of using an AVL tree is that it takes O(log n) time to perform search, insert, and delete operations in an average case as well as the worst case because the height of the tree is limited to O(log n)."

AVL 樹在每個節點額外維護一個整數欄位 **Balance Factor（平衡因子）**：

$$\text{Balance Factor} = \text{Height(left sub-tree)} - \text{Height(right sub-tree)}$$

合法的 AVL 樹要求**所有節點的平衡因子都必須落在 $\{-1, 0, +1\}$**（p.316–317）：
- **`+1`（left-heavy）**：左子樹比右子樹高 1 層。
- **`0`（balanced）**：左右子樹等高。
- **`-1`（right-heavy）**：右子樹比左子樹高 1 層。

一旦插入或刪除使任何節點的平衡因子變成 `+2` 或 `-2`，樹就失衡，必須在**臨界節點（critical node）**執行旋轉來恢復高度平衡。搜尋操作不改變樹結構，與一般 BST 完全相同且保證 $O(\log n)$。

**要記住的觀點**：AVL 樹靠「任意節點左右高度差 $\le 1$」的嚴格不變量鎖死樹高為 $O(\log n)$，讓搜尋、插入、刪除在最壞情況下都絕不退化。

---

## 重點 6：AVL Tree 的插入與四種旋轉（LL、RR、LR、RL）

AVL 插入先照標準 BST 把新節點插在葉端（新葉的平衡因子為 `0`），**只有從根到新節點這條路徑上的祖先**可能改變平衡因子（p.317–318）。若出現失衡，先找出**臨界節點（critical node）**：

> **原文引用（p.318）**
> "Critical node is the nearest ancestor node on the path from the inserted node to the root whose balance factor is neither –1, 0, nor 1."

依新節點相對於臨界節點 `A` 的落點，分為四類旋轉（p.318–321）：
1. **LL 旋轉（單右旋）**：新節點落在 `A` 左子樹的左子樹（`B` 升為根，`A` 降為 `B` 右子，原 `B` 的右子樹 `T2` 改掛 `A` 左側）。
2. **RR 旋轉（單左旋）**：新節點落在 `A` 右子樹的右子樹（LL 的鏡像）。
3. **LR 旋轉（雙旋轉）**：新節點落在 `A` 左子樹的右子樹（`C` 升為根，`B` 與 `A` 分居左右，`T1, T2` 歸 `B`，`T3, T4` 歸 `A`）。
4. **RL 旋轉（雙旋轉）**：新節點落在 `A` 右子樹的左子樹（LR 的鏡像）。

![AVL Tree 四大插入旋轉](images/ch10-avl-rotations.png)

書中在 Programming Example 3（p.324–327）用一個布林指標 `int *ht_inc` 由下往上回報「子樹高度是否增加」：一旦執行完任何一次旋轉，該子樹高度就恢復成插入前的高度，立刻把 `*ht_inc = FALSE`，因此**單次插入最多只需一次（單或雙）旋轉就能讓整棵樹重新合法**。

**要記住的觀點**：同側失衡（LL／RR）用單旋、折線失衡（LR／RL）用雙旋；每次旋轉都精準保持中序鍵值順序不變，且一次旋轉即恢復子樹原高。

---

## 重點 7：AVL Tree 的刪除與 R0／R1／R-1（及鏡像 L 類）旋轉

AVL 刪除同樣先走標準 BST 刪除，再沿刪除點往根尋找臨界節點 `A`（p.321–324）。書中依被刪節點 `X` 位於 `A` 的哪一側，將旋轉分為兩大類：
- `X` 在 `A` 的**左子樹** → 執行 **L 旋轉**（`L0`、`L1`、`L-1`，為 R 類的鏡像）。
- `X` 在 `A` 的**右子樹** → 執行 **R 旋轉**（`R0`、`R1`、`R-1`），再依 `A` 較重那側子樹的根 `B` 之平衡因子細分三種：

| 刪除旋轉 | 觸發條件（刪自 `A` 右側，看左子 `B` 之 BF） | 結構等同於 | 關鍵差異（旋轉後高度與 BF） |
|---|---|---|---|
| **R0** | $\text{BF}(B) = 0$ | LL 旋轉 | 新根 `B` 的 $\text{BF} = -1$、`A` 的 $\text{BF} = +1$；**子樹整體高度未縮短** |
| **R1** | $\text{BF}(B) = +1$ | LL 旋轉 | `B` 與 `A` 的 $\text{BF}$ 皆歸 `0`；子樹高度少 1（可能需繼續往祖先檢查） |
| **R-1** | $\text{BF}(B) = -1$ | LR 旋轉 | `B` 的右子 `C` 升為新根，子樹高度少 1 |

> **原文引用（p.322）**
> "R1 rotation is applied if the balance factor of B is 1. Observe that R0 and R1 rotations are similar to LL rotations; the only difference is that R0 and R1 rotations yield different balance factors."

> **原書印刷勘誤提醒**：p.324 說明 R-1 旋轉的文字寫 `"with T1 and A as its left and right child"`，對照同頁 Fig. 10.52(c) 應為 `B` 與 `A` 成為 `C` 的左右子節點，`T1, T2` 掛在 `B` 下、`T3, T4` 掛在 `A` 下。

**要記住的觀點**：AVL 刪除的 R0／R1／R-1 旋轉形狀其實就是 LL 與 LR 的重用，差別在高度變化——`R0` 旋完高度不減可立刻停手，`R1` 與 `R-1` 高度縮短後可能一路向上連鎖修正。

---

## 重點 8：Red-Black Tree 的五大性質與「兩倍高度」直覺

**Red-Black Tree（紅黑樹，10.5）** 由 Rudolf Bayer 於 1972 年發明（原名 *symmetric binary B-tree*）。它也是一種保證最壞時間 $O(\log n)$ 的自平衡 BST，特點是**葉節點（`NULL` 哨兵）不存資料**，每個節點額外存一個顏色位元（紅或黑），並嚴守五條性質（p.328）：

1. 每個節點非紅即黑。
2. 根節點永遠是黑色。
3. 所有葉節點（`NULL`）都是黑色。
4. 每個紅節點的兩個子節點必為黑色（**不能出現連續兩個紅節點**）。
5. 從任意節點出發到其任一葉節點的每條簡單路徑，包含**相同數量的黑節點**。

為什麼這五條看似抽象的染色規則能保證 $O(\log n)$ 樹高？作者給了極為直觀的「極端路徑比較」證明思路（p.328）：

> **原文引用（p.328）**
> "These constraints enforce a critical property of red-black trees. The longest path from the root node to any leaf node is no more than twice as long as the shortest path from the root to any other leaf in that tree."

> **原文引用（p.328）**
> "To understand the importance of these properties, it suffices to note that according to property 4, no path can have two red nodes in a row. The shortest possible path will have all black nodes, and the longest possible path would alternately have a red and a black node. Since all maximal paths have the same number of black nodes (property 5), no path is more than twice as long as any other path."

白話直覺：假設每條路徑都有 $k$ 個黑節點（性質 5），最短路徑全是黑節點（長度 $k$），最長路徑頂多紅黑交錯（性質 4 禁止紅紅相連，長度最多 $2k$）。最長不超過最短的兩倍，整棵樹就必定維持在「大致平衡」的 $O(\log n)$ 高度內。

**要記住的觀點**：紅黑樹用「不准連紅（性質 4）+ 黑高相等（性質 5）」鎖住「最長路徑 $\le 2 \times$ 最短路徑」，換來比 AVL 更寬鬆卻依然穩健的 $O(\log n)$ 保證。

---

## 重點 9：Red-Black Tree 的插入修復（5 Case）與刪除修復（6 Case）

紅黑樹的唯讀操作與標準 BST 完全相同，只有插入與刪除會威脅性質 2、4、5，需要靠**變色（recolouring）**與**旋轉**修復（p.330–337）。

### 插入修復（新節點一律著紅，掛上兩個黑葉子）
著紅才不會破壞性質 5（各路徑黑高），唯一風險是跟紅父節點衝突（性質 4）。依父 `P`、祖父 `G`、叔 `U` 分為五種情況（p.331–333）：
- **Case 1**：`N` 是根 → 改黑結束。
- **Case 2**：`P` 是黑 → 無衝突，結束。
- **Case 3**：`P` 紅且 `U` 紅 → `P, U` 改黑、`G` 改紅，再把 `G` 當成新 `N` 遞迴回 Case 1（唯一會往上傳遞的分支）。
- **Case 4**：`P` 紅、`U` 黑，`N` 在內側（如 `P` 是 `G` 左子而 `N` 是 `P` 右子）→ 對 `P` 旋轉拉直成外側，轉入 Case 5。
- **Case 5**：`P` 紅、`U` 黑，`N` 在外側（同側直線）→ 對 `G` 旋轉並互換 `P` 與 `G` 顏色，直接終止。

![Red-Black Tree 插入修復核心轉換](images/ch10-rb-insert-cases.png)

### 刪除修復（先降階為最多一個非葉子節點）
刪除雙子節點一樣先用前驅或後繼值覆蓋，化約成刪「最多一個非葉子」的節點（p.333–337）：
- 若被刪節點為**紅** → 直接用黑子頂替，無違規。
- 若被刪節點為**黑**且子節點為**紅** → 頂替後把子節點塗黑，補回黑高即結束。
- 若被刪節點與頂替子節點 `N` **皆為黑** → 經過 `N` 的路徑少 1 個黑節點（破壞性質 5），以兄弟 `S` 與其子節點分 6 種情況修復（假設 `N` 為 `P` 左子，右側對稱）：
  - **Del Case 1**：`N` 已是新根 → 結束。
  - **Del Case 2**：`S` 為紅 → 互換 `P, S` 顏色並對 `P` 左旋，使 `N` 換得黑兄弟後進入 Case 3–6。
  - **Del Case 3**：`P, S, SL, SR` 全黑 → `S` 塗紅，把缺黑問題上推給 `P` 遞迴回 Case 1。
  - **Del Case 4**：`P` 紅、`S, SL, SR` 全黑 → 互換 `P, S` 顏色即補齊黑高，結束。
  - **Del Case 5**：`S` 黑、近姪 `SL` 紅、遠姪 `SR` 黑 → 對 `S` 右旋並互換顏色，轉成 Case 6。
  - **Del Case 6**：`S` 黑、遠姪 `SR` 紅 → 對 `P` 左旋、`S` 繼承 `P` 原色、`P` 與 `SR` 塗黑，結束。

> **原書印刷勘誤提醒**：p.331 說明插入 Case 3 時誤寫「違反 Property 5」，實際違反的是 Property 4（紅父紅子衝突），變色正是為了在維持 Property 5 下解除衝突；此外 p.335–337 的 Fig. 10.61–10.64 圖說誤印為 `"Insertion in case 3–6"`，實皆為刪除（Deletion）案例。

### AVL Tree vs. Red-Black Tree 實務取捨（10.5.3）
紅黑樹適合對最壞時間敏感的即時系統（real-time applications）與複合資料結構底層；作者直接點出它與 AVL 樹的核心權衡：

> **原文引用（p.337）**
> "AVL trees also support O(log n) search, insertion, and deletion operations, but they are more rigidly balanced than red-black trees, thereby resulting in slower insertion and removal but faster retrieval of data."

**要記住的觀點**：紅黑樹靠「先用變色吸收、必要時才旋轉」把重平衡開銷壓低；**查詢極密集選 AVL，插入刪除頻繁選 Red-Black**。

---

## 重點 10：Splay Tree 的設計哲學與三種伸展旋轉（Zig、Zig-zig、Zig-zag）

**Splay Tree（伸展樹，10.6）** 由 Daniel Sleator 與 Robert Tarjan 發明，走的是一條截然不同的路線：**節點不存任何額外平衡欄位（沒有平衡因子，也沒有顏色）**，而是利用「最近存取過的元素很可能很快再被存取」的局部性直覺，每次存取節點 `N` 都透過 **splaying（伸展）** 把 `N` 一路旋轉到樹根。

> **原文引用（p.337）**
> "Splay trees were invented by Daniel Sleator and Robert Tarjan. A splay tree is a self-balancing binary search tree with an additional property that recently accessed elements can be re-accessed fast. It is said to be an efficient binary tree because it performs basic operations such as insertion, search, and deletion in O(log(n)) amortized time."

每次伸展由一連串 **splay steps** 組成，依 `N` 的父節點 `P` 是否為根，以及 `N, P, G`（祖父）的相對方向分為三步（p.338–339）：

1. **Zig step（單旋）**：`P` 就是樹根時，沿 `(N, P)` 邊做一次旋轉即可登頂；只會在初始深度為奇數時的最後一步出現。
2. **Zig-zig step（同側雙旋）**：`P` 非根，且 `N` 與 `P` 同為左子（或同為右子）。**關鍵順序：先旋 `(P, G)`，再旋 `(N, P)`**（不是連續對 `N` 做兩次普通單旋，這步正是伸展樹能壓平長鏈、達成攤還 $O(\log n)$ 的靈魂）。
3. **Zig-zag step（折線雙旋）**：`P` 非根，且 `N` 與 `P` 方向相反（左之右或右之左）。先旋 `(N, P)`，再旋 `(N, G)`（與 AVL 的 LR／RL 旋轉形狀相同）。

**要記住的觀點**：Splay Tree 零額外記憶體，靠 **Zig-zig（先父祖後子父）** 與 **Zig-zag** 邊把熱點推向樹根、邊順手壓平存取路徑，換取攤還 $O(\log n)$。

---

## 重點 11：Splay Tree 的操作、優缺點與全章五種樹橫向比較

Splay Tree 的所有基本操作都直接綁定 splaying（p.339–340）：
- **Search**：找到 `N` 就對 `N` 伸展並回傳指標；**若找不到，則對搜尋過程中最後經過的非空節點伸展**，再回傳 `NULL`。
- **Insert**：依 BST 搜尋，若已存在則對 `N` 伸展；否則插入新節點取代 `NULL` 後，立刻對 `N` 伸展成新根。
- **Delete**：找不到一樣對最後非空節點伸展；找到且非根時，照 BST 規則替換刪除，最後對原 `N` 的父節點 `P` 伸展。

書中 10.6.2 節（p.340–341）明列伸展樹的利弊：
- **優點**：具自我優化特性（特別適合實作 **caches** 與 **garbage collection**）、比 AVL／紅黑樹更容易實作、不需儲存額外 book-keeping 欄位、對重複鍵值同樣維持攤還 $O(\log n)$。
- **缺點**：若依排序順序依序存取所有節點，整棵樹會暫時退化成完全不平衡的單鏈（接著重新存取第一個節點時，單次操作會花 $O(n)$ 才重平衡，雖然整段序列攤還仍是 $O(\log n)$）；此外在**均勻隨機存取（uniform access）**下表現不如有最壞時間保證的平衡樹：

> **原文引用（p.341）**
> "For uniform access, the performance of a splay tree will be considerably worse than a somewhat balanced simple binary search tree. For uniform access, unlike splay trees, these other data structures provide worst-case time guarantees and can be more efficient to use."

綜合全章五種「高效率二元樹」的定位與取捨（忠於原書各節內容）：

| 結構 | 額外節點欄位 | 搜尋／增刪複雜度 | 核心機制與適用情境 |
|---|---|---|---|
| **BST** | 無 | 平均 $O(\log n)$；最壞 $O(n)$ | 左小右大排序；實作最簡，但怕偏斜輸入 |
| **Threaded BT** | 引線旗標 | 走訪線性且無需堆疊 | 回收 `NULL` 指標存中序前驅／後繼，省堆疊空間 |
| **AVL Tree** | Balance Factor | 平均與最壞皆 $O(\log n)$ | 高度差 $\le 1$ 最嚴格；查詢最快，增刪旋轉較多 |
| **Red-Black Tree** | 紅／黑 1 bit | 平均與最壞皆 $O(\log n)$ | 最長 $\le 2 \times$ 最短路徑；增刪較快，適合即時系統 |
| **Splay Tree** | 無 | 攤還 $O(\log n)$（單次可達 $O(n)$） | 存取即旋至根；快取／非均勻存取極強，均勻存取較弱 |

**要記住的觀點**：沒有「永遠最好」的樹——要無堆疊中序走訪用引線樹、要極致查詢用 AVL、要穩健增刪用紅黑樹、要零額外空間且吃時間局部性就用伸展樹。

---

## 本章總結（原書收尾）

本書第 10 章末的 *Points to Remember*（p.341）把五種樹各濃縮成一句核心定義：
1. **BST** 左子樹值小於根、右子樹值大於等於根，平均搜尋 $O(\log_2 n)$、最壞 $O(n)$；鏡像則是對每個節點互換左右子樹。
2. **Threaded Binary Tree** 把 `NULL` 欄位改指向中序前驅或後繼，分單向（single-threaded）與雙向（double-threaded）。
3. **AVL Tree** 是每個節點平衡因子（左高減右高）皆為 `0, 1, -1` 的高度平衡自平衡樹。
4. **Red-Black Tree** 又稱「對稱二元 B 樹（symmetric binary B-tree）」，雖實作複雜，但搜尋、插入、刪除皆享優良的最壞 $O(\log n)$ 時間。
5. **Splay Tree** 是能讓最近存取元素快速再次存取的自平衡 BST。

> **原文引用（p.341）**
> "A red-black tree is a self-balancing binary search tree which is also called as a ‘symmetric binary B-tree’. Although a red-black tree is complex, it has good worst case running time for its operations and is efficient to use, as searching, insertion, and deletion can all be done in O(log n) time."

---

## 精選習題／思考題

- **Review Question 3 & 8 & 9**（p.341）：說明 BST 樹高如何影響效能，並分別比較 AVL 樹與紅黑樹相較於一般 BST 的優勢。
- **Review Question 6 & 16**（p.341–342）：為何引線二元樹屬於高效率二元樹？並練習將 12 節點二元樹分別轉成單向中序、單向前序與雙向中序引線樹及其記憶體表示法。
- **Review Question 13 & 18**（p.342）：依序將 `16, 27, 9, 11, 36, 54, 81, 63, 72` 插入空 AVL 樹並逐步標記平衡因子與旋轉類型，再練習連續刪除觸發的 R／L 旋轉。
- **Review Question 14 & 15**（p.342）：整理紅黑樹五條性質與插入修復案例，並舉例說明伸展樹的 Zig／Zig-zig／Zig-zag 與優缺點。
- **True or False 2, 6, 8**（p.343）：檢核三個常見觀念陷阱——(2) 相同元素不同插入順序是否產出同一棵 BST？(6) AVL 刪除點在左子樹時該用 L 還是 R 旋轉？(8) Critical node 的定義是平衡因子「屬於」還是「不屬於」`{-1, 0, 1}`？

---

## 我的整理：本章帶走的 5 句話

1. **BST 用排序換來 $O(\log n)$ 平均搜尋，卻用樹高換風險**：輸入一旦有序就退化成鏈結串列，因此才誕生各種自平衡機制。
2. **引線二元樹解決的是「走訪空間」而非「樹高」**：把原本無用的 `NULL` 指標轉成中序捷徑，徹底拿掉遞迴／堆疊開銷。
3. **AVL 追求「極致高度平衡」，紅黑樹追求「低成本近似平衡」**：AVL 查詢較快、旋轉較頻繁；紅黑樹以「不連紅 + 黑高相等」容許兩倍高度差，換取更穩定的增刪表現。
4. **紅黑樹的修復邏輯永遠是「變色能解就不旋轉，內側折線先轉外側」**：無論插入或刪除，上推遞迴分支只做變色，結構旋轉都是收尾動作。
5. **Splay Tree 用「存取即登頂」取代任何額外平衡欄位**：靠 Zig-zig 順手壓平長鏈，在熱點集中的快取場景極強，但不保證單次操作最壞時間。

---

## 知識樹定位與對應

- **知識樹位置**：`Ch.9 Trees（一般二元樹與三種走訪）` → **本章 `Ch.10 Efficient Binary Trees`** → `Ch.11 Multi-way Search Trees（B-Tree / B+ Tree 將二元平衡延伸至磁碟多路樹）` + `Ch.14 Searching and Sorting`
- **另一本書對應**：
  - [CLRS 第 12 章 Binary Search Trees](../clrs/ch12-binary-search-trees.md)：專注 BST 的數學性質、中序後繼／前驅與 `TRANSPLANT` 刪除法、隨機建樹期望樹高 $O(\log n)$ 的嚴謹證明。
  - [CLRS 第 13 章 Red-Black Trees](../clrs/ch13-red-black-trees.md)：以單一哨兵 `T.nil` 嚴謹給出紅黑樹高界證明（$h \le 2\lg(n+1)$）與完整迴圈不變量；AVL 樹與 Splay 樹在 CLRS 4e 僅出現於習題／Problem，而 Threaded Binary Tree 在 CLRS 未涵蓋。
- **本專案實作對應**：
  - [16-bst/README.md](../../16-bst/README.md)（BST 完整 C 實作與操作）
  - [17-avl-tree/README.md](../../17-avl-tree/README.md)（AVL Tree 平衡因子與四種旋轉實作）
  - [18-red-black-tree/README.md](../../18-red-black-tree/README.md)（Red-Black Tree 插入刪除修復實作；Threaded Binary Tree 與 Splay Tree 本專案未實作）
