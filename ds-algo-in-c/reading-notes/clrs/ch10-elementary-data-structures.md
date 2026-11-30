# 第 10 章：Elementary Data Structures（基礎資料結構）

> 對應原書 PDF p.344–367｜**完整版**

## 這章在幹嘛

進入 Part III（Data Structures）的第一章，任務是用最基本的**陣列（arrays）與指標（pointers）**，把抽象的**動態集合（dynamic sets）**落地成具體可操作的基礎容器。這章刻意不談複雜的平衡或雜湊技巧，而是把所有進階結構的「共同樂高積木」一次定義清楚。

整章依底層記憶體組織方式分成三大塊：

1. **陣列為底的簡單結構（10.1）**：從一維陣列的位址公式與指標間接層講起，延伸到二維矩陣的四種配置與區塊儲存，再落實到 LIFO **Stack** 與環狀陣列 **Queue**。
2. **鏈結串列與哨兵設計（10.2）**：從無序雙向鏈結串列的 `SEARCH`、`PREPEND`、`INSERT`、`DELETE` 出發，對比陣列與串列的操作取捨，再引入**哨兵節點（sentinel `L.nil`）**消除邊界分支並做常數時間優化。
3. **有根樹的指標表示法（10.3）**：從標準三指標二元樹（`p`, `left`, `right`）切入，進而提出解決「任意分支度」難題的 **Left-Child, Right-Sibling** 表示法，並串連全書其他樹狀結構的記憶體取捨。

> **原文引用（PDF p.344）**
> "In this chapter, we examine the representation of dynamic sets by simple data structures that use pointers. Although you can construct many complex data structures using pointers, we present only the rudimentary ones: arrays, matrices, stacks, queues, linked lists, and rooted trees."

---

## 重點 1：陣列記憶體定址公式與變長物件的指標解法（10.1.1）

CLRS 4e 在第 10 章特別補上了陣列與矩陣的底層定址模型（PDF p.344–345）。假設陣列在記憶體中佔據**連續位元組**，起始位址為 $a$、起始索引為 $s$、每個元素固定佔 $b$ bytes，則第 $i$ 個元素佔用的位元組區間為：

$$[a + b(i - s),\; a + b(i - s + 1) - 1]$$

- **1-based（$s = 1$，本書多數陣列）**：位址範圍為 $a + b(i - 1)$ 至 $a + bi - 1$。
- **0-based（$s = 0$，C 語言慣例）**：位址範圍簡化為 $a + bi$ 至 $a + b(i + 1) - 1$。

在 Section 2.2 的 **RAM 模型**下，存取任意記憶體位址花費相同時間，因此陣列隨機存取任一索引皆為 **$O(1)$**。

> **原文引用（PDF p.344）**
> "If the first element of an array has index s (for example, in an array with 1-origin indexing, s = 1), the array starts at memory address a, and each array element occupies b bytes, then the ith element occupies bytes a + b(i – s) through a + b(i – s + 1) – 1."

**那如果元素大小不固定怎麼辦？** 只要元素大小 $b$ 不是常數，上述線性公式就會失效。解法是在陣列中不直接存物件本體，而是**存指向各物件的指標**：因為所有指標佔用的位元組數相同，可先用 $O(1)$ 公式算到指標位址，再解參考（dereference）一次取得物件本體。

> **原文引用（PDF p.345）**
> "In such cases, the array elements are usually objects of varying sizes, and what actually appears in each array element is a pointer to the object. The number of bytes occupied by a pointer is typically the same, no matter what the pointer references, so that to access an object in an array, the above formulas give the address of the pointer to the object and then the pointer must be followed to access the object itself."

**要記住的觀點**：陣列 $O(1)$ 隨機存取的本質前提是「連續配置＋等寬元素 $b$」；碰到不等長物件時，靠「等寬指標陣列＋間接存取」保住常數時間定址。

---

## 重點 2：矩陣的四種儲存策略與區塊配置（10.1.2）

二維 $m \times n$ 矩陣 $M$ 實務上會攤平到一維陣列來存，核心維度有兩個：**排列順序**（Row-major 逐列 vs. Column-major 逐行）與**陣列數目**（Single-array 單一陣列 vs. Multiple-array 多陣列指標表），組合出 Fig. 10.1 的四種方案（PDF p.345–346）：

| 儲存方式 | $M[i, j]$ 索引公式（一般起始 $s$） | $s=1$（1-based） | $s=0$（0-based） | 特性與取捨 |
|---|---|---|---|---|
| **Single-array, Row-major** | $s + n(i - s) + (j - s)$ | $n(i - 1) + j$ | $ni + j$ | 單一連續陣列；現代機器效能通常較佳 |
| **Single-array, Column-major** | $s + m(j - s) + (i - s)$ | $i + m(j - 1)$ | $i + mj$ | 同上，逐行連續排列 |
| **Multiple-array, Row-major** | `A[i][j]`（`A` 長度 $m$ 指向各列陣列） | — | — | 較有彈性，支援各列長度不同的 **ragged arrays** |
| **Multiple-array, Column-major** | `A[j][i]`（`A` 長度 $n$ 指向各行陣列） | — | — | 同上，支援各行長度不同 |

書中以 $2 \times 3$ 矩陣（第一列 `1 2 3`、第二列 `4 5 6`，1-based）舉例：$M[2, 1]$ 在 single-array row-major 下位於索引 $3(2 - 1) + 1 = 4$，在 column-major 下則位於 $2 + 2(1 - 1) = 2$。

> **原文引用（PDF p.346）**
> "Single-array representations are typically more efficient on modern machines than multiple-array representations. But multiple-array representations can sometimes be more flexible, for example, allowing for “ragged arrays,” in which the rows in the row-major version may have different lengths, or symmetrically for the column-major version, where columns may have different lengths."

除了上述四種，書中也簡要提及**區塊表示法（block representation）**：把矩陣切塊，讓每個小區塊內部連續存放。例如把 $4 \times 4$ 矩陣切成四個 $2 \times 2$ 區塊時，單一陣列會按區塊順序存為 $\langle 1, 2, 5, 6, 3, 4, 7, 8, 9, 10, 13, 14, 11, 12, 15, 16 \rangle$（PDF p.346；Exercise 10.1-1 更進一步展示當 $m, n$ 為 2 的冪次時，可用二進位位元重組算出區塊陣列索引）。

**要記住的觀點**：單一連續陣列靠簡單的線性算術換取硬體效能；指標陣列（multiple-array）犧牲一次間接跳躍，換取不規則列長（ragged arrays）的彈性。

---

## 重點 3：Stack（堆疊）的陣列實作與 LIFO 邊界控制（10.1.3）

**Stack（堆疊）**與 **Queue（佇列）**都是特殊的動態集合——呼叫 `DELETE` 時不用指定要刪哪個元素，刪除目標由結構的政策預先決定（PDF p.347）：

> **原文引用（PDF p.347）**
> "Stacks and queues are dynamic sets in which the element removed from the set by the DELETE operation is prespecified. In a stack, the element deleted from the set is the one most recently inserted: the stack implements a last-in, first-out, or LIFO, policy. Similarly, in a queue, the element deleted is always the one that has been in the set for the longest time: the queue implements a first-in, first-out, or FIFO, policy."

用 1-based 陣列 `S[1 : n]` 實作最多容納 $n$ 個元素的堆疊，只需兩個屬性：
- **`S.size`**：陣列容量 $n$
- **`S.top`**：最新插入元素的索引（`S.top == 0` 表示空堆疊；有效元素區間為 `S[1 : S.top]`）

三個核心操作全部是 **$O(1)$**（PDF p.348）：

```text
STACK-EMPTY(S)                  PUSH(S, x)                      POP(S)
1 if S.top == 0                 1 if S.top == S.size            1 if STACK-EMPTY(S)
2     return TRUE               2     error "overflow"          2     error "underflow"
3 else return FALSE             3 else S.top = S.top + 1        3 else S.top = S.top - 1
                                4     S[S.top] = x              4     return S[S.top + 1]
```

實作細節（Fig. 10.2，PDF p.347）：`POP(S)` 只是把 `S.top` 減 1 並回傳原值，**被彈出的數值仍殘留在陣列記憶體格子裡**，只是已經落在 `S[1 : S.top]` 之外、不再屬於堆疊（與 Ch.6 `A.heap-size` 邏輯邊界概念如出一轍）。若對空堆疊 `POP` 會觸發 **underflow**，若 `S.top` 超過 `S.size` 則為 **overflow**。

**要記住的觀點**：陣列堆疊靠單一指標 `S.top` 劃分有效區與殘留區，不搬移、不清空記憶體，`PUSH`／`POP`／`STACK-EMPTY` 皆為嚴格 $O(1)$。

---

## 重點 4：Queue（佇列）的環狀陣列設計與為何最多存 $n-1$ 個元素（10.1.3）

用陣列 `Q[1 : n]` 實作 **FIFO 佇列**，若單純讓 `head` 和 `tail` 往右移，前面用過的空間會浪費。CLRS 採用**環狀繞回（wrap around）**：索引 `n` 的下一格直接繞回索引 `1`（PDF p.349–350）。

屬性定義（極易搞混 `Q.tail` 的語意）：
- **`Q.size`**：陣列長度 $n$
- **`Q.head`**：指向目前**隊首**（下一個要被 `DEQUEUE` 的元素）
- **`Q.tail`**：指向**下一個新元素將被插入的空位**（不是最後一個元素的位置！）
- 有效元素依環狀順序位於 `Q.head, Q.head + 1, ..., Q.tail - 1`，初始狀態 `Q.head = Q.tail = 1`。

> **原文引用（PDF p.349–350）**
> "The elements in the queue reside in locations Q.head, Q.head + 1, … , Q.tail – 1, where we “wrap around” in the sense that location 1 immediately follows location n in a circular order. When Q.head = Q.tail, the queue is empty. Initially, we have Q.head = Q.tail = 1. An attempt to dequeue an element from an empty queue causes the queue to underflow. When Q.head = Q.tail + 1 or both Q.head = 1 and Q.tail = Q.size, the queue is full, and an attempt to enqueue an element causes the queue to overflow."

**為什麼長度 $n$ 的陣列最多只能存 $n - 1$ 個元素？** 因為這個實作只靠 `Q.head` 和 `Q.tail` 判斷狀態（不額外存 `count`）：若允許塞滿 $n$ 個元素，滿佇列會變成 `Q.head == Q.tail`，與「空佇列」條件完全撞車！因此刻意保留 1 格空位，定義滿佇列為「`Q.tail` 再往前走一步就會撞上 `Q.head`」（即 `Q.head == Q.tail + 1`，或繞回邊界 `Q.head == 1 && Q.tail == Q.size`）。

書中偽代碼刻意省略 underflow／overflow 檢查（留作 Exercise 10.1-5），兩個操作皆為 **$O(1)$**（PDF p.350）：

```text
ENQUEUE(Q, x)                   DEQUEUE(Q)
1 Q[Q.tail] = x                 1 x = Q[Q.head]
2 if Q.tail == Q.size           2 if Q.head == Q.size
3     Q.tail = 1                3     Q.head = 1
4 else Q.tail = Q.tail + 1      4 else Q.head = Q.head + 1
                                5 return x
```

**要記住的觀點**：環狀陣列佇列若不另存元素個數，必須犧牲 1 格容量（最多存 $n-1$ 個），才能用 `head` 與 `tail` 的相對位置無歧義地區分「空」與「滿」。

---

## 重點 5：雙向鏈結串列結構、分類維度與陣列取捨（10.2）

**Linked List（鏈結串列，有時亦稱 search list）**同樣表達線性順序，但決定順序的不是連續索引，而是每個物件內的指標（PDF p.352）：

> **原文引用（PDF p.352）**
> "A linked list is a data structure in which the objects are arranged in a linear order. Unlike an array, however, in which the linear order is determined by the array indices, the order in a linked list is determined by a pointer in each object."

CLRS 用三個正交維度替鏈結串列分類（PDF p.353）：
1. **單向 vs. 雙向（singly vs. doubly linked）**：單向只有 `next`，雙向多了 `prev`。
2. **已排序 vs. 未排序（sorted vs. unsorted）**：排序串列的線性順序對應鍵值大小（head 為最小、tail 為最大）；未排序則順序任意。
3. **環狀 vs. 非環狀（circular vs. non-circular）**：環狀串列中 `head.prev` 指向 `tail`、`tail.next` 指向 `head`，形如一圈環。

Section 10.2 預設使用**未排序雙向鏈結串列（unsorted, doubly linked list）**：每個節點 `x` 有 `key`、`next`、`prev`（與其他 satellite data），串列本身維護 `L.head`（空串列時 `L.head = NIL`；表頭 `x.prev = NIL`、表尾 `x.next = NIL`）。

**陣列 vs. 雙向鏈結串列的核心取捨**（PDF p.355）：

| 操作 | 陣列（維持相對順序） | 未排序雙向鏈結串列（已知節點指標 `x`） |
|---|---|---|
| 表頭或任意位置插入／刪除 | $\Theta(n)$（需整段搬移元素） | **$O(1)$**（只改常數個指標） |
| 存取第 $k$ 個元素（隨機存取） | **$O(1)$** | $\Theta(k)$（需從頭逐一走訪） |
| 依鍵值 $k$ 搜尋 | $\Theta(n)$（未排序） | $\Theta(n)$ |

> **原文引用（PDF p.355）**
> "Insertion and deletion are faster operations on doubly linked lists than on arrays. If you want to insert a new first element into an array or delete the first element in an array, maintaining the relative order of all the existing elements, then each of the existing elements needs to be moved by one position. In the worst case, therefore, insertion and deletion take Θ(n) time in an array, compared with O(1) time for a doubly linked list."

**要記住的觀點**：陣列贏在 $O(1)$ 隨機定址，雙向鏈結串列贏在「拿到節點指標後」的 $O(1)$ 局部插入與刪除；這組根本權衡貫穿整個資料結構設計史。

---

## 重點 6：鏈結串列基本操作——`SEARCH`、`PREPEND`、`INSERT`、`DELETE`（10.2）

CLRS 4e 將雙向鏈結串列的插入操作明確拆成兩個獨立程序（PDF p.354–355，Fig. 10.4）：
- **`LIST-SEARCH(L, k)`**：從 `L.head` 線性掃描第一個鍵值為 `k` 的節點，找不到回傳 `NIL`，最壞 **$\Theta(n)$**。
- **`LIST-PREPEND(L, x)`**：把已設好鍵值的節點 `x` 插到串列最前端，時間 **$O(1)$**。
- **`LIST-INSERT(x, y)`**：給定串列中任意節點指標 `y`，把 `x` 直接「拼接（splice）」到 `y` 的正後方，時間 **$O(1)$**。注意它**完全不存取 `L` 物件**，所以參數列不需傳 `L`。
- **`LIST-DELETE(L, x)`**：給定節點指標 `x`，修改前後鄰居指標把 `x` 抽出，時間 **$O(1)$**；但若呼叫端只給鍵值 `k`，就得先呼叫 `LIST-SEARCH`，總時間退化為 **$\Theta(n)$**。

```text
LIST-SEARCH(L, k)               LIST-PREPEND(L, x)              LIST-INSERT(x, y)
1 x = L.head                    1 x.next = L.head               1 x.next = y.next
2 while x != NIL and x.key != k 2 x.prev = NIL                  2 x.prev = y
3     x = x.next                3 if L.head != NIL              3 if y.next != NIL
4 return x                      4     L.head.prev = x           4     y.next.prev = x
                                5 L.head = x                    5 y.next = x

LIST-DELETE(L, x)
1 if x.prev != NIL
2     x.prev.next = x.next
3 else L.head = x.next
4 if x.next != NIL
5     x.next.prev = x.prev
```

注意上述四支程序裡，`LIST-PREPEND`、`LIST-INSERT`、`LIST-DELETE` 全都必須寫 `if ... != NIL` 來處理「剛好碰上表頭、表尾或空串列」的邊界特例——這正是下一節引入哨兵的動機。另外，若改用**單向鏈結串列**，因為沒有 `prev` 指標，刪除給定節點 `x` 必須從頭找前驅節點，最壞時間會退化成 $\Theta(n)$（Exercise 10.2-1）。

**要記住的觀點**：區分「給指標刪（$O(1)$）」與「給鍵值刪（先找再刪 $\Theta(n)$）」；雙向指標正是讓已知指標的刪除做到 $O(1)$ 的代價。

---

## 重點 7：哨兵節點（Sentinel `L.nil`）——消除邊界分支與常數加速（10.2）

如果不用寫任何 `if` 邊界檢查，刪除一個節點其實只需要兩行：`x.prev.next = x.next` 與 `x.next.prev = x.prev`。要讓這兩行在表頭、表尾都合法，解法是引入**哨兵（sentinel）** `L.nil`（PDF p.356–358）：

> **原文引用（PDF p.356）**
> "A sentinel is a dummy object that allows us to simplify boundary conditions. In a linked list L, the sentinel is an object L.nil that represents NIL but has all the attributes of the other objects in the list. References to NIL are replaced by references to the sentinel L.nil."

把原本指向 `NIL` 的指標全改成指向 `L.nil`，普通的雙向鏈結串列立刻變身為**含哨兵的環狀雙向鏈結串列（circular, doubly linked list with a sentinel）**：
- `L.nil` 永遠夾在 head 與 tail 之間：`L.nil.next` 是 head、`L.nil.prev` 是 tail。
- **`L.head` 屬性直接廢除**（所有對 `L.head` 的存取改成 `L.nil.next`）。
- 空串列只剩哨兵本人，`L.nil.next = L.nil.prev = L.nil`。
- 切記：**除非要銷毀整條串列，否則絕不可對 `L.nil` 呼叫刪除**。

![含哨兵節點的環狀雙向鏈結串列](images/ch10-sentinel-list.png)

帶來三個立竿見影的好處（PDF p.356–358）：
1. **極簡無分支刪除 `LIST-DELETE'(x)`**：縮成 2 行，且連串列物件 `L` 都不用傳。
2. **統一插入 `LIST-INSERT'(x, y)`**：完全省去 `LIST-PREPEND`！想插表頭就令 `y = L.nil`，想插表尾就令 `y = L.nil.prev`，全走同一支 4 行無分支程序。
3. **搜尋常數因子加速 `LIST-SEARCH'(L, k)`**：原本 `while x != NIL and x.key != k` 每輪要做 **2 次比較**。改在搜尋前先把目標鍵值塞進哨兵 `L.nil.key = k`，保證迴圈一定會停，迴圈條件直接減半成 `while x.key != k`！離開迴圈後再檢查 `if x == L.nil` 判斷是真的找到還是撞上哨兵（若系統要求 `L.nil.key` 保持 `NIL`，可在判斷前還原）。

```text
LIST-DELETE'(x)         LIST-INSERT'(x, y)      LIST-SEARCH'(L, k)
1 x.prev.next = x.next  1 x.next = y.next       1 L.nil.key = k
2 x.next.prev = x.prev  2 x.prev = y            2 x = L.nil.next
                        3 y.next.prev = x       3 while x.key != k
                        4 y.next = x            4     x = x.next
                                                5 if x == L.nil
                                                6     return NIL
                                                7 else return x
```

CLRS 最後也給出非常務實的工程提醒——哨兵不能濫用：

> **原文引用（PDF p.358）**
> "Sentinels often simplify code and, as in searching a linked list, they might speed up code by a small constant factor, but they don’t typically improve the asymptotic running time. Use them judiciously. When there are many small lists, the extra storage used by their sentinels can represent significant wasted memory. In this book, we use sentinels only when they significantly simplify the code."

**要記住的觀點**：哨兵用「每條串列多花 1 個節點空間」換取「零邊界分支＋搜尋常數加速」，但它不改變漸近複雜度；當系統有大量短串列時，哨兵的記憶體浪費會很可觀。

---

## 重點 8：有根樹的指標表示法——二元樹與 Left-Child, Right-Sibling（10.3）

線性關係靠串列，階層關係就靠**有根樹（rooted trees）**（PDF p.359–361）。每個節點同樣是一個含 `key` 與數個指標屬性的物件：

1. **Binary Trees（二元樹，Fig. 10.6）**：
   - 每個節點有三個指標：**`x.p`**（父節點）、**`x.left`**（左子）、**`x.right`**（右子），整棵樹由 `T.root` 指向根節點。
   - 根節點滿足 `x.p = NIL`；空樹為 `T.root = NIL`；缺左／右子節點時對應指標為 `NIL`。
   - 延伸：若每個節點的子節點數有小常數上限 $k$，直接把 `left, right` 換成 `child1, child2, ..., childk` 即可。

2. **Rooted Trees with Unbounded Branching（無上限分支度有根樹，Fig. 10.7）**：
   - 一旦子節點個數沒有上界（或上界 $k$ 很大但大多數節點小孩很少），固定配 $k$ 個指標要嘛根本配不了，要嘛浪費大量記憶體。
   - 解法是極巧妙的 **Left-Child, Right-Sibling Representation（左子右兄弟表示法）**：每個節點只保留 `p` 與**兩個固定指標**：
     - **`x.left-child`**：指向 `x` 最左邊的子節點（若無子節點則為 `NIL`）。
     - **`x.right-sibling`**：指向緊鄰在 `x` 右側的兄弟節點（若 `x` 是最右子節點則為 `NIL`）。

> **原文引用（PDF p.360）**
> "Fortunately, there is a clever scheme to represent trees with arbitrary numbers of children. It has the advantage of using only O(n) space for any n-node rooted tree. The left-child, right-sibling representation appears in Figure 10.7."

![任意分支度有根樹的左子右兄弟表示法](images/ch10-lcrs-tree.png)

這個表示法本質上把「每個節點的所有子節點」串成一條單向鏈結串列，由 `x.left-child` 指向該串列的 head，再沿著 `right-sibling` 掃描即可在與子節點數成正比的時間內走訪全部小孩，同時保證任何 $n$ 節點有根樹都嚴格只用 **$O(n)$** 空間（每節點固定 3 個指標）。

**要記住的觀點**：Left-Child, Right-Sibling 用固定的 3 個指標就吃下任意分支度的多叉樹，確保空間永遠線性 $O(n)$，是在樹狀結構裡「把不定量子節點轉成鏈結串列」的經典設計。

---

## 重點 9：其他樹狀結構表示法與跨章節對照（10.3）

在 10.3 節結尾（PDF p.361–362），作者提醒讀者：**樹的記憶體表示法沒有唯一標準，必須依演算法「需要往哪個方向走訪」來裁剪指標**。書中點名兩個全書最具代表性的特化結構：

- **無指標陣列樹（Ch.6 Heap）**：因為 Heap 是幾乎完全二元樹，直接用單一陣列搭配 `heap-size` 屬性即可，連一個指標都不必存。
- **僅保留父指標的樹（Ch.19 Disjoint-Set Forests）**：併查集只需要從節點一路往上爬向樹根（`FIND-SET`），從不往下找小孩，因此節點只需要 `p` 指標、完全省掉所有子指標。

> **原文引用（PDF p.362）**
> "In Chapter 6, for example, we represented a heap, which is based on a complete binary tree, by a single array along with an attribute giving the index of the last node in the heap. The trees that appear in Chapter 19 are traversed only toward the root, and so only the parent pointers are present: there are no pointers to children. Many other schemes are possible. Which scheme is best depends on the application."

**要記住的觀點**：不要把「二元樹＝三個指標」當成鐵律——若樹形完全規律就改用陣列（Ch.6），若只需往上回溯就只留 `p` 指標（Ch.19），指標配置永遠服務於操作需求。

---

## 本章總結（原書收尾：Chapter Notes）

CLRS 第 10 章末的 *Chapter Notes*（PDF p.367）回顧了基礎資料結構的參考文獻與歷史源頭：

- **經典文獻**：Aho, Hopcroft & Ullman 與 Knuth（TAOCP）為基礎資料結構的經典總論；Goodrich & Tamassia、Main、Shaffer、Weiss 涵蓋實作與特定程式語言整合；Gonnet & Baeza-Yates 提供大量資料結構操作的實測效能數據。
- **堆疊與佇列的起源**：LIFO／FIFO 概念在數位電腦出現之前就存在於數學與紙本商業流程；Knuth 考據指出 **Alan Turing** 在 1947 年已將堆疊用於副程式連結（subroutine linkage）。
- **指標與樹的誕生**：指標最早似屬民間發明，見於早期磁鼓記憶體（drum memory）電腦；**Grace Hopper** 於 1951 年開發的 A-1 語言以二元樹表示代數公式；Knuth 則將「認識並推廣指標價值」歸功於 **Newell、Shaw 與 Simon** 在 1956 年開發的 **IPL-II** 語言，而其 1957 年的 **IPL-III** 已內建明確的堆疊操作。

> **原文引用（PDF p.367）**
> "Knuth [259] cites A. M. Turing for the development of stacks for subroutine linkage in 1947."

> **原文引用（PDF p.367）**
> "The A-1 language developed by G. M. Hopper in 1951 represented algebraic formulas as binary trees. Knuth credits the IPL-II language, developed in 1956 by A. Newell, J. C. Shaw, and H. A. Simon, for recognizing the importance and promoting the use of pointers. Their IPL-III language, developed in 1957, included explicit stack operations."

---

## 精選習題／思考題

- **Exercise 10.1-3 & 10.1-6**（PDF p.351）：在單一陣列 `A[1 : n]` 裡實作**兩個堆疊**（僅在兩者總數達 $n$ 才溢位，所有操作 $O(1)$），以及用陣列實作支援雙端插入／刪除的 **Deque（雙端佇列）**。
- **Exercise 10.1-7 & 10.1-8**（PDF p.351–352）：用兩個 Stack 實作 Queue、用兩個 Queue 實作 Stack，並分析操作時間複雜度（對應經典面試題，也是第 16 章攤還分析的絕佳暖身）。
- **Exercise ★ 10.2-6（XOR Doubly Linked List）**（PDF p.359）：每節點只存一個指標欄位 `x.np = x.next XOR x.prev` 來實作雙向鏈結串列，要求支援 `SEARCH`、`INSERT`、`DELETE` 與 **$O(1)$ 原地反轉**。
- **Exercise ★ 10.3-5**（PDF p.363）：在**不修改樹結構（連暫時修改都不行）**且只用 **$O(1)$ 額外空間**的前提下，寫出 $O(n)$ 非遞迴二元樹走訪（關鍵在於善用節點自帶的父指標 `p` 判斷剛從哪個方向回來）。
- **Problem 10-3（Searching a sorted compact list）**（PDF p.364–367）：用平行陣列 `key[1:n]`、`next[1:n]` 緊密存放已排序單向鏈結串列，透過隨機跳躍演算法 `COMPACT-LIST-SEARCH` 搭配分段分析 `COMPACT-LIST-SEARCH'`（推導 $O(t + n/t)$），證明搜尋期望時間可從 $O(n)$ 壓降到 **$O(\sqrt{n})$**。

---

## 我的整理：本章帶走的 5 句話

1. **陣列 $O(1)$ 存取靠等寬連續，遇到變長物件就加一層等寬指標**：矩陣的單一陣列換取硬體效能，指標陣列換取 ragged arrays 彈性。
2. **Stack 看一個 `top`，環狀 Queue 看 `head`/`tail` 並刻意空一格**：不用額外計數器時，長度 $n$ 的環狀佇列最多存 $n - 1$ 個元素，才能區分滿與空。
3. **陣列與雙向鏈結串列是互補對偶**：前者隨機存取 $O(1)$、中間增刪 $\Theta(n)$；後者給定指標增刪 $O(1)$、第 $k$ 項存取 $\Theta(k)$。
4. **哨兵 `L.nil` 用 1 個虛擬節點消滅全部邊界特例**：讓刪除變 2 行無分支、插入與表頭插入合一、搜尋每輪省一半比較；但大量短串列會浪費記憶體，需節制使用。
5. **樹的表示法依分支度與走訪方向決定**：二元樹用 `(p, left, right)`，任意多叉樹用 **Left-Child, Right-Sibling** 鎖死 $O(n)$ 空間，規律完全樹甚至免指標直接存陣列。

---

## 知識樹定位與對應

- **知識樹位置**：`Ch.2 Getting Started（RAM 模型）` + `Ch.6 Heapsort（陣列式完全二元樹）` → **本章 `Ch.10 Elementary Data Structures`** → `Ch.11 Hash Tables`（chaining 用鏈結串列）+ `Ch.12 Binary Search Trees` / `Ch.13 Red-Black Trees`（以 10.3 二元樹節點與哨兵 `T.nil` 為骨幹）+ `Ch.19 Disjoint Sets`（僅保留 `p` 指標的森林）+ `Ch.20 Graph Algorithms`（BFS 用 Queue、DFS 用 Stack、鄰接串列用 Linked List）
- **另一本書對應**：
  - [Thareja 第 3 章 Arrays](../thareja/ch03-arrays.md)
  - [Thareja 第 6 章 Linked Lists](../thareja/ch06-linked-lists.md)
  - [Thareja 第 7 章 Stacks](../thareja/ch07-stacks.md)
  - [Thareja 第 8 章 Queues](../thareja/ch08-queues.md)
  - [Thareja 第 9 章 Trees](../thareja/ch09-trees.md)
  - **關鍵差異**：Thareja 將這五個基礎結構分散在五個完整章節中，詳附完整 C 實作、記憶體配置圖與應用範例（如括號匹配、中序轉後序、多項式加法、Threaded Binary Tree）；CLRS 第 10 章則在短短 24 頁內高度濃縮抽象介面與結構取捨，特別強調**哨兵節點 `L.nil` 的常數加速技巧**、**矩陣區塊表示法**，以及**無上限分支度樹的 Left-Child, Right-Sibling 表示法**。
- **本專案實作對應**：
  - [03-array/README.md](../../03-array/README.md)（動態陣列實作與練習）
  - [05-linked-list/README.md](../../05-linked-list/README.md)（單向／雙向鏈結串列實作與題解）
  - [06-stack/README.md](../../06-stack/README.md)（堆疊實作與應用題解）
  - [07-queue/README.md](../../07-queue/README.md)（環狀佇列與雙端佇列實作）
  - [15-binary-tree/README.md](../../15-binary-tree/README.md)（二元樹結構與遍歷實作）
