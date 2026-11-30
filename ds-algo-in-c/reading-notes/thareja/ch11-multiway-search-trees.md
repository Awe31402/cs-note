# 第 11 章：Multi-way Search Trees（多路搜尋樹）

> 對應原書 p.344–360（PDF p.358–374，換算：`PDF 頁 = 書頁 + 14`）｜**完整版**

## 這章在幹嘛

上一章（Ch.10）的平衡二元搜尋樹（AVL、Red-Black Tree）每個節點只存 1 個鍵值、最多 2 個子節點；但當資料量膨脹到必須存放在**磁碟（secondary storage）**時，過高的樹高會帶來災難性的磁碟存取次數。本章的核心問題是：**如何透過讓單一節點容納多個鍵值與多條分支，大幅壓低樹高、貼合磁碟區塊 I/O，以及針對字串集合改用路徑位置來加速前綴查詢？**

整章由一般化概念出發，依序展開四種核心多路樹結構：

1. **M-way Search Tree（多路搜尋樹，11.1）**：把 BST 從 $M = 2$ 推廣到一般階數 $M > 2$，奠定多鍵排序與區間子樹的不變量
2. **B Tree（B 樹，11.2）**：加入「半滿下限」與「全葉同層」平衡條件，專為磁碟與資料庫索引設計
3. **B+ Tree（B+ 樹，11.3）**：將資料全部下沉到葉層並以鏈結串列串聯，成為資料庫實務最常用的多層索引結構
4. **2-3 Tree（11.4）與 Trie（字典樹／前綴樹，11.5）**：前者展示極簡的 2-node / 3-node 高度平衡樹，後者跳脫鍵值比較、以「節點位置代表字串前綴」實現 $O(m)$ 字串檢索

---

## 重點 1：從 BST 到 M-way Search Tree（多路搜尋樹的一般定義）

二元搜尋樹（BST）每個節點存 1 個鍵值、指向 2 棵子樹（可視為 $M = 2$）。**M-way Search Tree（$M$ 路搜尋樹）** 將此概念推廣到階數（degree / order）$M > 2$：每個節點最多可存 **$M - 1$ 個遞增排序的鍵值**（$K_0 < K_1 < \dots < K_{n-1}$），以及最多 **$M$ 個子樹指標**（$P_0, P_1, \dots, P_n$）。

> **原文引用（p.344）**
> "The same concept is used in an M-way search tree which has M – 1 values per node and M sub-trees. In such a tree, M is called the degree of the tree. Note that in a binary search tree M = 2, so it has one value and two sub-trees. In other words, every internal node of an M-way search tree consists of pointers to M sub-trees and contains M – 1 keys, where M > 2."

$M$ 只是**上限**，不強制每個節點都塞滿：

> **原文引用（p.345）**
> "In an M-way search tree, it is not compulsory that every node has exactly M–1 values and M sub-trees. Rather, the node can have anywhere from 1 to M–1 values, and the number of sub-trees can vary from 0 (for a leaf node) to i + 1, where i is the number of key values in the node. M is thus a fixed upper limit that defines how many key values can be stored in the node."

**排序不變量（p.345）**：把節點看成交替排列的 `P0 | K0 | P1 | K1 | ... | Kn-1 | Pn`：
- 指標 $P_i$ 所指子樹中的所有鍵值，都嚴格**小於** $K_i$（$0 \le i \le n - 1$）
- 指標 $P_i$ 所指子樹中的所有鍵值，都嚴格**大於** $K_{i-1}$（即每個鍵值將左右兩側子樹切分成互不重疊的數值區間）
- 每棵子樹本身也遞迴滿足 M-way Search Tree 規則

（勘誤備註：原書 p.345 第二條規則將下標範圍誤印為 `0 ≤ i ≤ n-1`，對應 $P_1 \dots P_n$ 與 $K_0 \dots K_{n-1}$ 時實際應為 $1 \le i \le n$。）

**要記住的觀點**：M-way Search Tree 就是把 BST 的「1 鍵分 2 路」泛化為「$i$ 鍵分 $i+1$ 路」；光有這個定義還不保證平衡，因此需要下一節的 B Tree 補上高度與填充率限制。

---

## 重點 2：B Tree 的定義與四大平衡性質

**B Tree（B 樹）** 由 **Rudolf Bayer 與 Ed McCreight 於 1970 年**提出，是專為磁碟存取設計的特化 M-way Search Tree。由於單一節點可放大量鍵值，整棵樹變得「又寬又矮（bushy）」，搜尋、插入與刪除都能在對數攤還時間內完成（p.345）。

> **原文引用（p.345）**
> "A B tree is a specialized M-way tree developed by Rudolf Bayer and Ed McCreight in 1970 that is widely used for disk access. A B tree of order m can have a maximum of m–1 keys and m pointers to its sub-trees. A B tree may contain a large number of key values and pointers to sub-trees. Storing a large number of keys in a single node keeps the height of the tree relatively small."

一棵階數（order）為 $m$ 的 B Tree 除了具備 M-way Search Tree 的所有性質，還必須同時滿足**四條額外性質**（p.345）：
1. **子節點上限**：每個節點**最多**有 $m$ 個子節點（對應最多 $m - 1$ 個鍵值）。
2. **內部節點半滿下限**：除了根節點與葉節點以外，每個節點**至少**有 $m/2$ 個子節點（書中寫作 `m/2`，嚴格定義為 $\lceil m/2 \rceil$），強迫樹保持茂密（bushy），避免退化成瘦長鏈條。
3. **根節點下限**：只要根節點不是葉節點，它**至少**有 2 個子節點。
4. **全葉同層**：**所有葉節點都位於同一層（same level）**。

**要記住的觀點**：B Tree 靠「全葉同層 + 非根內部節點至少半滿」兩條硬規則鎖死樹高，使海量資料也能在極少層數內定位。

---

## 重點 3：B Tree 的搜尋與「自底向上分裂」插入

### 搜尋（11.2.1，p.346）
與 BST 完全同構：從根節點開始，在當前節點的有序鍵值間決定落入哪個區間指標 $P_i$（例如在 Fig. 11.4 找 `59`：根 `45 < 59` 走右子樹 `[49, 63]`，因 `49 ≤ 59 ≤ 63` 走中間子樹 `[54, 59, 61]` 命中）；若走到葉節點仍無對應子樹則宣告不存在。

> **原文引用（p.346）**
> "Since the running time of the search operation depends upon the height of the tree, the algorithm to search for an element in a B tree takes O(logt n) time to execute."

### 插入（11.2.2，p.346–347）
**B Tree 的所有插入一律從葉節點層（leaf node level）發生**，演算法骨架如下（整理自 p.346）：

```text
BTree-Insert(T, key):
  1. 搜尋找到 key 應落入的目標葉節點 L
  2. 若 L 未滿（鍵數 < m - 1）：
       依遞增順序直接將 key 插入 L，結束
  3. 若 L 已滿（已有 m - 1 個鍵）：
       (a) 將 key 依序併入 L 的鍵集合（暫時共 m 個鍵）
       (b) 以中位數（median）將節點分裂成兩個半滿節點
       (c) 將中位數上推（push up）至父節點
           若父節點也已滿，對父節點遞迴重複步驟 3（直到不滿或根分裂長高一層）
```

書中 **Example 11.1**（order 5，依序插入 `8, 9, 39, 4`，p.346–347）完整示範三種情境：
- 插 `8, 9`：葉節點未滿（$< 4$ 鍵），直接排序放入。
- 插 `39`：葉 `[21, 27, 36, 42]` 已滿 → 排成 `[21, 27, 36, 39, 42]` → 中位數 `36` 上推到根，分裂成 `[21, 27]` 與 `[39, 42]`。
- 插 `4`：葉 `[7, 8, 9, 11]` 滿而分裂、中位數 `8` 上推，連帶讓已滿的根 `[18, 36, 45, 72]` 再次分裂，推出新根 `36`——**B Tree 是由下往上分裂、從根部向上長高**，因此所有葉節點永遠自動保持同層。

**要記住的觀點**：B Tree 插入永遠先找葉子、滿了就「取中位數上推 + 左右各半分裂」；只有根節點分裂時樹高才加 1，自然守住全葉同層。

---

## 重點 4：B Tree 的刪除（借用兄弟、合併與降高）

與插入相同，**B Tree 的刪除最終也都化約到葉節點處理**（11.2.3，p.347–349）：

- **情況 A：刪除目標在內部節點**——用該鍵值的**中序前驅（predecessor）或中序後繼（successor）**取代它。由於前驅／後繼必定落在葉節點，後續直接轉為「從葉節點刪除」。

> **原文引用（p.348）**
> "To delete an internal node, promote the successor or predecessor of the key to be deleted to occupy the position of the deleted key. This predecessor or successor will always be in the leaf node. So the processing will be done as if a value from the leaf node has been deleted."

- **情況 B：從葉節點刪除**，依序判斷三條分支（整理自 p.347）：

```text
BTree-Delete-Leaf(L, key):
  1. 若 L 的鍵數 > 最低鍵數下限：
       直接刪除 key，結束
  2. 否則（刪除後會低於下限），嘗試向相鄰兄弟「借鍵」（透過父節點旋轉）：
       (a) 若左兄弟有餘裕：左兄弟最大鍵上推父節點，父節點間隔鍵下拉補進 L
       (b) 否則若右兄弟有餘裕：右兄弟最小鍵上推父節點，父節點間隔鍵下拉補進 L
  3. 否則（左右兄弟都剛好在下限）：
       將 L、相鄰兄弟與父節點的間隔鍵合併（merge）成單一葉節點；
       若父節點抽掉間隔鍵後也低於下限，向上遞迴傳遞（可能一路合併到根，使樹高減 1）
```

書中 **Example 11.2**（order 5，依序刪 `93, 201, 180, 72`，p.348）恰好逐一演練上述四步：刪 `93`（葉有餘裕直接刪）→ 刪 `201`（內部節點，提拔後繼 `243` 頂替）→ 刪 `180`（葉不足，從右兄弟借 `256` 上父、拉下 `243`）→ 刪 `72`（兄弟皆不足，逐層合併並讓根 `108` 下沉，整棵樹高度由 3 縮成 2）。

> **原書細節勘誤備註**：p.347 步驟 2–3 寫葉節點最低鍵數為 `m/2 elements`，嚴格對應階數 $m$ 的最低鍵數應為 $\lceil m/2 \rceil - 1$（例如 Example 11.2 中 $m = 5$，葉節點最低鍵數為 $2$ 而非 $2.5$）。

**要記住的觀點**：B Tree 刪除口訣是「內部找後繼換到葉 → 葉夠就刪、不夠先向兄弟借（經父旋轉）、借不到就連父鍵一起合併並向上傳遞」。

---

## 重點 5：為什麼資料庫要用大階數 $m$ 的 B Tree？（11.2.4）

書中 11.2.4 節（p.350）從真實資料庫規模切入：現代資料庫動輒儲存數億至數百億筆紀錄（例如電信計費資料庫超過 500 億筆、達 TB 等級）。主記憶體（RAM）昂貴、容量小且具揮發性，資料勢必存在磁碟上；但磁碟與 RAM 的速度落差極大：

> **原文引用（p.350）**
> "But accessing data from magnetic disks is 10,000 to 1,000,000 times slower than accessing it from the main memory. So, B trees are often used to index the data and provide fast access."

作者用一個直覺數字對比索引威力（p.350）：
- **無索引、未排序資料庫**（$1,000,000$ 筆）：最壞需要 $O(n) = 1,000,000$ 次比較
- **階數 $m = 10$ 的 B Tree 索引**：最壞只需 **$114$ 次比較**（$O(\log n)$）

實務上 B Tree 的階數 $m$ 通常設得非常大（**$m = 128$ 到 $512$**，即單一節點放 127–511 個鍵與 128–512 個子指標），背後有**三大硬體與演算法理由**（p.350）：
1. **磁碟存取極慢**：既然讀一次磁碟成本極高，就應該在**單次存取中抓回盡可能多的鍵值**。
2. **磁碟是區塊導向裝置（block-oriented device）**：資料以「區塊（block）」為單位讀寫，把 $m$ 放大到剛好讓**一整個 B Tree 節點塞滿一個磁碟區塊**，可最小化搬進主記憶體的 I/O 次數。
3. **極小化樹高**：$m$ 越大、分支越寬，樹高越矮，搜尋速度大幅提升。

> **原文引用（p.350）**
> "Disk is a block-oriented device. That is, data is organized and retrieved in terms of blocks. So while using a B tree (generalized M-way search tree), a large value of m is used so that one single node of the tree can occupy the entire block. In other words, m represents the maximum number of data items that can be stored in a single block."

**要記住的觀點**：B Tree 的設計完全圍繞「1 個節點 = 1 個磁碟 Block」——用大階數 $m$ 把昂貴的磁碟 I/O 壓縮到極少層數。

---

## 重點 6：B+ Tree 的結構革新與 B Tree 對照表（Table 11.1）

**B+ Tree（B+ 樹，11.3，p.351）** 是 B Tree 的經典變體，也是資料庫系統最常採用的索引結構。它做出兩項關鍵改動：
1. **索引與資料徹底分離**：**所有實際資料紀錄（records）只存在葉節點**；所有內部節點稱為 **index nodes（或 i-nodes）**，只放引導搜尋用的鍵值。實務上常將內部 i-nodes 留在主記憶體（RAM），葉節點放在磁碟。
2. **葉層串接成鏈結串列**：所有葉節點依排序順序用鏈結串列彼此相連，使循序掃描與範圍查詢極為高效。

> **原文引用（p.351）**
> "A B+ tree is a variant of a B tree which stores sorted data in a way that allows for efficient insertion, retrieval, and removal of records, each of which is identified by a key. While a B tree can store both keys and records in its interior nodes, a B+ tree, in contrast, stores all the records at the leaf level of the tree; only keys are stored in the interior nodes."

從資料庫索引視角看，書中給了一個精準比喻：

> **原文引用（p.351）**
> "A B+ tree can be thought of as a multi-level index in which the leaves make up a dense index and the non-leaf nodes make up a sparse index."

- 葉層構成**稠密索引（dense index）**（涵蓋每筆紀錄）
- 非葉層構成**稀疏索引（sparse index）**（只放分界鍵引路）

![B Tree 與 B+ Tree 的結構與分裂比較](images/ch11-b-tree-vs-bplus-tree.png)

書中 **Table 11.1**（p.351）將兩者差異整理成 6 項對照：

| 項目 | B Tree（原書描述） | B+ Tree（原書描述） |
|---|---|---|
| 1. 鍵值重複 | Search keys are not repeated（搜尋鍵不重複） | Stores redundant search key（存有重複的搜尋鍵） |
| 2. 資料位置 | Data is stored in internal or leaf nodes（內部與葉節點皆可存資料） | Data is stored only in leaf nodes（資料只存在葉節點） |
| 3. 搜尋穩定度 | Searching takes more time as data may be found in a leaf or non-leaf node（資料可能在內部或葉層找到） | Searching data is very easy as the data can be found in leaf nodes only（一律落於葉層，磁碟存取次數一致） |
| 4. 刪除複雜度 | Deletion of non-leaf nodes is very complicated（刪除非葉節點很複雜） | Deletion is very simple because data will be in the leaf node（資料全在葉層，刪除較單純） |
| 5. 葉層鏈結 | Leaf nodes cannot be stored using linked lists（葉節點不以鏈結串列相連） | Leaf node data are ordered using sequential linked lists（葉節點以循序鏈結串列有序連接） |
| 6. 整體結構 | The structure and operations are complicated（結構與操作較複雜） | The structure and operations are simple（結構與操作較簡潔，同時支援隨機與循序存取） |

**要記住的觀點**：B+ Tree 把「引路（i-nodes）」與「存資料（leaves）」分家並串起葉層，換來**一致的查詢 I/O 次數**與**原生範圍／循序掃描能力**。

---

## 重點 7：B+ Tree 的插入與刪除（複製 vs. 移動的關鍵差異）

B+ Tree 與 B Tree 在操作上最容易考的差別，在於**分裂與合併時「葉層」和「索引層（i-nodes）」的處理規則不同**（11.3.1–11.3.2，p.352–353）：

### 插入（整理自 Fig. 11.10，p.352）
```text
Step 1: Insert the new node as the leaf node.
Step 2: If the leaf node overflows, split the node and COPY the middle element to next index node.
Step 3: If the index node overflows, split that node and MOVE the middle element to next index page.
```
- **葉節點分裂 → 複製（copy）**：中間鍵必須留在葉層（否則資料就丟失了），同時**複製**一份進父索引節點當分界鍵——這正是 Table 11.1 所說「B+ Tree 存有重複搜尋鍵」的來源（見 Example 11.5，p.352，鍵 `34` 同時存在於索引層與葉層）。
- **索引節點分裂 → 移動（move）**：i-nodes 只負責引路，分裂時直接把中間鍵往上**搬移**（與 B Tree 相同），不在原索引層留副本。
- 分裂可能一路往上連鎖（cascade）直到根節點，使樹高加 1。（勘誤備註：原書 p.352 內文 "If the root node splits, a new leaf node is created..." 應為筆誤，根分裂產生的是新的**根／索引節點**。）

### 刪除（整理自 Fig. 11.12，p.352–353）
```text
Step 1: Delete the key and data from the leaves.
Step 2: If the leaf node underflows, merge that node with the sibling and delete the key in between them.
Step 3: If the index node underflows, merge that node with the sibling and move down the key in between them.
```
- 刪除一律發生在葉層；若葉節點下溢（underflow），與相鄰兄弟合併並**刪掉**父層介於兩者間的重複索引鍵；若導致父索引節點也下溢，則將索引節點與兄弟合併並把上層間隔鍵**拉下來**，可能一路連鎖到根使樹高減 1（Example 11.6，p.353）。

> **原文引用（p.353）**
> "Insertion and deletion operations are recursive in nature and can cascade up or down the B+tree, thereby affecting its shape dramatically."

**要記住的觀點**：B+ Tree 操作牢記「葉分裂用 **Copy**、索引分裂用 **Move**；葉合併直接刪分隔鍵、索引合併把父分隔鍵拉下來」。

---

## 重點 8：2-3 Tree 的結構與搜尋（2-node 與 3-node）

一般 BST 平均操作時間 $O(\log N)$，但最壞會退化到 $O(N)$；為了永遠保證 $O(\log N)$ 樹高與操作時間，除了上一章的 AVL / Red-Black Tree 和前文的 B Tree，本章 11.4 節（p.353–357）獨立介紹了最簡潔的多路平衡樹：**2-3 Tree**。

**核心結構規則（p.353）**：
- **2-node**：存 **1 個資料值**，有 **2 個子節點**（左、右）。
- **3-node**：存 **2 個資料值**，有 **3 個子節點**（左、中、右）。
- 每個內部節點只能是 2-node 或 3-node，且**所有葉節點都位於同一層（最底層）**。

> **原文引用（p.353）**
> "In a 2-3 tree, each interior node has either two or three children."
> "This means that a 2-3 tree is not a binary tree. In this tree, all the leaf nodes are at the same level (bottom level)."

**搜尋規則（11.4.1，p.354）**：從根開始比較目標值 $x$ 與節點鍵值 $k_1$（及可能的 $k_2$）：
- 若 $x < k_1$ → 往左子樹
- 若 $x \ge k_1$ 且為 2-node → 往右子樹
- 若 $x \ge k_1$ 且為 3-node → 若 $x < k_2$ 往中子樹，否則（$x \ge k_2$）往右子樹
（在 Example 11.7，p.354 中，找 `63` 依序走根 `[54, 90]` 的中子樹 `[72]`，再走左子樹命中葉 `63`。）

**要記住的觀點**：2-3 Tree 本質上就是「階數 $m = 3$ 的 B Tree」，只靠 2-node 與 3-node 兩種節點形態即可保證嚴格 $O(\log N)$ 平衡。

---

## 重點 9：2-3 Tree 的分裂插入與合併刪除

### 插入（11.4.2，p.354–356）
一律先定位到目標葉節點並插入新值：
- 若插入後該節點仍是 1 鍵或 2 鍵（合法）→ 結束。
- 若變成 **3 個資料值（$L, M, R$）** 違反性質 → **分裂節點**：將中位數 $M$ 推入父節點 $P$，原本的 $L$ 與 $R$ 各自成為獨立節點；若父節點也因此變成 3 個值，則繼續向上連鎖分裂（Example 11.8，p.355–356，插入 `37` 觸發葉分裂，插 `47` 更觸發「葉 → 父節點」兩層連鎖分裂）。

### 刪除（11.4.3，p.356–357）
與插入不同，要刪除的目標值 $x$ 可能位於任意節點：

> **原文引用（p.356）**
> "In insertion, the new value had to be added in any of the leaf nodes but in deletion it is not necessary that the value has to be deleted from a leaf node. The value can be deleted from any of the nodes. To delete a value x, it is replaced by its in-order successor and then removed. If a node becomes empty after deleting a value, it is then merged with another node to restore the property of the tree."

- **內部節點刪除**：先將 $x$ 與其**中序後繼（in-order successor）**交換，使其落到葉節點後再移除。
- **空節點修復（merge）**：若移除後某節點剩下 $< 1$ 個資料值（變空），就把父節點中對應的鍵值拉下來與左兄弟合併；若父節點（內部節點）也因此變空，則繼續向上拉鍵合併，最末可能讓根節點下沉合併、整棵樹高度減 1（Example 11.9，p.356–357，連刪 `69, 72, 99, 81` 完整示範）。

![2-3 Tree 分裂機制與 Trie 前綴樹結構](images/ch11-23-tree-and-trie.png)

**要記住的觀點**：2-3 Tree 用「滿 3 鍵就上推中位數分裂、變 0 鍵就拉下父鍵合併」維持對稱平衡，完全不需要二元平衡樹複雜的左右旋轉分類。

---

## 重點 10：Trie（前綴樹／位置樹）與 BST、Hash Table 的取捨

本章最後一節（11.5，p.358–359）轉向另一種截然不同的多路樹：**Trie**。此名稱取自 **'retrieval'**，由 **Edward Fredkin 於 1960 年代**提出，主要用來儲存**字串（strings）**鍵值，本質上是一棵 **$k$-ary position tree（$k$ 元位置樹）**。

Trie 與 BST 最根本的哲學差異在於：**節點不直接存放完整的鍵值，鍵值是由「從根走到該節點的路徑位置」決定的**：

> **原文引用（p.358）**
> "In contrast to binary search trees, nodes in a trie do not store the keys associated with them. Rather, a node’s position in the tree represents the key associated with that node. All the descendants of a node have a common prefix of the string associated with that node, and the root is associated with the empty string."

### 相較於 BST 的三大優勢（p.358）
1. **更快的搜尋（Faster search）**：查詢長度為 $m$ 的字串，Trie 最壞只需 **$O(m)$**（逐字元往下走，與樹中總字數 $n$ 無關）；反觀平衡 BST 要做 $O(\log n)$ 次鍵值比較，每次比較字串最壞花 $O(m)$，總最壞時間達 **$O(m \log n)$**。
2. **更省空間（Less space）**：當資料集包含大量短字串時，共同前綴共用相同路徑節點，不必在每個節點重複存放完整字串。
3. **最長前綴比對（Longest prefix-matching）**：天然支援找出與輸入共享最長共同前綴的鍵值。

> **原文引用（p.358）**
> "Searching for keys is faster, as searching a key of length m takes O(m) time in the worst case. On the other hand, a binary search tree performs O(logn) comparisons of keys, where n is the number of nodes in the tree. Since search time depends on the height of the tree which is logarithmic in the number of keys (if the tree is balanced), the worst case may take O(m log n) time."

### 相較於 Hash Table 的三大優勢（p.358）
1. **無雜湊碰撞（collision-free）**：最壞情況保證 $O(m)$，不像不完美的雜湊表可能因大量碰撞退化（詳見第 15 章）。
2. **無須設計或調整雜湊函式**：新增大量鍵值時不必重新設計 hash function。
3. **天然字典序排序**：可依預定字母順序（alphabetical ordering）直接排序輸出所有鍵值。

### 兩大缺點與常見應用（p.358–359）
- **缺點**：
  1. 若資料直接放在隨機存取延遲高的**硬碟等次級儲存裝置**上，Trie 的多層指標跳躍可能比雜湊表更慢。
  2. **並非所有鍵值都容易唯一表示成字串**——例如浮點數 `1` 可以寫成 `1.0`、`1.00`、`+1.0` 等多種等價字串形式。
- **應用**：行動電話等裝置的**字典儲存**（快速搜尋、插入、刪除），以及**近似比對演算法（approximate matching）**與**拼字檢查軟體（spell-checking software）**。

**要記住的觀點**：Trie 用「字元路徑」取代「整串比較」與「雜湊函式」，把字串查詢鎖死在 $O(m)$ 並免費附贈前綴共享與字典序，但只適合可正規化為字串且常駐記憶體的資料。

---

## 本章總結（原書收尾）

本書第 11 章末的 *Points to Remember*（p.359）將五個核心結構濃縮成記憶錨點：
1. **M-way Search Tree** 階數為 $M$（$M > 2$），每節點含最多 $M - 1$ 個鍵與 $M$ 個子樹指標。
2. **B Tree（階數 $m$）** 單一節點最多有 $m - 1$ 鍵與 $m$ 子指標，能存放大量鍵值以壓低樹高。
3. **B+ Tree** 是 B Tree 的變體，將紀錄全存在葉層、內部節點僅放索引鍵，使插入、檢索、移除更高效。
4. **Trie** 是一種 $k$-ary position tree，節點不存完整鍵值，而是以節點在樹中的位置代表對應字串鍵。
5. **2-3 Tree** 每個內部節點必有 2 或 3 個子節點，並非二元樹。

> **原文引用（p.359）**
> "A B+ tree is a variant of B tree which stores sorted data in a way that allows for efficient insertion, retrieval, and removal of records, each of which is identified by a key. B+ tree record data at the leaf level of the tree; only keys are stored in interior nodes."

---

## 精選習題／思考題

- **Review Question 1**（p.359）：為何在 B Tree 中通常需要很大的階數 $m$？（對應磁碟 block 與樹高分析）
- **Review Question 2 & 3**（p.359）：比較 B Tree 與 B+ Tree 的差異；在哪些情境下你會偏好使用 B+ Tree？
- **Review Question 5 & 6**（p.359）：分別比較 Trie 與 Binary Search Tree、Trie 與 Hash Table，並條列 Trie 的優缺點。
- **Review Question 10**（p.359）：針對依序到達的序列 `90, 27, 7, 9, 18, 21, 3, 4, 16, 11, 21, 72`，手動建立一棵階數為 5 的 B+ Tree。（留意葉分裂複製 vs. 索引分裂上移）
- **Review Question 12**（p.359）：試論證「階數為 2 的 B Tree 是 full binary tree（滿二元樹）」這句話。

---

## 我的整理：本章帶走的 5 句話

1. **多路搜尋樹是為磁碟 I/O 而生**：把一個節點塞滿一整個磁碟區塊（$m = 128\text{–}512$），換取極低樹高，將百萬筆查詢從 $O(n)$ 壓成百次以內比較。
2. **B Tree 靠「全葉同層 + 半滿下限」自底向上平衡**：插入滿了就取中位數上推並分裂，刪除不足就先向兄弟借（經父旋轉）、借不到再拉父鍵合併。
3. **B+ Tree 把索引與資料徹底解耦**：內部 i-nodes 做稀疏索引、葉層存全量資料並串成鏈結串列，記住核心口訣——**葉分裂 Copy 中位數、索引分裂 Move 中位數**。
4. **2-3 Tree 是極簡的多路平衡範本**：只有 2-node 與 3-node，不需要旋轉分類，靠「3 鍵分裂、0 鍵合併」即可保證 $O(\log N)$。
5. **Trie 是換維度的 $O(m)$ 字串樹**：不靠鍵值比較也不靠雜湊，用「路徑位置」表達字串前綴，換取最壞 $O(m)$ 搜尋、共同前綴省空間與天然字母排序。

---

## 知識樹定位與對應

- **知識樹位置**：`Ch.9 Trees（一般樹與二元樹）` + `Ch.10 Efficient Binary Trees（BST / AVL / Red-Black Tree）` → **本章 `Ch.11 Multi-way Search Trees`** → `Ch.15 Hashing and Collision（與 Trie / 索引檢索對照）` + `Ch.16 Files（檔案組織與索引結構應用）`
- **另一本書對應**：
  - [CLRS 第 18 章 B-Trees](../clrs/ch18-b-trees.md)
    - **關鍵差異**：Thareja 以**階數 $m$** 定義 B Tree 並採「**自底向上（bottom-up）**先插到葉、滿了再回頭分裂」的教學法，同時橫向涵蓋 **B+ Tree 與 2-3 Tree**；CLRS 第 18 章則以**最小度數 $t \ge 2$**（每節點最多 $2t - 1$ 鍵）嚴格推導高度上界定理 $h \le \log_t \frac{n+1}{2}$ 與磁碟 `DISK-READ` / `DISK-WRITE` 次數分析，並採「**單趟由上往下（top-down single-pass）**預先分裂滿節點」的插入與刪除演算法（B+ Tree 僅於節末簡述）。
  - [CLRS 第 12 章 Binary Search Trees](../clrs/ch12-binary-search-trees.md)（Problem 12-2 Radix trees / Trie）
    - **關鍵差異**：Thareja 在本章 11.5 專節從實用角度完整介紹 **Trie** 與 BST / Hash Table 的優缺點取捨；CLRS 則將前綴樹概念（Radix Tree）收錄於第 12 章習題 Problem 12-2，著重於位元字串排序的漸近分析。
- **本專案實作對應**：
  - [31-b-tree/README.md](../../31-b-tree/README.md)（依 CLRS 最小度數 $t$ 實作之 C 語言 B-Tree：單趟預分裂插入與刪除；B+ Tree 與 2-3 Tree 本專案未獨立實作）
  - [19-trie/README.md](../../19-trie/README.md)（C 語言陣列子指標 Trie 實作，支援插入、前綴計數 `pass`、刪除與字典序自動完成）
