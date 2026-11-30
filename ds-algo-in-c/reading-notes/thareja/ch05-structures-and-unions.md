# 第 5 章：Structures and Unions（結構與聯合）

> 對應原書 p.138–161（PDF p.152–175，換算：`PDF 頁 = 書頁 + 14`）｜**精簡版**

## 這章在幹嘛

這章補齊進入動態資料結構前最後一塊 C 語言型別拼圖，回答兩個核心問題：**如何把異質（heterogeneous）相關資料打包成單一邏輯單元？又如何在互斥欄位情境下壓縮記憶體？**

全章循序推進五個主題：先複習 `struct` 的宣告、初始化、`typedef` 與賦值限制（5.1），接著擴充到巢狀結構與結構陣列（5.2–5.3）、結構與函式／指標傳遞（5.4），隨後點出貫穿全書後續章節的 **Self-Referential Structure（自參照結構，5.5）**，最後對照以「共用記憶體」換空間的 **`union`** 與其嵌於結構的實務用法（5.6–5.8）。

---

## 重點 1：Structure 的模板特性、`typedef` 與複製／比較規則（5.1）

**Structure（結構）** 類似紀錄（record），是使用者自訂的**異質資料集合**；相對地，陣列只能存放同質資料。關鍵規則如下（p.138–142）：

- **宣告不佔記憶體**：`struct` 宣告只是一張配置藍圖（template），直到宣告結構變數（實例化）時才各自配置獨立記憶體（Fig. 5.1，p.139）。
- **`typedef` 別名**：為既有型別或結構建立簡短名稱，不佔空間，且 C 不允許在 `typedef` 定義當下同時宣告變數（p.140）。
- **部分初始化（partial initialization）**：大括號初始化若未填滿，其餘成員依書中說明會填入預設值（`int`/`float` 為 `0`，`char`/字串為 `'\0'`，p.140–141）。
- **成員存取與優先權**：以點運算子 `.` 存取；`->`、`.`、`()`、`[]` 並列最高優先權，因此 `stud1.fees++` 等價於 `(stud1.fees)++`（p.142）。
- **可整體複製，不可整體比較**：同型別結構可用 `=` 一次複製所有成員，但 C **禁止直接比較兩個結構變數**，必須逐一比較個別成員（p.142）。

> **原文引用（p.139）**
> "The structure declaration, however, does not allocate any memory or consume storage space. It just gives a template that conveys to the C compiler how the structure would be laid out in the memory and also gives the details of member names. Like any other data type, memory is allocated for the structure when we declare a variable of the structure."

> **原文引用（p.142）**
> "C does not permit comparison of one structure variable with another. However, individual members of one structure can be compared with individual members of another structure."

> **原書印刷／語法勘誤提醒**：原書 p.140（與 p.156）的 `typedef struct student { ... };` 漏寫了右大括號後的別名識別字（標準 C 需寫為 `typedef struct student { ... } student;`，書中 p.143–145 範例則有正確補上）；此外 p.141、145、146–147 內文以 `stud1.name = "Rahul";` 對字元陣列直接賦值（標準 C 需用 `strcpy`，如書中 p.148 Example 4 所示）。

**要記住的觀點**：`struct` 定義只是記憶體佈局樣板；實例化後支援同型別 `=` 整體複製，但不支援整體比較。

---

## 重點 2：Nested Structures 與 Arrays of Structures（5.2–5.3）

當單一實體帶有層次化欄位（例如學生內含姓名結構 `NAME` 與生日結構 `DATE`）時，可使用 **Nested Structure（巢狀結構）**；雖然語法允許巢狀寫在同一個宣告裡，但書中建議**由內而外（inside out）分開宣告**，再於外層組合，存取時串接多個 `.`（如 `stud1.DOB.dd`，p.144–145）。

> **原文引用（p.144）**
> "When you do this, take care to check that nesting must be done from inside out (from lowest level to the most inclusive level), i.e., declare the innermost structure, then the next level structure, working towards the outer (most inclusive) structure."

若要管理多筆同類型實體（如全班 30 名學生或公司員工），則宣告 **Array of Structures（結構陣列）**，如 `struct student stud[30];`，兼具陣列的索引存取與結構的異質封裝，並可用巢狀大括號一次初始化（p.146–147）。

**要記住的觀點**：巢狀結構解決單筆紀錄的層次封裝（由內向外定義），結構陣列解決多筆同類紀錄的批次管理。

---

## 重點 3：結構與函式傳遞的三種途徑與 `->` 運算子（5.4）

書中將函式存取結構的方式歸納為三種（Fig. 5.4，p.149）：

| 傳遞方式 | 機制與特色 | 適用情境 |
|---|---|---|
| **Passing individual members（5.4.1）** | 以 `.` 取出單一成員傳入，被呼叫端視為一般變數 | 函式只需少數欄位 |
| **Passing the entire structure（5.4.2）** | 採 **call by value**，逐一複製整個結構；回傳結構時型別須一致 | 小型結構（如 `POINT`、`DISTANCE`） |
| **Passing structures through pointers（5.4.3）** | 僅傳遞結構位址，避免複製整個結構的成本 | 大型結構或需在函式內修改內容 |

> **原文引用（p.152）**
> "Passing large structures to functions using the call by value method is very inefficient. Therefore, it is preferred to pass structures through pointers. ... Like in other cases, a pointer to a structure is never itself a structure, but merely a variable that holds the address of a structure."

透過結構指標存取成員時，`(*ptr_stud).roll_no` 可簡寫為**指向運算子（pointing-to / selection operator）`->`**（`ptr_stud->roll_no`，兩字元為單一 token，中間不可加空白，p.152）。書中範例 7–8（p.153–155）也展示結合 `malloc(sizeof(struct student))` 動態配置結構與「結構指標陣列（`struct student *ptr_stud[10]`）」的用法。

> **原書印刷勘誤提醒**：p.151 Example 5 的 `subtract_distance()` 內借位區塊誤將 `sub.kms` / `sub.meters` 印成 `sum.kms` / `sum.meters`。

**要記住的觀點**：大型結構傳函式一律改傳指標並以 `->` 存取，既省去 call-by-value 複製成本，也銜接動態記憶體配置。

---

## 重點 4：Self-Referential Structures——鏈結資料結構的基石（5.5）

**Self-Referential Structure（自參照結構）** 指一個結構除了資料欄位外，還包含一個**指向自身同型別結構的指標**，是全書後續動態資料結構的起點（p.155）：

```c
struct node
{
    int val;
    struct node *next;
};
```

> **原文引用（p.155）**
> "Self-referential structures are those structures that contain a reference to the data of its same type. That is, a self-referential structure, in addition to other data, contains a pointer to a data that is of the same type as that of the structure. ... Actually, self-referential structure is the foundation of other data structures. We will be using them throughout this book and their purpose will be clearer to you when we discuss linked lists, trees, and graphs."

需留意書中 p.156 的 Programming Tip 區分：**結構或聯合不可包含「自身型別的變數」作為成員**（會導致無限遞迴大小），但可以包含「指向自身型別的指標」。

**要記住的觀點**：`struct node *next` 讓節點能在執行期動態串接，這正是下一章 Linked List 與後續 Tree／Graph 的底層基石。

---

## 重點 5：Union 的共用記憶體模型與覆寫陷阱（5.6–5.7）

**Union（聯合）** 與 `struct` 語法幾乎相同（僅關鍵字改為 `union`，同樣用 `.` 存取並支援 `typedef`），但記憶體模型完全不同：**所有成員共用同一塊記憶體空間，任何時刻只能存放其中一個欄位的值**，寫入新欄位會直接覆蓋原有資料（p.155–157）。

> **原文引用（p.155）**
> "The only difference between a structure and a union is that in case of unions, you can only store information in one field at any one time. To better understand a union, think of it as a chunk of memory that is used to store variables of different types. When a new value is assigned to a field, the existing data is replaced with the new data."

> **原文引用（p.156）**
> "The most important thing to remember about a union is that the size of a union is the size of its largest field. This is because sufficient number of bytes must be reserved to store the largest sized field."

![Struct 與 Union 記憶體配置對比](images/ch05-struct-union-memory.png)

由此衍生兩個常見陷阱（5.6.3 與 5.7，p.156–158）：
1. **不可一次初始化多個欄位**：例如 `POINT2 P2 = {4, 5};` 對 `union` 而言不合法；必須先用完一個欄位，才能寫入下一個。
2. **連續賦值覆寫**：在 `union POINT2`（或 `union POINT points[3]` 陣列）中，連續寫入 `x = 4; y = 5;` 後再同時印出 `x` 與 `y`，結果會是 `5 and 5`——前一個成員的值已被覆寫。

**要記住的觀點**：`union` 用「同一時間只活一個成員」換取記憶體節省，其大小永遠等於最大成員的大小。

---

## 重點 6：Unions Inside Structures——實務省空間模式（5.8）

實務上單獨使用 `union` 較少見，最典型的用法是把 **`union` 嵌入 `struct` 內部**（p.158）：當實體同時擁有「固定共用欄位」（如 `marks`）與「互斥多選一欄位」（如僅輸入 `char name[20]` 或 `int roll_no` 其中之一）時，將互斥欄位包進匿名 `union`，並搭配外部判斷條件（`choice`）決定讀寫哪一個欄位。

```c
struct student
{
    union
    {
        char name[20];
        int roll_no;
    };
    int marks;
};
```

> **原文引用（p.158）**
> "Generally, unions can be very useful when declared inside a structure. Consider an example in which you want a field of a structure to contain a string or an integer, depending on what the user specifies."

> **原書印刷勘誤提醒**：p.158 範例中 `char choice;` 後誤寫為 `gets(choice);`（`gets` 需傳入 `char *` 緩衝區，讀取單一字元應使用 `scanf(" %c", &choice)` 或 `getchar()`）。

**要記住的觀點**：`struct` 搭配內嵌 `union` 與型別判別欄位，是 C 語言實作「可變型別紀錄」又兼顧記憶體效率的標準模式。

---

## 本章總結（原書收尾）

原書 *Points to Remember*（p.159）將本章收斂成幾個關鍵錨點：
1. `struct` 宣告只提供記憶體佈局模板，變數宣告時才真正配置空間；`typedef` 可為其建立新型別名稱。
2. 結構以 `.` 存取成員、支援巢狀結構（nested structure），而**自參照結構**透過指向自身型別的指標奠定動態資料結構基礎。
3. `union` 讓不同型別成員共用記憶體，大小等於最大成員，且任一時刻僅能有效存放一個成員。

> **原文引用（p.159）**
> "A union is a collection of variables of different data types in which memory is shared among these variables. The size of a union is equal to the size of its largest member."

---

## 精選習題／思考題

- **Review Question 2**（p.159）：「Structure declaration reserves memory for the structure.」請評論此敘述並給出正確理由。
- **Review Question 3 & 9**（p.159）：分別比較 structure 與 array、以及 structure 與 union 的核心差異。
- **Programming Exercise 18**（p.160）：定義成員完全相同的 `struct` 與 `union`，以 `sizeof` 印出兩者大小並解釋結果差異。
- **Programming Exercise 22**（p.160–161）：設計單一 `struct` 參數的面積計算函式，以「圖形種類欄位 + `union`（圓 1 參數、長方形 2 參數、三角形 3 參數）」實作（對應 5.8 節的典型應用）。

---

## 我的整理：本章帶走的 4 句話

1. **`struct` 是配置藍圖而非記憶體本身**：宣告不佔空間，實例化才配置；支援同型別 `=` 整體複製，但不允許直接做結構比較。
2. **大型結構一律傳指標**：Call by value 會複製整塊結構，傳指標並用 `->` 存取才是 C 資料結構實作的常態。
3. **自參照結構（`struct node *next`）是全書轉折點**：本章之所以排在第 6 章前，就是為了鋪墊 Linked List、Tree 與 Graph 的節點定義。
4. **`union` 的價值在於「互斥欄位省空間」**：所有成員共用同一位址（大小 = 最大成員），實務上通常嵌在 `struct` 內搭配辨識標籤使用。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.1 Introduction to C](ch01-introduction-to-c.md)（基本型別與指標） + [Ch.3 Arrays](ch03-arrays.md)（同質集合） → **本章 `Ch.5 Structures and Unions`** → [Ch.6 Linked Lists](ch06-linked-lists.md)（自參照節點） + [Ch.9 Trees](ch09-trees.md) / [Ch.13 Graphs](ch13-graphs.md)
- **另一本書對應**：CLRS 無對應章節（CLRS 全書以語言無關的偽代碼物件屬性表示，不涉及 C 語言 `struct`/`union` 記憶體配置語法）。
- **本專案實作對應**：本專案未實作（C 型別基礎；自參照 `struct` 節點廣泛作為 `05-linked-list` 至 `33-max-flow` 各資料結構模組的底層型別）。
