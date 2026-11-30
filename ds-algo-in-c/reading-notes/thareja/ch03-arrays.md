# 第 3 章：Arrays（陣列）

> 對應原書 p.66–114（PDF p.80–128，換算：`PDF 頁 = 書頁 + 14`）｜**完整版**

## 這章在幹嘛

這章從最基礎的線性資料結構——**陣列（Array）**——出發，回答一個核心問題：**當資料量從幾十筆擴大到上萬筆同型別資料時，如何用單一名稱與連續記憶體有效儲存、定址與操作它們？**

整章的骨架沿著維度與實作深度逐步展開：

1. **一維陣列與位址算術（3.1–3.4）**：建立「連續記憶體 + 基底位址 + 偏移量」的隨機存取模型，整理宣告與初始化規則
2. **陣列核心操作（3.5）**：比較尾端與中間的插入／刪除搬移成本，以及未排序與已排序陣列的合併演算法（搜尋與排序留待第 14 章）
3. **函式傳遞與指標等價性（3.6–3.8）**：釐清陣列退化為指標、常數指標本質、指標算術與指標陣列
4. **二維與多維陣列（3.9–3.14）**：揭露多維網格如何以 Row-Major／Column-Major 攤平至一維記憶體，區分 `int (*ptr)[N]` 與 `int **ptr` 的致命型別差異
5. **稀疏矩陣與應用（3.15–3.16）**：利用下三角、上三角與三對角矩陣的零元素規律，壓縮至 1D 陣列以節省記憶體

---

## 重點 1：陣列本質、位址計算與長度公式（3.1–3.3）

**陣列（Array）** 是一組**同型別（same data type）**資料元素的集合，全部存放在**連續記憶體位址（consecutive memory locations）**中，透過整數**索引／下標（index / subscript）**識別。宣告時必須指定三要素：型別（data type）、名稱（name）與最大容量（size），在 C 語言中下標一律從 `0` 開始。

> **原文引用（p.67）**
> "An array is a collection of similar data elements. These data elements have the same data type. The elements of the array are stored in consecutive memory locations and are referenced by an index (also known as the subscript). The subscript is an ordinal number which is used to identify an element of the array."

電腦不需要記住陣列裡每個元素的位址，只需要記住**基底位址（base address，簡稱 `BA`）**——即第一個元素首 byte 的位址。任何第 `k` 個元素的位址都靠**算術偏移（offset）**一次算出：

> **原文引用（p.68）**
> "The answer is that the array name is a symbolic reference to the address of the first byte of the array. When we use the array name, we are actually referring to the first byte of the array. The subscript or the index represents the offset from the beginning of the array to the element being referenced. That is, with just the array name and the index, C can calculate the address of any element in the array."

兩個必記基礎公式（p.69）：
- **一維定址公式**：$\text{Address}(A[k]) = BA(A) + w \times (k - \text{lower\_bound})$，其中 $w$ 為單一元素占用的 byte 數（註：原書範例沿用舊 16-bit 環境假設 `sizeof(int) = 2`）
- **陣列長度公式**：$\text{Length} = \text{upper\_bound} - \text{lower\_bound} + 1$

此外，C 沒有能一次對整個陣列做讀寫或列印的單一敘述，存取全部元素必須透過迴圈逐一改變下標（p.68）。

**要記住的觀點**：陣列支援 $O(1)$ 隨機存取的根本原因，是「元素同大小 + 記憶體連續」讓位址化約成一次乘法加一次加法。

---

## 重點 2：初始化與賦值限制（3.4）

宣告陣列僅保留空間、不會自動填入數值；設值有三種途徑（Fig. 3.6，p.70）：**宣告時初始化**、**迴圈從鍵盤輸入**、**逐元素指派**。重點規則如下（p.70–71）：

- **省略長度**：宣告時若提供完整初值列，可省略大小（`int marks[] = {98, 97, 90};`），編譯器自動推算。
- **補零與溢位**：初值數量少於宣告大小時，其餘元素自動補 `0`（因此 `int marks[5] = {0};` 可將整條陣列歸零）；初值數量**超過**宣告大小則是**編譯錯誤**。
- **禁止整組賦值**：即使型別與長度完全相同，也不可直接寫 `arr2 = arr1`，必須用迴圈逐一拷貝元素。

> **原文引用（p.70）**
> "Note that if the number of values provided is less than the number of elements in the array, the un-assigned elements are filled with zeros."

> **原文引用（p.71）**
> "Note that we cannot assign one array to another array, even if the two arrays have the same type and size. To copy an array, you must copy the value of every element of the first array into the elements of the second array."

> **原書勘誤備註（p.71）**：Fig. 3.10 將 `arr1[10] = {0,1,2,3,4,5,6,7,8,9};` 寫在宣告之後的獨立敘述中，在標準 C 語法中並不合法，應合併寫在宣告行內。

**要記住的觀點**：大括號初始化只在宣告當下有效且會自動補零；一旦宣告完成，陣列不能整組賦值，只能逐格處理。

---

## 重點 3：基本操作（一）——走訪、插入與刪除的搬移代價（3.5.1–3.5.3）

書中列出陣列六大操作：走訪（Traversing）、插入（Inserting）、搜尋（Searching）、刪除（Deleting）、合併（Merging）、排序（Sorting），其中搜尋與排序留待第 14 章（p.71）。

- **走訪（3.5.1，p.71–72）**：線性結構最單純的操作——令 `I` 從 `lower_bound` 遞增至 `upper_bound`，對每個 `A[I]` 套用處理（求總和、平均、極值、查重複皆屬此類）。
- **插入（3.5.2，p.76–77）**：
  - **尾端附加**：前提是陣列仍有剩餘容量，只需 `upper_bound++` 後寫入 `A[upper_bound] = VAL`（Fig. 3.13）。
  - **中間插入**：必須先將索引 $\ge \text{POS}$ 的元素全部**往右移一格**以騰出空間，且**必須由後往前搬移**，否則會覆蓋尚未移動的資料。

> **原文引用（p.76）**
> "However, if we have to insert an element in the middle of the array, then this is not a trivial task. On an average, we might have to move as much as half of the elements from their positions in order to accommodate space for the new element."

- **刪除（3.5.3，p.79–80）**：
  - **尾端刪除**：只需 `upper_bound = upper_bound - 1`（Fig. 3.15）。
  - **中間刪除**：將索引 $> \text{POS}$ 的元素全部**往左移一格**填補空位，**必須由前往後覆寫**，最後將有效長度 `N` 減 1。

> **原文引用（p.80）**
> "When we say that we are deleting an element, actually we are overwriting the element with the value of its successive element."

![一維陣列位址定址與中間插入／刪除搬移對照](images/ch03-array-shift-ops.png)

核心演算法骨架（依書中 Fig. 3.14 / Fig. 3.16 與 0-based C 實作 Programming Examples 7 & 9，p.77–81 整理）：

```text
// 中間插入 INSERT(A, N, POS, VAL)（0-based，前提：尚有容量）
for I = N - 1 down to POS:
    A[I + 1] = A[I]
A[POS] = VAL
N = N + 1

// 中間刪除 DELETE(A, N, POS)（0-based）
for I = POS to N - 2:
    A[I] = A[I + 1]
N = N - 1
```

> **原書勘誤備註（p.77, 79–80）**：Fig. 3.14 偽代碼以 `I = N` 起始、Fig. 3.16 以 `I <= N - 1` 為條件，若套用在 0-based 陣列會多越界存取一格 `A[N]`（書中緊接其後的 C 程式 Example 7、9 已正確寫作 `i = n - 1` 與 `i < n - 1`）；另 Example 8（p.79）在有序陣列插入時，若新值大於全部既有元素，迴圈不會寫入卻仍執行 `n = n + 1`。

**要記住的觀點**：連續記憶體是一體兩面——換來 $O(1)$ 隨機存取，卻也導致中間插刪平均要搬移一半的元素；搬移口訣是「**插入由後往前右移，刪除由前往後左移**」。

---

## 重點 4：基本操作（二）——合併未排序與已排序陣列（3.5.4）

將兩條陣列 `arr1`（長度 $n_1$）與 `arr2`（長度 $n_2$）合併進第三條陣列 `arr3`（長度 $n_1 + n_2$），依是否有序分成兩種做法（p.82–85）：

> **原文引用（p.82）**
> "If the arrays are unsorted, then merging the arrays is very simple, as one just needs to copy the contents of one array into another. But merging is not a trivial task when the two arrays are sorted and the merged array also needs to be sorted."

1. **未排序合併（Fig. 3.18，p.82–83）**：先將 `arr1` 全部複製到 `arr3`，再把 `arr2` 緊接在後面複製即可。
2. **已排序合併（Fig. 3.19，p.84–85）**：維持兩個讀指標 `i`（指向 `arr1`）與 `j`（指向 `arr2`），以及寫指標 `k`（指向 `arr3`）：
   - 只要兩邊都還沒掃完，就比較 `arr1[i]` 與 `arr2[j]`，把**較小者**放進 `arr3[k]` 並推進該側指標。
   - 當其中一條陣列耗盡後，把另一條剩餘的所有元素直接依序補抄到 `arr3` 尾端。

核心骨架（整理自 Programming Example 12，p.84–85）：

```c
int i = 0, j = 0, k = 0;
while (i < n1 && j < n2) {
    if (arr1[i] < arr2[j]) arr3[k++] = arr1[i++];
    else                   arr3[k++] = arr2[j++];
}
while (i < n1) arr3[k++] = arr1[i++];
while (j < n2) arr3[k++] = arr2[j++];
```

**要記住的觀點**：已排序陣列合併靠雙指標各走一次、不回頭，是後續第 14 章 Merge Sort（合併排序）的核心子程序。

---

## 重點 5：陣列傳參、常數指標與指標陣列（3.6–3.8）

1D 陣列與函式溝通分兩大類（Fig. 3.20，p.86）：**傳單一元素**（傳值 `func(arr[3])` 或傳址 `func(&arr[3])`）與**傳整個陣列**（直接傳陣列名稱 `func(arr)`）。

> **原文引用（p.87）**
> "When we pass the name of an array to a function, the address of the zeroth element of the array is copied to the local pointer variable in the function. When a formal parameter is declared in a function header as an array, it is interpreted as a pointer to a variable and not as an array."

實務上因此衍生出四個關鍵特性（p.87, 90–93）：
- **必傳長度與子陣列**：形參 `int arr[]` 等同 `int *arr`，函式無法得知陣列總長，須額外傳入 `n`；同樣原理也能傳**子陣列（sub-array）**，例如從第 3 個元素起傳 8 格：`func(&arr[2], 8)`。若不希望函式修改內容，於型別前加 `const`。
- **陣列名稱是常數指標（constant pointer）**：`arr`、`&arr[0]` 皆指向首元素位址；可寫 `ptr = arr`，但**不可改寫 `arr` 本身**（`arr = ptr` 非法）。索引與指標完全等價：`arr[i]`、`i[arr]`、`*(arr + i)`、`*(i + arr)` 結果相同。
- **指標算術與相減**：`ptr + i` 實際偏移 `i * sizeof(type)` bytes；指向**同一陣列（或尾端後一格）**的兩指標可相減 `ptr2 - ptr1` 得到元素距離，並可用 `<`、`<=` 等關係運算子比較前後位置。
- **指標陣列（Array of Pointers，3.8，p.92–93）**：`int *parr[3] = {arr1, arr2, arr3};` 每個槽位存放一個指標，可各自指向不同變數或獨立的 1D 陣列（`*parr[i]` 取出第 `i` 條陣列的首元素）。

> **原文引用（p.91）**
> "To summarize, the name of an array is equivalent to the address of its first element, as a pointer is equivalent to the address of the element that it points to. Therefore, arrays and pointers use the same concept."

> **原書勘誤備註（p.92）**：原文寫「*C also permits addition and subtraction of two pointer variables*」，但標準 C 僅允許兩指標**相減**（算距離），**不允許兩指標相加**。

**要記住的觀點**：陣列傳進函式不會複製資料，而是把首元素位址交給局部指標；「陣列即常數指標」貫穿後續所有 C 資料結構實作。

---

## 重點 6：二維陣列的記憶體展開——Row-Major 與 Column-Major（3.9）

邏輯上 $M \times N$ 的二維陣列 `type name[M][N]` 是表格，C 編譯器將其視為「**由 $M$ 條長度為 $N$ 的 1D 陣列組成的陣列**」（Fig. 3.28，p.94）。但實體記憶體是一維線性的，因此必須定義展開順序：

> **原文引用（p.94）**
> "Although we have shown a rectangular picture of a two-dimensional array, in the memory, these elements actually will be stored sequentially. There are two ways of storing a two-dimensional array in the memory. The first way is the row major order and the second is the column major order."

- **Row-Major Order（列優先，Fig. 3.29）**：先放完第 0 列全部 $N$ 個元素，再接第 1 列、第 2 列……（C 語言採用此法）。
- **Column-Major Order（行優先，Fig. 3.30）**：先放完第 0 行全部 $M$ 個元素，再接第 1 行、第 2 行……。

原書在 p.95 給出的定址公式（採 **1-based** 下標 $I \in [1..M], J \in [1..N]$；C 語言 **0-based** 時去掉 `- 1` 即可）：

| 儲存順序 | 原書公式（1-based，p.95） | C 語言實作對應（0-based） |
|---|---|---|
| **Row-Major**（列優先） | $BA + w \cdot [N(I - 1) + (J - 1)]$ | $BA + w \cdot (N \cdot I + J)$ |
| **Column-Major**（行優先） | $BA + w \cdot [M(J - 1) + (I - 1)]$ | $BA + w \cdot (M \cdot J + I)$ |

初始化時依列優先逐格填入（`int marks[][3] = {{90,87,78},{68,62,71}};`），**只能省略第一維（列數），第二維（行數）不可省略**，因為編譯器必須知道每列寬度 $N$ 才能計算跨列偏移（p.95）。

![二維陣列線性化與稀疏矩陣 1D 壓縮](images/ch03-2d-memory-and-sparse.png)

**要記住的觀點**：不管幾維陣列，記憶體裡都只是一條直線；2D 定址公式之所以需要「行數 $N$」（Row-Major），是因為每跨一列就得跳過整整 $N$ 格。

---

## 重點 7：二維陣列的矩陣運算（3.10）

二維陣列最直接的數學對應是**矩陣（Matrix）**，書中列出四種基本運算（p.99–103）：

> **原文引用（p.99）**
> "Two-dimensional arrays can be used to implement the mathematical concept of matrices. In mathematics, a matrix is a grid of numbers, arranged in rows and columns."

1. **轉置（Transpose）**：$m \times n$ 矩陣 $A$ 轉為 $n \times m$ 矩陣 $B$，滿足 $B_{i,j} = A_{j,i}$。
2. **加減法（Sum / Difference）**：僅適用於**維度相容（compatible，列數與行數皆相同）**的兩矩陣，逐格運算 $C_{i,j} = A_{i,j} \pm B_{i,j}$。
3. **乘法（Product）**：$m \times n$ 矩陣 $A$ 與 $p \times q$ 矩陣 $B$ 相乘的前提是 **$n = p$**，結果維度為 $m \times q$：
   $$C_{i,j} = \sum_{k=1}^{n} A_{i,k} B_{k,j}$$

> **原文引用（p.99）**
> "Two matrices can be multiplied with each other if the number of columns in the first matrix is equal to the number of rows in the second matrix."

> **原書勘誤備註（p.103）**：Programming Example 23 的矩陣乘法最內層迴圈寫成 `for(k=0; k<res_cols; k++)`，正確上界應為 `cols1`（即 `rows2`）；書中範例因輸入剛好是 $2 \times 2$ 方陣而未暴露此錯誤。

**要記住的觀點**：矩陣加減看「同形狀」、乘法看「內維相等（$n = p$）」並用三層迴圈計算內積。

---

## 重點 8：二維陣列傳參與關鍵陷阱——`int (*ptr)[N]` vs. `int **ptr`（3.11–3.12）

將 2D 陣列傳給函式有三種方式（Fig. 3.31，p.103）：傳單一元素、**傳單一列**（如 `func(arr[1])`，退化成普通 1D 陣列傳遞）、或**傳整個 2D 陣列**（形參必須標明行數，如 `void display(int (*mat)[3])`）。

本章最重要的 C 記憶體觀念在於釐清**二維陣列絕不等於雙重指標 `int **ptr`**（p.105–107）：

> **原文引用（p.107）**
> "A 2D array is not equivalent to a double pointer. A 'pointer to pointer of T' cannot serve as a '2D array of T'. The 2D array is equivalent to a pointer to row of T, and this is very different from pointer to pointer of T."

書中特別對照了「加不加括號」造成的型別天壤之別（p.105–106）：

| 宣告寫法 | 型別意義 | 指標 `+ 1` 跨距 | 動態配置彈性（p.106） |
|---|---|---|---|
| `int *ptr[SIZE];` | **指標陣列**（Array of Pointers，可退化為 `int **`） | `sizeof(int *)` | `SIZE` 固定為列數，各列的行數可分別動態配置 |
| `int (*ptr)[SIZE];` | **指向陣列的指標**（Pointer to an Array，2D 陣列的正確指標型別） | `SIZE * sizeof(int)`（跳一整列） | `SIZE` 固定為行數，列數可動態配置 |

書中給出 2D 陣列存取的黃金等價式（p.106，修正原書第 3 項缺括號排印筆誤）：
```c
arr[i][j]  ==  (*(arr + i))[j]  ==  *((*(arr + i)) + j)  ==  *(arr[i] + j)
```
並指出評估 Row-Major 二維存取須掌握 4 項資訊：基底位址、元素型別大小、列索引、行索引（以及隱含在型別中的每列行數 `COLS`）。注意 `&arr[0][0]`、`arr[0]`、`arr`、`&arr[0]` 四者數值位址相同，但型別不同：`arr[0] + 1` 前進 1 格到 `arr[0][1]`，而 `arr + 1` 跳過一整列到 `arr[1][0]`（p.106）。

**要記住的觀點**：2D 陣列退化後是「指向整列的指標 `int (*)[COLS]`」，不是 `int **`；若硬把 2D 陣列當 `int **` 做兩次解參考，會把元素數值誤當位址而引發記憶體存取違規。

---

## 重點 9：多維陣列與三維指標存取（3.13–3.14）

多維陣列就是「陣列的陣列」——$n$ 維陣列 $m_1 \times m_2 \times \dots \times m_n$ 共有 $\prod m_i$ 個元素，透過 $n$ 個下標定位；實務上因記憶體需求隨維度倍增，很少超過三維（p.107–108）。

> **原文引用（p.107）**
> "A multi-dimensional array in simple terms is an array of arrays. As we have one index in a one-dimensional array, two indices in a two-dimensional array, in the same way, we have n indices in an n-dimensional array or multi-dimensional array."

以三維陣列 `int A[2][2][3]` 為例（Example 3.6，p.108），可視覺化為 **pages（頁）× rows（列）× columns（行）**（共 12 個元素）：
- **Row-Major**：逐頁展開，頁內逐列掃描（最右邊下標變化最快）
- **Column-Major**：逐頁展開，頁內逐行掃描
- **三維陣列指標（3.14，p.109–110）**：宣告為 `int (*parr)[2][2] = arr;`，元素存取等價式推廣為：
  ```c
  arr[i][j][k] == *(*(*(arr + i) + j) + k)
  ```

**要記住的觀點**：無論維度升到幾維，規則都完全遞歸統一——外層指標每次 `+ 1` 跳過整個內層子陣列，且解參考層數等於維度數。

---

## 重點 10：稀疏矩陣（Sparse Matrices）的 1D 壓縮與陣列應用（3.15–3.16）

當矩陣內絕大多數元素都是 `0` 時，稱為**稀疏矩陣（Sparse Matrix）**。直接用標準二維陣列儲存不只浪費大量記憶體，也會拖慢運算速度，因此應利用其結構壓縮，**只把非零元素映射到 1D 陣列中**（p.110–111）。

> **原文引用（p.110）**
> "Sparse matrix is a matrix that has large number of elements with a zero value. In order to efficiently utilize the memory, specialized algorithms and data structures that take advantage of the sparse structure should be used. If we apply the operations using standard matrix structures and algorithms to sparse matrices, then the execution will slow down and the matrix will consume large amount of memory. Sparse data can be easily compressed, which in turn can significantly reduce memory usage."

書中詳述三種結構化稀疏矩陣（Fig. 3.34–3.36，p.111，視覺對照見重點 6 圖表下半部）：

| 稀疏矩陣類型 | 零元素條件 | 非零元素分布與總數（$n \times n$） | 書中列出的 1D 映射方式 |
|---|---|---|---|
| **Lower-Triangular（下三角）** | $A_{i,j} = 0$（$i < j$） | 第 1 列 1 個…第 $n$ 列 $n$ 個，共 $\frac{n(n+1)}{2}$ 個 | Row-wise、Column-wise |
| **Upper-Triangular（上三角）** | $A_{i,j} = 0$（$i > j$） | 第 1 列 $n$ 個…第 $n$ 列 1 個，共 $\frac{n(n+1)}{2}$ 個 | Row-wise、Column-wise |
| **Tri-Diagonal（三對角）** | $A_{i,j} = 0$（$\|i - j\| > 1$） | 主對角線 $n$ 個（$i=j$）+ 下次對角 $n-1$ 個（$i=j+1$）+ 上次對角 $n-1$ 個（$i=j-1$），共 $3n - 2$ 個 | Row-wise、Column-wise、Diagonal-wise |

最後，3.16 節（p.111）總結陣列的四大應用：
1. 實作數學向量、矩陣與各類矩形表格
2. 資料庫中存放紀錄（records）的一維陣列
3. 作為**字串（strings）、堆疊（stacks）、佇列（queues）、堆積（heaps）、雜湊表（hash tables）**等進階資料結構的底層載體
4. 進行資料排序（升冪／降冪）

**要記住的觀點**：稀疏矩陣壓縮的核心思想是「不為已知為 0 的位置花記憶體」——只要零元素位置有幾何規律，就能把 $O(n^2)$ 空間壓縮到非零個數的 1D 陣列。

---

## 本章總結（原書收尾）

原書第 3 章末的 *Points to Remember*（p.112）將全章收斂為四條核心事實：

1. **一維本質**：陣列是連續存放的同型別集合，宣告須定型別、名稱與大小；陣列名稱指向首 byte，索引即是偏移量，存取全體須靠迴圈。
2. **多維本質**：C 把二維陣列視為一維陣列的陣列、$n$ 維陣列視為陣列的陣列，底層一律線性化為 Row-Major 或 Column-Major，並支撐矩陣轉置與四則運算。
3. **稀疏壓縮**：稀疏矩陣含大量零值，常見結構變體為下三角、上三角與三對角矩陣，可壓縮為 1D 陣列以節省記憶體。

> **原文引用（p.112）**
> "C considers a two-dimensional array as an array of one-dimensional arrays."
> "Multi-dimensional arrays can be stored in either row major order or column major order."

---

## 精選習題／思考題

- **Review Question 8、9 & 13**（p.112）：手算一維陣列 `arr[35]`、Row-Major 二維陣列 `Marks[8][5]` 與 Column-Major 二維陣列 `arr[8][5]` 的實際記憶體位址（練熟基底位址與跨距公式）。
- **Review Question 14**（p.112–113）：給定已排序的名字陣列 `Name[0..6]`，計算插入 `Andrew` 與刪除 `Esha` 分別需要搬移幾個元素（直接檢驗中間插刪的搬移量）。
- **Review Question 6 & 11**（p.112）：說明如何以指標存取二維陣列，並比較指標陣列（array of pointers）與二維陣列指標的差異。
- **Programming Exercises 18–20**（p.113）：撰寫 `isUpperTriangular`、`isLowerTriangular`、`isSymmetric` 函式判定方陣結構（留意 C 傳 2D 陣列時第二維不可省略的語法細節）。
- **Programming Exercise 24**（p.113）：從長度 $n$ 的整數陣列中刪除所有重複項目（綜合走訪與左移刪除操作）。

---

## 我的整理：本章帶走的 4 句話

1. **連續記憶體決定了陣列的一切優缺點**：因為每格等寬又相鄰，隨機存取只要一次位址算術 $O(1)$；也正因相鄰，中間插入或刪除平均得搬動一半元素。
2. **搬移方向防覆蓋，雙指標歸併不回頭**：中間插入要「由後往前右移」，中間刪除要「由前往後左移覆寫」；兩個已排序陣列合併靠雙指標各掃一遍完成。
3. **多維只是視角，記憶體永遠是一維**：C 採 Row-Major 逐列攤平，2D 陣列傳參或取指標時退化為「指向整列的指標 `int (*)[COLS]`」，絕不可與雙重指標 `int **` 混用。
4. **善用結構省空間**：當矩陣充滿規律的零元素（下三角、上三角、三對角），把非零值壓縮進 1D 陣列即可大幅減少空間與時間浪費。

---

## 知識樹定位與對應

- **知識樹位置**：[Ch.1 Introduction to C](ch01-introduction-to-c.md) + [Ch.2 Introduction to Data Structures and Algorithms](ch02-intro-ds-algo.md) → **本章 `Ch.3 Arrays`** → [Ch.4 Strings](ch04-strings.md)、[Ch.6 Linked Lists](ch06-linked-lists.md)（為解決固定大小與中間插刪搬移而生）、[Ch.7 Stacks](ch07-stacks.md) / [Ch.8 Queues](ch08-queues.md) / [Ch.12 Heaps](ch12-heaps.md)（陣列實作載體）、[Ch.14 Searching and Sorting](ch14-searching-and-sorting.md)
- **另一本書對應**：[CLRS 第 10 章 Elementary Data Structures](../clrs/ch10-elementary-data-structures.md)
  - **關鍵差異**：Thareja 花完整一章詳解 C 語言的 1D/2D/3D 記憶體定址公式、Row/Column-Major、`int (*)[N]` vs. `int **` 型別陷阱與三角／三對角稀疏矩陣壓縮；CLRS 第 10 章僅於 10.1 簡短介紹陣列與矩陣配置作為堆疊與佇列的底層載體，並將動態陣列擴容的攤還分析放在第 16 章（Amortized Analysis）。
- **本專案實作對應**：[03-array/README.md](../../03-array/README.md)（涵蓋動態陣列 `Vec` 實作、已排序陣列合併、Row-Major 索引、矩陣轉置與乘法、通用稀疏矩陣 Triplet 表示法與 5 題 LeetCode 題解）
