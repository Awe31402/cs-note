# 第 6 章：Linked Lists（鏈結串列）

> 對應原書 p.162–218（PDF p.176–232，換算：`PDF 頁 = 書頁 + 14`）｜**完整版**

## 這章在幹嘛

這章系統性地建立**鏈結串列（Linked List）**家族的完整設計與操作，核心動機是解決陣列的兩大限制：**必須在宣告時固定上限大小**，以及**要求元素儲存在連續記憶體空間**。

整章由基礎到延伸，依序展開五種結構變體與兩個代表應用：

1. **基礎觀念與記憶體模型（6.1）**：定義節點、`START`、`NULL`、自我參照結構，對照陣列取捨，並說明系統如何用 `AVAIL` 與 **free pool** 管理配置與回收
2. **單向與環狀單向串列（6.2–6.3）**：掌握走訪、搜尋、頭／尾／指定節點前後的插入與刪除，以及 `OVERFLOW`／`UNDERFLOW` 檢查與尾端回環的走訪終止差異
3. **雙向與環狀雙向串列（6.4–6.5）**：加入 `PREV` 指標換取雙向走訪與「已知節點位址即可常數步驟刪插」的能力
4. **標頭與多重鏈結串列（6.6–6.7）**：介紹以 Header Node 統一開頭存取的變體，以及每節點多指標的 Multi-Linked List（多重排序與稀疏矩陣）
5. **經典應用（6.8）**：以鏈結串列儲存多項式並實作加減運算

---

## 重點 1：鏈結串列的定義、基本術語與非連續記憶體表示（6.1.1）

**Linked list（鏈結串列）** 是由一連串稱為 **node（節點）** 的資料元素構成的線性集合，同時也是實作 Stack、Queue 等其他資料結構的基礎積木。

- **節點結構**：每個節點分成資料欄位（`DATA`，可放基本型別、陣列或 `struct`）與指標欄位（`NEXT`，存放下一個節點的記憶體位址）
- **起點與終點**：以指標變數 `START` 記錄第一個節點的位址；若 `START = NULL` 代表空串列。尾節點的 `NEXT` 存特殊值 `NULL`（書中偽代碼與記憶體圖常以 `-1` 或 `X` 表示）
- **Self-referential data type（自我參照資料型別）**：因為節點結構內部包含指向同型別節點的指標（`struct node *next;`）

> **原文引用（p.163）**
> "A linked list can be perceived as a train or a sequence of nodes in which each node contains one or more data fields and a pointer to the next node."

> **原文引用（p.163）**
> "Since in a linked list, every node contains a pointer to another node which is of the same type, it is also called a self-referential data type."

在記憶體中，各節點**不需要佔據連續位址**，中間可以穿插其他程式的資料，甚至同塊記憶體可以同時並存多條互不干擾的鏈結串列（例如 Fig. 6.3 的 Biology 與 Computer Science 兩條學生串列），只要各自維護獨立的 `START` 指標（如 `START 1`、`START 2`），沿著 `NEXT` 欄位追蹤即可還原整條序列（如 Fig. 6.2 依位址 `1 → 4 → 7 → 8 → 10` 拼出 `"HELLO"`）。

**要記住的觀點**：鏈結串列把「邏輯上的相鄰」和「實體記憶體上的相鄰」解耦，改由每個節點內的 `NEXT` 位址串起線性順序。

---

## 重點 2：Linked Lists 與 Arrays 的取捨（6.1.2）

陣列與鏈結串列皆屬於線性資料集合，但底層儲存方式不同，帶來截然不同的取捨（p.162, p.164–165）：

| 比較面向 | Array（陣列） | Linked List（鏈結串列） |
|---|---|---|
| Memory Layout（記憶體配置） | 連續記憶體位置 | 非連續，可散落於任意可用空間 |
| Size Limit（容量上限） | 宣告時固定（如 `int marks[20]`） | 可動態增減任意數量元素 |
| Access Pattern（存取方式） | 支援 **random access**（隨機存取） | 僅支援 **sequential access**（循序存取） |
| Extra Space（額外空間） | 無指標開銷 | 每個節點需額外空間儲存指標位址 |
| Insertion / Deletion（插入／刪除） | 受限於連續配置 | 透過改接指標完成（不需搬移實體元素） |

> **原文引用（p.164）**
> "Both arrays and linked lists are a linear collection of data elements. But unlike an array, a linked list does not store its nodes in consecutive memory locations. Another point of difference between an array and a linked list is that a linked list does not allow random access of data. Nodes in a linked list can be accessed only in a sequential manner."

> **原書表述勘誤提醒**：原書於 p.162 與 p.164 寫「`But like an array, insertions and deletions can be done at any point in the list in a constant time.`」。精確而言，陣列在中間插刪因須搬移元素為 $O(n)$；鏈結串列則是在**已經定位到目標位置之後**，改接指標本身為 $O(1)$（若須從 `START` 循序走到目標位置，整體仍為 $O(n)$）。

**要記住的觀點**：鏈結串列用「多花指標空間＋放棄隨機存取」換取「動態擴充＋非連續配置＋免搬移的局部指標改接」。

---

## 重點 3：記憶體配置與回收——Free Pool、`AVAIL` 與 Garbage Collection（6.1.3）

當我們對鏈結串列新增或刪除節點時，系統底層透過 **free pool（閒置記憶體池）** 追蹤可用空間（p.165–167）：

- **Free Pool 與 `AVAIL`**：系統將所有空閒記憶體格本身也串成一條鏈結串列，並用指標變數 **`AVAIL`** 指向第一個可用的閒置位址（見重點 7 圖示左欄）。
- **配置新節點**：取出 `AVAIL` 所指空間作為 `NEW_NODE`，同時將 `AVAIL` 推進到下一個空閒格（`SET AVAIL = AVAIL -> NEXT`）；在 C 語言中則由 `malloc()`、`calloc()` 等函式代勞（p.169）。
- **回收與 Garbage Collection（垃圾回收）**：刪除節點或整條串列後，佔用的空間必須歸還 free pool 供其他程式重用。書中提到作業系統會在 CPU 閒置或記憶體不足時，掃描全部記憶體格、標記正在使用中的格子，並將未使用的格子位址收進 free pool，此過程稱為 **garbage collection**（p.166–167）。

> **原文引用（p.166）**
> "We have seen that every linked list has a pointer variable START which stores the address of the first node of the list. Likewise, for the free pool (which is a linked list of all free memory cells), we have a pointer variable AVAIL which stores the address of the first free space."

**要記住的觀點**：本章所有演算法開頭的 `IF AVAIL = NULL`（`OVERFLOW`）與 `AVAIL = AVAIL -> NEXT`，本質上就是把作業系統的閒置記憶體抽象成另一條 `AVAIL` 串列來操作。

---

## 重點 4：Singly Linked List——走訪、搜尋與四種插入（6.2.1–6.2.3）

**Singly linked list（單向鏈結串列）** 是最簡單的型態，每個節點只有一個 `NEXT` 指標，僅支援單方向走訪（p.167）。

> **原文引用（p.167）**
> "A singly linked list is the simplest type of linked list in which every node contains some data and a pointer to the next node of the same data type. By saying that the node contains a pointer to the next node, we mean that the node stores the address of the next node in sequence. A singly linked list allows traversal of data only in one way."

- **走訪與計數（6.2.1）**：令工作指標 `PTR = START`，在 `while PTR != NULL` 迴圈中處理 `PTR -> DATA`（或將 `COUNT` 加 1）並推進 `PTR = PTR -> NEXT`。
- **搜尋（6.2.2）**：沿串列比對 `PTR -> DATA == VAL`，命中就回傳節點位址 `POS = PTR`，走到 `NULL` 仍未找到則回傳 `POS = NULL`。
- **插入前必檢 `OVERFLOW`（6.2.3）**：

> **原文引用（p.168）**
> "Overflow is a condition that occurs when AVAIL = NULL or no free memory cell is present in the system. When this condition occurs, the program must give an appropriate message."

單向串列的插入分成四種情境（p.168–172）：

1. **插在開頭（Beginning）**：$O(1)$，`NEW_NODE->NEXT = START`，再令 `START = NEW_NODE`。
2. **插在尾端（End）**：新節點 `NEXT = NULL`，用 `PTR` 走到 `PTR->NEXT == NULL`，令 `PTR->NEXT = NEW_NODE`。
3. **插在指定值 `NUM` 之後（After）**：同時維護前驅與當前雙指標 `PREPTR`、`PTR`，迴圈條件為 `while PREPTR->DATA != NUM`，跳出時 `PREPTR` 停在目標節點、`PTR` 停在後繼節點，再把 `NEW_NODE` 夾在兩者中間。
4. **插在指定值 `NUM` 之前（Before）**：同樣用 `PREPTR`、`PTR`，但迴圈條件改為 `while PTR->DATA != NUM`，跳出時 `PTR` 停在目標節點、`PREPTR` 停在前一個節點。

核心雙指標插入骨架（整理自 Fig. 6.16 & 6.18，p.170–171）：

```text
PTR = START; PREPTR = PTR
// After NUM:  while PREPTR->DATA != NUM
// Before NUM: while PTR->DATA != NUM
while <condition>:
    PREPTR = PTR
    PTR = PTR->NEXT
PREPTR->NEXT = NEW_NODE
NEW_NODE->NEXT = PTR
```

**要記住的觀點**：單向串列沒有回頭路，凡是「插在指定節點前／後」或「刪尾／刪中間」，核心技巧都是用 **`PREPTR` 緊跟 `PTR` 一步之後**，才能順利改寫前驅節點的 `NEXT`。

---

## 重點 5：Singly Linked List——三種刪除與串列排序（6.2.4 & 例題 1）

執行任何刪除前，必須先檢查 **`UNDERFLOW`**（串列是否為空）；刪除時除改接指標外，必須實際釋放該節點記憶體歸還 free pool（p.172）。

> **原文引用（p.172）**
> "Underflow is a condition that occurs when we try to delete a node from a linked list that is empty. This happens when START = NULL or when there are no more nodes to delete."

單向串列的三種標準刪除情境（p.172–175）：

1. **刪除首節點**：暫存 `PTR = START`，推進 `START = START->NEXT`，接著 `FREE PTR`（$O(1)$）。
2. **刪除尾節點**：雙指標 `PREPTR`、`PTR` 推進至 `PTR->NEXT == NULL`（`PTR` 為尾、`PREPTR` 為倒數第二個），令 `PREPTR->NEXT = NULL` 後 `FREE PTR`。
3. **刪除指定值 `NUM` 之後的節點**：雙指標停在 `PREPTR->DATA == NUM`（此時 `PTR` 正是待刪的後繼節點），暫存 `TEMP = PTR`，改接 `PREPTR->NEXT = PTR->NEXT`，再 `FREE TEMP`。

在 Programming Example 1（p.175–180）中，作者另示範三個常見操作：`delete_node`（依值刪指定節點，命中頭節點直接委派 `delete_beg`）、`delete_list`（在 `while (ptr != NULL)` 中反覆呼叫 `delete_beg` 清空整條串列），以及 `sort_list`（以雙層指標 `ptr1`、`ptr2` 比較並**直接交換節點內的 `data` 值**，而不變動節點指標連結）。

**要記住的觀點**：單向串列刪除首節點只需 $O(1)$，但刪除尾節點必須走訪到倒數第二個節點（$O(n)$），因為單向結構無法從尾節點反查前驅。

---

## 重點 6：Circular Linked Lists（環狀單向鏈結串列，6.3）

**Circular linked list（環狀鏈結串列）** 讓最後一個節點的 `NEXT` 指向第一個節點 `START`，串列中**不存在任何 `NULL`**（p.180）。

> **原文引用（p.180）**
> "In a circular linked list, the last node contains a pointer to the first node of the list. We can have a circular singly linked list as well as a circular doubly linked list. While traversing a circular linked list, we can begin at any node and traverse the list in any direction, forward or backward, until we reach the same node where we started. Thus, a circular linked list has no beginning and no ending."

> **原文引用（p.180）**
> "The only downside of a circular linked list is the complexity of iteration. Note that there are no NULL values in the NEXT part of any of the nodes of list."

- **實務場景（p.180）**：廣泛用於作業系統的**任務維護（task maintenance）**；書中亦舉瀏覽器「上一頁／下一頁」歷史紀錄為例（透過 circular stack 或 circular queue 實作）。
- **走訪與終止條件**：不再檢查 `PTR != NULL`，改以 **`PTR->NEXT != START`** 判斷是否已達尾節點（顯示全串列時，跳出迴圈後記得再輸出最後一個節點 `PTR->DATA`，見 p.186）。
- **頭尾插刪的關鍵代價（6.3.1–6.3.2）**：在環狀單向串列中，**連「頭插」與「頭刪」都必須先跑迴圈找到尾節點**（`while PTR->NEXT != START`），因為尾節點的 `NEXT` 必須同步更新成新的 `START`！
  - **頭插**：找到尾節點 `PTR` → `NEW_NODE->NEXT = START` → `PTR->NEXT = NEW_NODE` → `START = NEW_NODE`。
  - **尾插**：找到尾節點 `PTR` → `NEW_NODE->NEXT = START` → `PTR->NEXT = NEW_NODE`（不改 `START`）。
  - **頭刪**：找到尾節點 `PTR` → `PTR->NEXT = START->NEXT` → `FREE START` → `START = PTR->NEXT`。
  - **尾刪**：雙指標 `PREPTR`、`PTR` 找到尾節點 → `PREPTR->NEXT = START` → `FREE PTR`。

**要記住的觀點**：只維護 `START` 指標的環狀單向串列，因為尾節點永遠緊咬著 `START`，導致頭插與頭刪反而比一般單向串列多了一次 $O(n)$ 找尾節點的走訪。

---

## 重點 7：Doubly Linked Lists（雙向鏈結串列，6.4）

**Doubly linked list（雙向／two-way 鏈結串列）** 在每個節點同時儲存 `PREV`、`DATA`、`NEXT` 三個欄位；首節點的 `PREV` 與尾節點的 `NEXT` 為 `NULL`（p.188）。

```c
struct node {
    struct node *prev;
    int data;
    struct node *next;
};
```

> **原文引用（p.188）**
> "Thus, we see that a doubly linked list calls for more space per node and more expensive basic operations. However, a doubly linked list provides the ease to manipulate the elements of the list as it maintains pointers to nodes in both the directions (forward and backward). The main advantage of using a doubly linked list is that it makes searching twice as efficient."

雙向串列最核心的結構優勢在於**刪除與插入不再需要額外維護 `PREPTR`**：

> **原文引用（p.194）**
> "Hence, we see that we can insert or delete a node in a constant number of operations given only that node’s address. Note that this is not possible in the case of a singly linked list which requires the previous node’s address also to perform the same operation."

- **四種插入（6.4.1）**：頭插需同步設定 `START->PREV = NEW_NODE`；尾插走到尾端後互接 `PTR->NEXT` 與 `NEW_NODE->PREV`；在 `PTR` 之後／之前插入都只需單一指標 `PTR` 定位，再更新 4 條指標。
- **四種刪除（6.4.2）**：
  - 刪首節點：`START = START->NEXT; START->PREV = NULL; FREE PTR`。
  - 刪尾節點：單指標 `PTR` 走到尾端，直接 `PTR->PREV->NEXT = NULL; FREE PTR`。
  - 刪 `PTR` 之後節點：`TEMP = PTR->NEXT; PTR->NEXT = TEMP->NEXT; TEMP->NEXT->PREV = PTR; FREE TEMP`。
  - 刪 `PTR` 之前節點：`TEMP = PTR->PREV; TEMP->PREV->NEXT = PTR; PTR->PREV = TEMP->PREV; FREE TEMP`（若 `TEMP == START` 則走刪首節點特例，見 p.198）。

![非連續記憶體配置與雙向串列安全重接順序](images/ch06-memory-and-pointer-ops.png)

> **原書偽代碼勘誤提醒**：Fig. 6.43（p.190，Insert After）的 Step 10–11 寫為 `SET PTR->NEXT = NEW_NODE` 後才寫 `SET PTR->NEXT->PREV = NEW_NODE`；Fig. 6.45（p.191，Insert Before）的 Step 10–11 也有相同對調。若照此順序，覆寫 `PTR->NEXT` 後再取 `PTR->NEXT->PREV` 會變成改到 `NEW_NODE` 自己！正確順序應如上圖右欄及原書 Programming Example 3（p.197）所示：**務必先接完新節點與原相鄰節點的回指，最後才覆寫 `PTR->NEXT`（或 `PTR->PREV`）**。

**要記住的觀點**：雙向串列用每節點多 1 個 `PREV` 指標，消除了對 `PREPTR` 的依賴，讓「已知節點位址的局部刪除與前／後插入」都降為常數次指標改接。

---

## 重點 8：Circular Doubly Linked Lists（環狀雙向鏈結串列，6.5）

**Circular doubly linked list（環狀雙向鏈結串列）** 結合了雙向與環狀特性，整條串列完全沒有 `NULL`（p.199）：

> **原文引用（p.199）**
> "The circular doubly linked list does not contain NULL in the previous field of the first node and the next field of the last node. Rather, the next field of the last node stores the address of the first node of the list, i.e., START. Similarly, the previous field of the first field stores the address of the last node."

在頭／尾插入與刪除時（6.5.1–6.5.2，p.200–203），必須成對維護首尾兩端的閉環指標：

- **頭插**：新節點夾在尾節點 `PTR` 與原 `START` 之間（更新 `PTR->NEXT`、`NEW_NODE->PREV`、`NEW_NODE->NEXT`、`START->PREV` 四條指標），最後令 `START = NEW_NODE`。
- **尾插**：同上四條指標更新，但不移動 `START`。
- **頭刪**：令尾節點 `PTR->NEXT = START->NEXT`、第二節點 `START->NEXT->PREV = PTR`，釋放原 `START` 後更新 `START = PTR->NEXT`。
- **尾刪**：令倒數第二節點 `PTR->PREV->NEXT = START`、`START->PREV = PTR->PREV`，再 `FREE PTR`。

（附註：原書 Fig. 6.58 / 6.60 / 6.62 / 6.64 為了與 6.3 節一致，仍以 `while PTR->NEXT != START` 走訪尋找尾節點；實際上因環狀雙向串列已保證 `START->PREV` 就是尾節點，直接取 `PTR = START->PREV` 即可在 $O(1)$ 完成上述四項操作。）

**要記住的觀點**：環狀雙向串列消滅了所有 `NULL` 邊界，只要成對維護 `last->NEXT` 與 `START->PREV`，首尾結構就完全對稱。

---

## 重點 9：Header Linked Lists（標頭鏈結串列，6.6）與五大結構總覽

**Header linked list（標頭鏈結串列）** 在串列最前端放置一個專門的 **header node（標頭節點）**，`START` 永遠指向標頭節點而非第一個資料節點（p.207）。

> **原文引用（p.207）**
> "A header linked list is a special type of linked list which contains a header node at the beginning of the list. So, in a header linked list, START will not point to the first node of the list but START will contain the address of the header node."

書中區分兩種變體（並提及皆可擴充為雙向版本，p.207–208）：
1. **Grounded header linked list（接地標頭串列）**：最後一個節點的 `NEXT` 存 `NULL`。
2. **Circular header linked list（環狀標頭串列）**：最後一個節點的 `NEXT` 回指 `START`（即標頭節點），因此標頭節點本身就標記了串列結尾，走訪條件非常乾淨：

```text
PTR = START->NEXT
while PTR != START:
    Apply PROCESS to PTR->DATA
    PTR = PTR->NEXT
```

所有基本演算法（走訪、插入、刪除，Fig. 6.68–6.70）與前述串列幾乎完全相同，唯一差異就是**取得第一個資料節點必須寫成 `FIRST_NODE = START -> NEXT`**，而非直接使用 `START`。

![鏈結串列五大結構與指標拓撲比較](images/ch06-linked-list-variants.png)

| 串列類型 | 節點指標欄位 | 邊界 `NULL` 位置 | 走訪起點與終止條件 |
|---|---|---|---|
| Singly（6.2） | `NEXT` | 尾節點 `NEXT` | `START`；`PTR != NULL` |
| Circular（6.3） | `NEXT` | 無 | `START`；`PTR->NEXT != START` |
| Doubly（6.4） | `PREV`, `NEXT` | 首 `PREV`、尾 `NEXT` | `START`；`PTR != NULL` |
| Circular Doubly（6.5） | `PREV`, `NEXT` | 無 | `START`；`PTR->NEXT != START` |
| Grounded / Circular Header（6.6） | `NEXT`（或雙向） | Grounded 尾 `NEXT` / Circular 無 | `START->NEXT`；`PTR != NULL` 或 `PTR != START` |

**要記住的觀點**：引入 Header Node 讓 `START` 固定不變、資料節點一律從 `START->NEXT` 開始，搭配環狀設計可讓走訪終止條件簡化為 `PTR != START`。

---

## 重點 10：Multi-Linked Lists（多重鏈結串列，6.7）

**Multi-linked list（多重鏈結串列）** 把「每個節點的指標數」推廣到任意 $n$ 個（p.210）。

> **原文引用（p.210）**
> "In a multi-linked list, each node can have n number of pointers to other nodes. A doubly linked list is a special case of multi-linked lists. However, unlike doubly linked lists, nodes in a multi-linked list may or may not have inverses for each pointer."

書中明確指出 Multi-Linked List 與 Doubly Linked List 的**兩大差異**（p.210）：
1. **指標數不限 2 個**：雙向串列固定只有 `prev`、`next` 兩個指標；多重鏈結串列每個節點可有任意多個指標。
2. **指標不必互為逆向（inverse）**：雙向串列中每個 `next` 必有對應的 `prev`；多重鏈結串列的各指標可代表彼此獨立的順序關係（若也要為兩組順序各加逆指標，則每節點需 4 個指標）。

> **原文引用（p.210）**
> "Multi-linked lists are generally used to organize multiple orders of one set of elements."

書中給出兩個經典實例（p.210–211）：
- **同組資料的多重排序（Fig. 6.71）**：全班學生只存一份節點，透過兩組獨立指標，同時維持「依姓名按字母排序」與「依分數由高到低排序」。
- **Sparse Matrix（稀疏矩陣，Fig. 6.72–6.73）**：工程應用中絕大多數元素為 0 的矩陣若用一般二維陣列會浪費大量空間；改為只替非零值建節點，每節點含四欄位——`Co-ordinate (row, col)`、`Data value`、`Next in column`、`Next in row`，同時串入所屬列串列與欄串列。當某個非零項被改為 0 時，必須刪除該節點（p.211）。

**要記住的觀點**：多重鏈結串列讓**同一份節點資料同時存在於多條邏輯串列中**，既省去複製資料的空間，也特別適合表示稀疏矩陣與多鍵索引。

---

## 重點 11：經典應用——多項式表示法與加減運算（6.8）

鏈結串列非常適合表示**多項式（Polynomial）**，因為不同多項式的項數與最高次方各異，不需要浪費陣列空間存放係數為 0 的項（p.211–215）。

> **原文引用（p.211）**
> "Linked lists can be used to represent polynomials and the different operations that can be performed on them."

- **節點表示（Fig. 6.74）**：例如 $6x^3 + 9x^2 + 7x + 1$，每一項都存成一個節點，紀錄該項的 **coefficient（係數）**、**power（次方）** 與 `next` 指標。
- **多項式加減核心邏輯（Programming Example 6，p.212–215）**：兩條多項式串列依降冪排列，以雙指標 `ptr1`、`ptr2` 同步前進比較次方（本質是已排序串列的合併）：

```text
while ptr1 != NULL and ptr2 != NULL:
    if power(ptr1) == power(ptr2):
        append(result, coeff(ptr1) ± coeff(ptr2), power(ptr1))
        advance both ptr1 and ptr2
    else if power(ptr1) > power(ptr2):
        append(result, coeff(ptr1), power(ptr1))
        advance ptr1
    else:
        append(result, ±coeff(ptr2), power(ptr2))
        advance ptr2
// 將尚未走完的那條串列剩餘項直接接到 result 尾端
```

> **原書程式碼勘誤提醒**：Programming Example 6（p.212–215）的 `struct node` 欄位命名與數學習慣顛倒（用 `num` 存係數、用 `coeff` 存次方），且 `sub_poly()`（p.214–215）誤用 `do...while(ptr1 != NULL || ptr2 != NULL)`（其中一邊先到 `NULL` 會解參照空指標），且在 `ptr1->coeff < ptr2->coeff` 分支未將第二多項式係數取負號。閱讀時以合併次方的演算法思維為主即可。

**要記住的觀點**：用鏈結串列存多項式把「稀疏次方」壓縮成只存有效項，加減運算直接化約為雙指標同步合併兩條有序串列。

---

## 本章總結（原書收尾）

本書第 6 章末的 *Points to Remember*（p.216）提煉出本章核心記憶點：
1. 鏈結串列以節點間的指標連結表達線性順序，並作為 Stack、Queue 等結構的底層實作基礎。
2. 插入前必查 **`OVERFLOW`**（系統無閒置格），刪除前必查 **`UNDERFLOW`**（串列為空），刪除後必須釋放記憶體歸還 free pool。
3. **Circular linked list** 尾接頭、無起點與終點；**Doubly linked list** 以額外空間與操作成本換取雙向走訪與較易操作；**Circular doubly linked list** 完全不含 `NULL`。
4. **Header linked list** 讓 `START` 改指開頭的 header node；**Multi-linked list** 允許每節點帶 $n$ 個指標以組織同一資料集的多種順序。

> **原文引用（p.216）**
> "A linked list is a linear collection of data elements called as nodes in which linear representation is given by links from one node to another."

---

## 精選習題／思考題

- **Review Question 1 & 2**（p.216）：比較 linked list 與 linear array 的差異與適用時機；說明為何 doubly linked list 比 singly linked list 更有用。
- **Review Question 4 & 5**（p.216）：說明 header linked list 中 header node 的用途；寫出二元多項式 $7x^3y^2 - 8x^2y + 3xy + 11x - 4$ 的鏈結表示法。
- **Programming Exercise 9**（p.217）：撰寫程式合併兩條已排序的鏈結串列，使結果串列仍保持排序。（對照 6.8 多項式合併的雙指標技巧）
- **Programming Exercise 15 & 33**（p.217）：分別以「遞迴」以及「僅改接指標、不交換資料」的方式反轉單向鏈結串列。
- **Programming Exercise 34**（p.217）：在**單趟走訪（single pass）**內印出鏈結串列倒數第 $n$ 個節點。
- **Fill in the Blanks 4–10**（p.218）：逐一數清在單向、環狀、雙向、環狀雙向串列進行頭／中／尾插入或刪除時，各需要修改幾條指標（檢驗指標重接是否真正熟練的絕佳自測）。

---

## 我的整理：本章帶走的 4 句話

1. **鏈結串列是用指標換彈性的線性結構**：放棄陣列的 $O(1)$ 隨機存取、付出每節點額外指標空間，換取非連續配置、無固定容量上限，以及定位後 $O(1)$ 改接指標的能力。
2. **單向靠 `PREPTR` 補前驅，雙向靠 `PREV` 免回頭**：單向串列在指定位置前後插刪或刪尾都離不開前後雙指標；雙向串列多花一條 `PREV` 指標，換來「已知單一節點位址即可常數時間刪插」，但改接四條指標時務必先接新節點與原後繼回指，最後才覆寫原指標。
3. **環狀與 Header Node 都是邊界工程**：環狀串列消滅 `NULL`（但也改變迴圈終止條件）；Header Node 讓 `START` 永不變動，兩者結合就是實務中最簡潔的環狀雙向哨兵串列基礎。
4. **節點不只限於一條線**：把每節點推廣成多組獨立指標（Multi-Linked List），就能在同一份實體資料上同時維護多組排序或壓縮儲存稀疏矩陣。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.3 Arrays](ch03-arrays.md)（連續線性結構對照） + [Ch.5 Structures and Unions](ch05-structures-and-unions.md)（自我參照 `struct`） → **本章 `Ch.6 Linked Lists`** → [Ch.7 Stacks](ch07-stacks.md) + [Ch.8 Queues](ch08-queues.md) + [Ch.9 Trees](ch09-trees.md) + [Ch.13 Graphs](ch13-graphs.md)（鄰接串列） + [Ch.15 Hashing and Collision](ch15-hashing-and-collision.md)（鏈結法處理碰撞）
- **另一本書對應**：[CLRS 第 10 章 Elementary Data Structures](../clrs/ch10-elementary-data-structures.md)（10.2 Linked lists）
  - **關鍵差異**：Thareja 逐一拆解五種鏈結串列（單向、環狀、雙向、環狀雙向、Header）與 Multi-Linked List／多項式完整 C 程式；CLRS 10.2 精煉許多，直接以**雙向串列**為主軸，並著重介紹**環狀雙向哨兵節點（sentinel `L.nil`）**如何消除所有邊界條件，以及在不支援動態配置時如何用陣列模擬物件與自由串列（free list）。
- **本專案實作對應**：[05-linked-list/README.md](../../05-linked-list/README.md)（完整 C 實作單向串列與「雙向環狀串列 + 哨兵節點」，含指標的指標技巧、迴圈反轉、隨機對拍測試與 5 題經典 LeetCode 題解；Multi-Linked List 與多項式運算本專案未獨立實作）
