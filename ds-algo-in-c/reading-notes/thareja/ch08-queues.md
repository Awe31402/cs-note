# 第 8 章：Queues（佇列）

> 對應原書 p.253–278（PDF p.267–292，換算：`PDF 頁 = 書頁 + 14`）｜**完整版**

## 這章在幹嘛

這章介紹電腦系統中無所不在的**先進先出（FIFO）**線性資料結構——**Queue（佇列）**，目標是回答：**如何以陣列或鏈結串列實作 FIFO 操作，並針對「空間浪費、雙端進出、優先排程、多佇列共用陣列」等工程需求延伸出對應變體？**

整章的骨架分成四個層次：

1. **基本概念與線性實作（8.1–8.3）**：建立 FIFO 語意，對比固定容量線性陣列與動態鏈結串列兩種底層實作
2. **四種佇列變體（8.4）**：依序展開 **Circular Queue（環狀佇列）**、**Deque（雙端佇列）**、**Priority Queue（優先佇列）** 與 **Multiple Queues（多重佇列）**
3. **實務應用與經典問題（8.5）**：列舉共享資源排程、I/O 緩衝區、中斷處理等系統場景，並以環狀串列解 **Josephus Problem（約瑟夫問題）**

---

## 重點 1：Queue 的定義與 FIFO 核心概念（8.1）

**Queue（佇列）** 是一種**先進先出（FIFO, First-In, First-Out）**的資料結構：最早加入的元素必定最先被移除。原書用五個生活場景建立直覺（p.253）：手扶梯上的人、公車排隊隊伍、戲院售票口排隊、行李輸送帶、收費橋上的車陣。

> **原文引用（p.253）**
> "A queue is a FIFO (First-In, First-Out) data structure in which the element that is inserted first is the first one to be taken out. The elements in a queue are added at one end called the REAR and removed from the other end called the FRONT."

書中特別點出兩個標準操作術語（p.256）：
- **`enqueue`**：將元素插入佇列尾端（`REAR`）
- **`dequeue`**：將元素從佇列前端（`FRONT`）刪除並取出
- **`peek`**：檢視 `FRONT` 位置的元素值但不移除（p.255、p.257）

> **原文引用（p.256）**
> "The process of inserting an element in the queue is called enqueue, and the process of deleting an element from the queue is called dequeue."

**要記住的觀點**：Queue 把所有增刪動作嚴格鎖定在兩個端點——尾端進（`REAR`）、前端出（`FRONT`），確保到達順序即處理順序。

---

## 重點 2：線性陣列表示法與基本操作（8.2）

最直覺的做法是用線性陣列 `QUEUE[MAX]` 搭配兩個索引變數 **`FRONT`** 與 **`REAR`**，初始值皆設為 `-1` 代表空佇列（p.254）。

> **原文引用（p.254）**
> "Queues can be easily represented using linear arrays. As stated earlier, every queue has front and rear variables that point to the position from where deletions and insertions can be done, respectively."

兩個核心操作都必須先檢查邊界條件（整理自 Fig. 8.4 與 Fig. 8.5，p.254）：

```text
// Insert / Enqueue (Fig. 8.4)
if REAR == MAX - 1:
    write "OVERFLOW"; return
if FRONT == -1 and REAR == -1:
    FRONT = REAR = 0
else:
    REAR = REAR + 1
QUEUE[REAR] = NUM

// Delete / Dequeue (Fig. 8.5 + Program 1 重置邏輯)
if FRONT == -1 or FRONT > REAR:
    write "UNDERFLOW"; return
VAL = QUEUE[FRONT]
FRONT = FRONT + 1
if FRONT > REAR:          // 刪掉最後一個元素後重置回空狀態（p.256）
    FRONT = REAR = -1
```

- **溢位（Overflow）**：`REAR == MAX - 1`（0-based 陣列已寫到最後一格）
- **下溢（Underflow）**：`FRONT == -1` 或 `FRONT > REAR`

> **原書勘誤備註**：Programming Example 1（p.255）的 `insert()` 在 `if(rear == MAX-1) printf("\n OVERFLOW");` 後未加 `return`（也不在 `else` 保護下），導致溢位後仍執行 `queue[rear] = num;` 覆寫最後一格；另 p.254 頂端有 `##include <stdio.h>` 筆誤。正確流程應以 Fig. 8.4 的 `Goto step 4` 為準。

**要記住的觀點**：線性陣列版實作最簡單、操作皆為 $O(1)$，但 `FRONT` 與 `REAR` 只進不退，會埋下假性溢位的隱患。

---

## 重點 3：鏈結串列表示法——Linked Queue（8.3）

線性陣列的根本限制是**必須預先宣告固定大小**：配置過大造成記憶體閒置（例如開 50 格只用 20–25 格），配置過小又得頻繁重新配置並搬移資料。書中給出明確的選型準則（p.256–257）：

> **原文引用（p.257）**
> "In case the queue is a very small one or its maximum size is known in advance, then the array implementation of the queue gives an efficient implementation. But if the array size cannot be determined in advance, the other alternative, i.e., the linked representation is used."
> "The storage requirement of linked representation of a queue with n elements is O(n) and the typical time requirement for operations is O(1)."

**Linked Queue（鏈結佇列）** 每個節點包含 `data` 與 `next` 兩個欄位，以兩個指標 `FRONT`（即鏈結串列的 `START`）與 `REAR` 分別指向首節點與尾節點；空佇列時 `FRONT = REAR = NULL`（p.257）。

核心演算法骨架（整理自 Fig. 8.9 與 Fig. 8.12，p.257–258）：

```text
// Linked Queue Insert (Fig. 8.9)
PTR = allocate_node(); PTR->DATA = VAL; PTR->NEXT = NULL
if FRONT == NULL:
    FRONT = REAR = PTR
else:
    REAR->NEXT = PTR
    REAR = PTR

// Linked Queue Delete (Fig. 8.12)
if FRONT == NULL:
    write "Underflow"; return
PTR = FRONT
FRONT = FRONT->NEXT
free(PTR)
```

因為同時維護了 `REAR` 指標，尾端插入無須走訪整條串列，插入與刪除皆維持 **$O(1)$**。

> **原書勘誤備註**：(1) Fig. 8.12（p.258）與 Program 2（p.260）在刪除最後一個節點後，`FRONT` 會變為 `NULL`，但未同步將 `REAR` 重設為 `NULL`（留下懸置指標）；(2) Program 2（p.258）宣告全域指標 `struct queue *q;` 後直接呼叫 `create_queue(q)` 而未先 `malloc(sizeof(struct queue))`。

**要記住的觀點**：容量無法預估時改用 Linked Queue；靠「首尾雙指標（`FRONT` + `REAR`）」在不犧牲 $O(1)$ 操作速度的前提下換取動態空間。

---

## 重點 4：環狀佇列（Circular Queue）——解決假性溢位（8.4.1）

線性陣列佇列有一個致命缺陷：當元素一路塞滿到 `REAR = MAX - 1` 後，即使從前端連續刪除數個元素（例如 `FRONT = 2, REAR = 9`，索引 `0` 與 `1` 明明是空的），只要再嘗試插入，`REAR == MAX - 1` 依然成立，系統仍會誤報 **OVERFLOW**（p.260–261）。

> **原文引用（p.261）**
> "Even though there is space available, the overflow condition still exists because the condition rear = MAX – 1 still holds true. This is a major drawback of a linear queue."
> "The second option is to use a circular queue. In the circular queue, the first index comes right after the last index."

原書指出兩種解法（p.261）：
1. **每次刪除後把所有元素往左搬移**：佇列大時非常耗時（$O(n)$），不實用。
2. **Circular Queue（環狀佇列）**：概念上把陣列尾端 `MAX - 1` 直接接回索引 `0`，讓釋放出來的前端空間可以被重複利用。

![線性佇列假性溢位與環狀佇列繞回機制](images/ch08-linear-vs-circular-queue.png)

環狀佇列把插入與刪除都拆成清晰的條件分支（整理自 Fig. 8.19 與 Fig. 8.23，p.261–262）：

```text
// Circular Queue Insert (Fig. 8.19)
if FRONT == 0 and REAR == MAX - 1:        // 見下方勘誤：亦須檢查 FRONT == REAR + 1
    write "OVERFLOW"; return
if FRONT == -1 and REAR == -1:            // 空佇列
    FRONT = REAR = 0
else if REAR == MAX - 1 and FRONT != 0:   // 尾端已滿但前端有空位 → 繞回 0
    REAR = 0
else:
    REAR = REAR + 1
QUEUE[REAR] = VAL

// Circular Queue Delete (Fig. 8.23)
if FRONT == -1:
    write "UNDERFLOW"; return
VAL = QUEUE[FRONT]
if FRONT == REAR:                         // 原本僅剩最後一個元素 → 重置為空
    FRONT = REAR = -1
else if FRONT == MAX - 1:                 // 前端到達尾端 → 繞回 0
    FRONT = 0
else:
    FRONT = FRONT + 1
```

> **原書勘誤備註**：8.4.1（Fig. 8.19 與 Program 3，p.261–263）只寫了 `FRONT == 0 && REAR == MAX - 1` 作為滿溢判斷，**遺漏了繞回後被追平的情況 `FRONT == REAR + 1`**（但作者在下一節 8.4.2 的 Deque 程式碼 p.266 有正確補上 `|| (left == right + 1)`）。此外，p.264 `display()` 用 `if (front < rear)` 而非 `<=`，在僅有 1 個元素時會誤走 `else` 分支重複列印。

**要記住的觀點**：環狀佇列用「尾端繞回 `0`」徹底消滅線性陣列的假性溢位，不必搬移元素即可把陣列空間 100% 循環重用。

---

## 重點 5：雙端佇列（Deque）與兩種受限變體（8.4.2）

**Deque（Double-Ended Queue，發音同 "deck" 或 "dequeue"）** 又稱 **head-tail linked list**，允許從前端（head）或尾端（tail）任一側進行插入與刪除，但**嚴格禁止從中間新增或刪除元素**（p.264）。

> **原文引用（p.264）**
> "A deque (pronounced as 'deck' or 'dequeue') is a list in which the elements can be inserted or deleted at either end. It is also known as a head-tail linked list because elements can be added to or removed from either the front (head) or the back (tail) end."
> "In the computer's memory, a deque is implemented using either a circular array or a circular doubly linked list."

在環狀陣列實作中，Deque 維護 **`LEFT`** 與 **`RIGHT`** 兩個指標，從 `LEFT` 延伸到 `RIGHT`，且 `Deque[N - 1]` 之後繞回 `Deque[0]`（p.264）。原書將 Deque 細分為兩種受限變體（p.264）：

1. **Input-restricted deque（輸入受限雙端佇列）**：只能從**單一端點插入**，但**兩端皆可刪除**。
2. **Output-restricted deque（輸出受限雙端佇列）**：只能從**單一端點刪除**，但**兩端皆可插入**。

Program 4（p.266–267）給出環狀陣列 Deque 四個端點操作的對稱邏輯：
- **滿佇列條件**：`(left == 0 && right == MAX - 1) || (left == right + 1)`
- **空佇列條件**：`left == -1`（刪除最後一個元素即 `left == right` 時，重置 `left = right = -1`）
- **四端移動與繞回**：
  - `insert_right`：`right == MAX - 1 ? 0 : right + 1`
  - `insert_left`：`left == 0 ? MAX - 1 : left - 1`
  - `delete_left`：`left == MAX - 1 ? 0 : left + 1`
  - `delete_right`：`right == 0 ? MAX - 1 : right - 1`

**要記住的觀點**：Deque 是把 Stack 與 Queue 統一的通用線性端點容器；只要限制其中一端的插入或刪除，就退化成對應的受限變體。

---

## 重點 6：優先佇列（Priority Queue）的定義與實作取捨（8.4.3）

**Priority Queue（優先佇列）** 打破純 FIFO 限制，為每個元素賦予一個**優先權（priority）**，由優先權決定處理次序，並遵守兩條核心規則（p.268）：
1. **高優先權元素先於低優先權元素被處理**。
2. **相同優先權的元素依先進先出（FCFS, First-Come-First-Served）處理**。

> **原文引用（p.268）**
> "A priority queue is a data structure in which each element is assigned a priority. The priority of the element will be used to determine the order in which the elements will be processed."

原書舉作業系統排程（OS process scheduling）說明優先權來源（p.268–269）：可以依所需 CPU 時間決定（例如三個程序分別需 5 ns、4 ns、7 ns，則 4 ns 者最先執行），也可以依任務重要性決定（例如「線上訂購」優先於「列印庫存明細」）。

對於最基礎的線性實作，書中精準點出「插入 vs. 刪除」的經典時間取捨（p.269）：

> **原文引用（p.269）**
> "While a sorted list takes O(n) time to insert an element in the list, it takes only O(1) time to delete an element. On the contrary, an unsorted list will take O(1) time to insert an element and O(n) time to delete an element from the list."
> "Practically, both these techniques are inefficient and usually a blend of these two approaches is adopted that takes roughly O(log n) time or less."

這句話也直接為後續第 12 章的 Heap（堆積）埋下伏筆。

**要記住的觀點**：純排序串列把成本押在插入 $O(n)$、純未排序串列把成本押在刪除 $O(n)$；實務上需要折衷結構把兩者都壓到約 $O(\log n)$。

---

## 重點 7：優先佇列的兩種記憶體表示法——排序鏈結串列 vs. 二維陣列（8.4.3）

本章在進入樹與堆積之前，先展示兩種直觀的記憶體表示法（p.269–272）：

### 1. 排序鏈結串列表示法（Sorted Linked List）
每個節點有**三個欄位**：`data`、`priority`、`next`。原書約定**優先權數字越小代表優先權越高**（p.269）：

> **原文引用（p.269）**
> "Lower priority number means higher priority. For example, if there are two elements A and B, where A has a priority number 1 and B has a priority number 5, then A will be processed before B as it has higher priority than B."

- **插入（$O(n)$）**：從頭走訪直到遇到第一個優先權更低（數字嚴格更大）的節點並插在其前方；若遇到**相同優先權**的節點，必須插在它們**之後**以維持 FCFS。對應 Program 5（p.271）的關鍵條件是 `<=` 而非 `<`：

```c
if (start == NULL || pri < start->priority) {
    ptr->next = start;
    start = ptr;
} else {
    p = start;
    while (p->next != NULL && p->next->priority <= pri)
        p = p->next;
    ptr->next = p->next;
    p->next = ptr;
}
```

- **刪除（$O(1)$）**：串列已按優先權排好，直接刪除並回傳首節點 `start` 即可。

### 2. 二維陣列表示法（2D Array Matrix）
為每一個優先權編號 $K$ 各自維護一條獨立的**環狀佇列**，擺在二維陣列的第 $K$ 列，並用兩個一維陣列 `FRONT[K]` 與 `REAR[K]` 記錄各列首尾（p.270）：

> **原文引用（p.270）**
> "When arrays are used to implement a priority queue, then a separate queue for each priority number is maintained. Each of these queues will be implemented using circular arrays or circular queues. Every individual queue will have its own FRONT and REAR pointers."

- **插入**：將優先權為 $K$ 的元素直接 `enqueue` 到第 $K$ 列的尾端（自然保證同優先權 FCFS）。
- **刪除**：由小到大掃描列號，找到**第一個非空佇列**（最小的 $K$ 滿足 `FRONT[K] != NULL`），從該列前端移除元素。

**要記住的觀點**：排序鏈結串列靠 `<=` 維持同級 FCFS，刪除 $O(1)$；二維陣列則把每個優先權拆成獨立環狀佇列，適合優先權等級數固定且有限的場景。

---

## 重點 8：多重佇列（Multiple Queues）——單一陣列共用空間（8.4.4）

在固定陣列裡配置單一佇列，永遠面臨「開太小常溢位、開太大浪費空間」的兩難。**Multiple Queues（多重佇列）** 的核心想法是讓**多條佇列共用同一個足夠大的陣列 `QUEUE[n]`**（p.272）。

> **原文引用（p.272）**
> "Thus, there lies a tradeoff between the frequency of overflows and the space allocated. So a better solution to deal with this problem is to have multiple queues or to have more than one queue in the same array of sufficient size."

原書給出兩種配置模式（p.272–274）：
1. **雙佇列對向成長（Fig. 8.31 & Program 6）**：
   - **Queue A** 從左端（索引 `0`）往右成長，初始 `frontA = rearA = -1`。
   - **Queue B** 從右端（索引 `MAX - 1`）往左成長，初始 `frontB = rearB = MAX`。
   - **溢位條件**：只要兩端相撞，即 **`rearA == rearB - 1`**，代表整個共用陣列已無剩餘空間（因此兩條佇列可彈性互補，只要總長度不超過 `MAX` 都不會溢位）。
2. **$n$ 條佇列等分切區（Fig. 8.32）**：
   - 當佇列數量超過兩條時，將 `QUEUE[n]` 切分成多段等長區間，第 $i$ 條佇列由邊界陣列 `b[i]` 與 `e[i]` 界定範圍。

![Deque、Priority Queue 與 Multiple Queues 結構總覽](images/ch08-queue-variants.png)

**要記住的觀點**：雙佇列對向共用單一陣列能把總容量動態分享給兩端，只有當 `rearA == rearB - 1`（總空間真正用盡）才會溢位。

---

## 重點 9：佇列的實務應用與 Josephus 問題（8.5）

書中 8.5 節先整理出佇列在計算機系統中的五大典型應用（p.275）：
1. **單一共享資源的等待佇列**：印表機（printer）、磁碟（disk）、CPU 排程等待名單。
2. **行程間非同步資料傳輸（I/O buffers）**：傳送端與接收端速率不一致時的緩衝，如 pipes、file I/O、sockets。
3. **媒體播放緩衝區**：MP3 播放器、可攜式 CD 播放器、iPod 播放清單。
4. **點唱機（Jukebox）播放清單**：新歌加到尾端、從前端依序播放。
5. **作業系統中斷處理（Interrupt handling）**：即時系統收到外部中斷（如滑鼠點擊）時，若需依到達順序處理，FIFO 佇列就是最合適的結構。

接著重點展示經典的 **Josephus Problem（約瑟夫問題，p.275–276）**：$n$ 個人圍成一圈，每次跳過 $k - 1$ 個人並淘汰第 $k$ 個人，圈子不斷縮小直到只剩最後一位「勝出者（winner）」。

> **原文引用（p.275）**
> "Therefore, if there are n number of people and a number k which indicates that k–1 people are skipped and k–th person in the circle is eliminated, then the problem is to choose a position in the initial circle so that the given person becomes the winner."

原書給出兩組手算追蹤（p.275–276）：
- $n = 5, k = 2$：淘汰順序為 `2 → 4 → 1 → 5`，勝出者為 **位置 3**。
- $n = 7, k = 3$：淘汰順序為 `3 → 6 → 2 → 7 → 5 → 1`，勝出者為 **位置 4**。

Program 7（p.276）以**環狀鏈結串列（circular linked list）**模擬約瑟夫淘汰流程（初始化建圈後 `ptr` 停在最後一位玩家 `n`）：

```c
for (count = n; count > 1; count--) {
    for (i = 0; i < k - 1; ++i)
        ptr = ptr->next;          // 跳過 k - 1 人，停在被淘汰者前一個節點
    ptr->next = ptr->next->next;  // 將第 k 人移出環狀串列
}
// 最後 ptr->player_id 即為勝出者
```

> **原書勘誤備註**：Program 7（p.276）移除節點時未呼叫 `free()` 釋放被淘汰節點的記憶體；且當 `n == 1` 時因迴圈 `for (i = 2; i <= n; i++)` 不執行，`start->next` 未指向自身。

**要記住的觀點**：只要系統中存在「依序排隊、速率解耦、環狀輪轉淘汰」這三類需求，底層幾乎都能抽象成 Queue 或環狀結構。

---

## 重點 10：本章各類佇列結構與複雜度總整理

綜合本章各節內容（p.254–275），各種佇列表示法與變體的結構特性對照如下：

| 結構類型 | 記憶體表示 | 核心指標／變數 | 關鍵特性與操作成本（原書所述） |
|---|---|---|---|
| **Linear Queue**（8.2） | 固定線性陣列 | `FRONT`, `REAR` | 操作皆為 $O(1)$；固定容量且有假性溢位問題 |
| **Linked Queue**（8.3） | 單向鏈結串列 | `FRONT`, `REAR` | 空間 $O(n)$、典型操作 $O(1)$；容量動態不限 |
| **Circular Queue**（8.4.1） | 環狀陣列 | `FRONT`, `REAR` | 索引 `MAX-1` 繞回 `0`，解決線性陣列假性溢位 |
| **Deque**（8.4.2） | 環狀陣列／環狀雙向串列 | `LEFT`, `RIGHT` | 兩端皆可增刪、禁刪中間；分輸入／輸出受限兩類 |
| **Priority Queue**（8.4.3） | 排序鏈結串列／未排序串列／2D 環狀陣列 | `start` 或 `FRONT[K]`, `REAR[K]` | 排序串列：插 $O(n)$、刪 $O(1)$；未排序：插 $O(1)$、刪 $O(n)$；實務折衷約 $O(\log n)$ |
| **Multiple Queues**（8.4.4） | 單一共用陣列 | `frontA/rearA`, `frontB/rearB` 或 `b[i]/e[i]` | 雙佇列對向成長至 `rearA == rearB - 1` 才溢位，減少空間浪費 |

---

## 本章總結（原書收尾）

原書 *Points to Remember*（p.277）將整章收斂成八條核心定義，精華可歸納為：
1. **FIFO 語意與雙端點**：佇列在 `rear` 新增、在 `front` 刪除，底層可用陣列或鏈結串列實作。
2. **Linked Queue 複雜度**：空間需求 $O(n)$，典型操作時間為 $O(1)$。
3. **四大變體本質**：Circular Queue 讓首索引緊接尾索引；Multiple Queues 讓多條佇列共用同一陣列；Deque（head-tail linked list）允許兩端增刪並分輸入／輸出受限；Priority Queue 依優先權處理，鏈結節點含資料、優先權與下一個位址三部分。

> **原文引用（p.277）**
> "A queue is a FIFO data structure in which the element that is inserted first is the first one to be taken out."
> "The storage requirement of linked representation of queue with n elements is O(n) and the typical time requirement for operations is O(1)."

---

## 精選習題／思考題

- **Review Question 2**（p.277）：說明 Circular Queue 的概念，以及它為何優於 Linear Queue。
- **Review Question 3**（p.277）：為什麼需要 Multiple Queues？它解決了什麼問題？
- **Review Question 6**（p.277）：給定初始 `LEFT = 1, RIGHT = 5` 的 Deque（`A, B, C, D, E`），逐步追蹤 7 次左右端增刪操作後的陣列狀態與指標位置。
- **Programming Exercises 9 & 10**（p.278）：分別實作「用 Stack 做出 Queue」與「用 Queue 做出 Stack」。（經典資料結構互換題）
- **MCQ 5 & True/False 8**（p.278）：檢驗環狀佇列滿條件（原書 MCQ 5 問 `FRONT = 0 and REAR = MAX - 1`，思考為何實作上還必須考慮繞回後的 `FRONT = REAR + 1`）。

---

## 我的整理：本章帶走的 4 句話

1. **Queue 是「尾進頭出（FIFO）」的受限線性表**：無論陣列或鏈結串列，靠維護 `FRONT` 與 `REAR` 兩個端點即可讓 `enqueue`／`dequeue` 全數維持 $O(1)$。
2. **環狀佇列是陣列版佇列的必備升級**：單純用線性陣列會因 `FRONT` 前移而產生假性溢位，讓 `MAX - 1` 繞回 `0` 才能真正循環重用陣列空間（且滿條件須同時涵蓋 `FRONT == 0 && REAR == MAX - 1` 與 `FRONT == REAR + 1`）。
3. **Deque 與 Multiple Queues 都是端點技巧的延伸**：Deque 放開兩端操作權限（再依需求限制單側輸入或輸出）；雙佇列共用陣列則讓兩端相向成長以彈性共享空間。
4. **Priority Queue 揭示了線性結構的天花板**：無論維持排序（插 $O(n)$ 刪 $O(1)$）或不排序（插 $O(1)$ 刪 $O(n)$）都會有一端退化到線性時間，這直接推動後續引進 $O(\log n)$ 的 Heap。

---

## 知識樹定位與對應

- **知識樹位置**：`Ch.3 Arrays` + `Ch.6 Linked Lists` + `Ch.7 Stacks（LIFO 對照）` → **本章 `Ch.8 Queues`** → `Ch.12 Heaps（$O(\log n)$ Priority Queue 實作）` + `Ch.13 Graphs（BFS 走訪底層結構）`
- **另一本書對應**：[CLRS 第 10 章 Elementary Data Structures（10.1 Queues）](../clrs/ch10-elementary-data-structures.md)
  - **關鍵差異**：Thareja 第 8 章獨立成章，橫向完整鋪陳線性陣列、鏈結串列、環狀佇列、Deque、Priority Queue（排序串列／二維陣列）、Multiple Queues 與 Josephus 問題，並附完整 C 程式；CLRS 10.1 僅以數頁偽代碼精煉給出固定容量環狀佇列（`head` / `tail` 採「預留一格空位」分辨空滿）與雙端佇列習題，並把 Priority Queue 獨立移至第 6 章（Heapsort）以 Binary Heap 實作。
- **本專案實作對應**：[07-queue/README.md](../../07-queue/README.md)（提供 `CQueue` 環狀佇列［採 `count` 欄位分辨空滿］、`LQueue` 鏈結佇列、可動態擴容的環狀 `Deque`，附完整單元測試與 5 題 LeetCode 題解；Priority Queue 對應 [13-heap/README.md](../../13-heap/README.md)）
