# 第 14 章：Searching and Sorting（搜尋與排序）

> 對應原書 p.424–463（PDF p.438–477，換算：`PDF 頁 = 書頁 + 14`）｜**完整版**

## 這章在幹嘛

這章系統整理電腦科學中最常見的兩大基本操作——**搜尋（Searching）**與**排序（Sorting）**，回答兩個核心問題：**如何根據資料的排列狀態選擇最省比較次數的搜尋策略？以及面對不同規模、記憶體限制與資料型別，該選哪種排序演算法？**

整章的骨架分成前後兩大主軸：

1. **搜尋演算法（14.1–14.5）**：從無序陣列的 **Linear Search** 出發，進入有序陣列的 **Binary Search**、**Interpolation Search**、**Jump Search** 與 **Fibonacci Search**
2. **排序基礎與 $O(n^2)$ 內部排序（14.6–14.9）**：界定內部／外部排序、多鍵排序與穩定性指標，並拆解 **Bubble**、**Insertion**、**Selection Sort**
3. **進階內部排序與總比較（14.10–14.16）**：涵蓋分治法的 **Merge Sort** 與 **Quick Sort**、非比較線性的 **Radix Sort**、結合前章樹結構的 **Heap Sort** 與 **Tree Sort**、縮小增量的 **Shell Sort**，最後以 Table 14.1 橫向比較
4. **外部排序（14.17）**：當資料量遠超 RAM 容量時，如何透過分塊排序與 $K$-way Merge 完成磁碟檔案排序

---

## 重點 1：搜尋演算法基礎——Linear Search 與 Binary Search

**搜尋（Searching）** 是判斷某目標值 `VAL` 是否存在於陣列中並回報其位置：找到稱為 **successful search**，找不到則為 **unsuccessful search**（p.424）。演算法的選擇完全取決於資料是否已排序。

> **原文引用（p.424）**
> "Searching means to find whether a particular value is present in an array or not. If the value is present in the array, then searching is said to be successful and the searching process gives the location of that value in the array. However, if the value is not present in the array, the searching process displays an appropriate message and in this case searching is said to be unsuccessful."

### Linear Search（線性／循序搜尋，14.2，p.424–426）
- 又稱 **sequential search**，適用於**未排序陣列**，由頭到尾逐一與 `VAL` 比對。
- **複雜度**：最佳情況 $O(1)$（目標在第一個位置，只需 1 次比較）；最壞情況 $O(n)$（目標在最末或不存在，需 $n$ 次比較）。若資料已排序可提早終止以改善效能。

> **原文引用（p.425）**
> "Linear search executes in O(n) time where n is the number of elements in the array. Obviously, the best case of linear search is when VAL is equal to the first element of the array. In this case, only one comparison will be made. Likewise, the worst case will happen when either VAL is not present in the array or it is equal to the last element of the array."

### Binary Search（二元搜尋，14.3，p.426–428）
- 適用於**已排序陣列**（書中比喻為翻查電話簿或字典：先從中間翻開，再決定往前半或後半找）。
- 維護區間端點 `BEG`、`END`，每步計算 `MID = (BEG + END) / 2`：若 `A[MID] == VAL` 即命中；若 `A[MID] > VAL` 則縮右界 `END = MID - 1`；否則縮左界 `BEG = MID + 1`。當 `BEG > END` 時搜尋失敗。
- **複雜度直覺**：每次比較都將候選區間減半，設總比較次數為 $f(n)$，滿足 $2^{f(n)} > n$，故 $f(n) = \log_2 n$，時間複雜度為 **$O(\log n)$**（p.427）。

```text
BINARY_SEARCH(A, lower_bound, upper_bound, VAL):
    BEG = lower_bound; END = upper_bound; POS = -1
    while BEG <= END:
        MID = (BEG + END) / 2
        if A[MID] == VAL:
            POS = MID; break
        else if A[MID] > VAL:
            END = MID - 1
        else:
            BEG = MID + 1
```

**要記住的觀點**：無序資料只能 $O(n)$ 線性掃描；只要陣列有序，二元搜尋靠「每步砍半」把比較次數壓到 $O(\log n)$。

---

## 重點 2：進階有序搜尋——Interpolation、Jump 與 Fibonacci Search

除了對半切的二元搜尋，本書 14.4–14.5 介紹三種針對不同資料分布與存取成本的有序搜尋策略：

![有序陣列的三大搜尋策略對照](images/ch14-search-strategies.png)

### 1. Interpolation Search（內插搜尋／外推搜尋，14.4，p.428–430）
- 類比在電話簿找 `"Bharat"`：不會從正中間翻，而是依字母位置直接翻向最左側。
- 每步根據端點數值比例估計目標落點：
  $$\text{MID} = \text{LOW} + (\text{HIGH} - \text{LOW}) \times \frac{\text{VAL} - A[\text{LOW}]}{A[\text{HIGH}] - A[\text{LOW}]}$$
- **複雜度**：資料**均勻分布（average case）**時約需 **$O(\log(\log n))$** 次比較；但在**最壞情況**（元素呈指數遞增）下會退化至 **$O(n)$**。

> **原文引用（p.429）**
> "When n elements of a list to be sorted are uniformly distributed (average case), interpolation search makes about log(log n) comparisons. However, in the worst case, that is when the elements increase exponentially, the algorithm can make up to O(n) comparisons."

（勘誤備註：原書 Fig. 14.4(b) 圖說誤植為與 (a) 相同的「divides the list into two equal halves」；Programming Example 3 的 C 程式計算 `(val - a[low]) / (a[high] - a[low])` 採整數除法，實作時應先乘再除或轉浮點數。）

### 2. Jump Search（跳躍搜尋／區塊搜尋，14.5，p.430–433）
- 以固定步長 $k$ 向前跳躍檢查元素，直到遇到大於 `VAL` 的元素以鎖定區間邊界，再於該區塊內做線性搜尋。
- **最佳步長與複雜度**：取 $k = \sqrt{n}$，時間複雜度為 **$O(\sqrt{n})$**。書中舉例：在 1,000 個有序元素中找 674，線性搜尋要 674 步，Jump Search 僅需 44 步；若對大區塊再遞迴套用 Jump Search，複雜度會趨近對數級（p.431–432）。
- **相對 Binary Search 的優勢**：當資料結構**往回跳比往前跳慢**時，Jump Search 最多只回頭掃描一次，表現反而更佳。

> **原文引用（p.431）**
> "In such cases, jump search performs better as we have to move little backward that too only once. Hence, when jumping back is slower than jumping forward, the jump search algorithm always performs better."

（勘誤備註：原書 Fig. 14.5 與 Programming Example 4 的跳躍迴圈未將檢查索引累進 `step`，實作時應以 `step` 步長推進邊界索引。）

### 3. Fibonacci Search（費氏搜尋，p.433）
- 由 Kiefer 於 1953 年提出，同樣對有序串列採用分治法，複雜度為 **$O(\log n)$**。不同於 Binary Search 每次對半除 2，它透過**減去費氏數列（Fibonacci number）**來縮減索引區間，優點是**比較分散度（comparison dispersion）較低**。

> **原文引用（p.433）**
> "However, unlike the binary search algorithm, Fibonacci search does not divide the list into two equal halves rather it subtracts a Fibonacci number from the index to reduce the size of the list to be searched. So, the key advantage of Fibonacci search over binary search is that comparison dispersion is low."

**要記住的觀點**：有序搜尋並非只有 Binary Search——資料均勻分布可賭 Interpolation 的 $O(\log\log n)$，回跳代價高則考慮 Jump Search 的 $O(\sqrt{n})$。

---

## 重點 3：排序的分類、多鍵排序與實務評估指標

**排序（Sorting）** 是將元素依數值、字典序或自訂順序排列，同時也是加速搜尋與合併演算法的前提（p.433）。

> **原文引用（p.433）**
> "A sorting algorithm is defined as an algorithm that puts the elements of a list in a certain order, which can be either numerical order, lexicographical order, or any user-defined order. Efficient sorting algorithms are widely used to optimize the use of other algorithms like search and merge algorithms which require sorted lists to work correctly."

本書 14.6 節（p.433–434）建立評估所有排序演算法的共同語言：
- **內部排序 vs. 外部排序**：**Internal sorting** 處理可全部載入主記憶體（RAM）的資料；**External sorting** 處理資料量過大、必須存放於檔案／磁碟的資料。
- **多鍵排序（Sorting on Multiple Keys，14.6.1）**：單一鍵值不足以區分記錄時，會依序定義 **primary sort key**、**secondary sort key** 等（例如員工名冊先按 `Department` 排，同部門內再按 `Name` 字母序排）。
- **六大實務評估指標（14.6.2）**：排序鍵比較次數、記錄搬移次數、最佳／最壞／平均效能，以及**穩定性（Stability）**——相等鍵值的記錄在排序後是否維持原本的相對順序。

> **原文引用（p.434）**
> "Stability of the sorting algorithm where stability means that equivalent elements or records retain their relative positions even after sorting is done"

**要記住的觀點**：比較排序演算法不能只看大 O 複雜度，實務上還必須同時權衡「比較次數、資料搬移成本與穩定性」。

---

## 重點 4：基礎 $O(n^2)$ 排序（上）——Bubble Sort 與提早終止優化

**Bubble Sort（氣泡排序，14.7，p.434–438）** 反覆比較**相鄰元素對**，若前大於後就交換，使每一趟（pass）都能將未排序區間的最大值「浮」到尾端正確位置。

> **原文引用（p.435）**
> "In bubble sorting, consecutive adjacent pairs of elements in the array are compared with each other. If the element at the lower index is greater than the element at the higher index, the two elements are interchanged so that the element is placed before the bigger one. This process will continue till the list of unsorted elements exhausts."

- **原始版本複雜度**：共需 $n-1$ 趟，第 1 趟做 $n-1$ 次比較、第 2 趟 $n-2$ 次……總比較次數為 $(n-1) + (n-2) + \dots + 1 = \frac{n(n-1)}{2} = O(n^2)$，**所有情況皆為 $O(n^2)$**（p.437）。
- **提早終止優化（Bubble Sort Optimization，p.437–438）**：若陣列原本就有序，或跑了 2–3 趟就已排好，後續趟次純屬浪費。在每趟開始前設旗標 `flag = 0`，發生交換才改為 `1`；若整趟結束 `flag` 仍為 `0` 表示已完全有序，直接提早結束。

```c
// 依原書 p.438 文字說明修正 flag 重設位置（原書程式碼漏放於外層迴圈內）
for (i = 0; i < n; i++) {
    flag = 0;
    for (j = 0; j < n - i - 1; j++) {
        if (arr[j] > arr[j + 1]) {
            flag = 1;
            swap(arr[j], arr[j + 1]);
        }
    }
    if (flag == 0) return;
}
```

> **原文引用（p.438）**
> "In the best case, when the array is already sorted, the optimized bubble sort will take O(n) time. In the worst case, when all the passes are performed, the algorithm will perform slower than the original algorithm. In average case also, the performance will see an improvement. Compare it with the complexity of original bubble sort algorithm which takes O(n2) in all the cases."

**要記住的觀點**：Bubble Sort 靠相鄰交換讓最大值逐趟沉底；加上「無交換即提早結束」的旗標後，最佳情況可由 $O(n^2)$ 降為 $O(n)$。

---

## 重點 5：基礎 $O(n^2)$ 排序（下）——Insertion Sort 與 Selection Sort

### Insertion Sort（插入排序，14.8，p.438–440）
- 如同玩橋牌時逐張理牌：將陣列分為「已排序區（初始僅 `A[0]`）」與「未排序區」，每趟取出未排序區首元素 `TEMP = ARR[K]`，向左掃描並把大於它的元素逐格右移，騰出空位插入。

> **原文引用（p.438）**
> "The main idea behind insertion sort is that it inserts each item into its proper place in the final list. To save memory, most implementations of the insertion sort algorithm work by moving the current data element past the already sorted values and repeatedly interchanging it with the preceding value until it is in its correct place."

- **複雜度**：**最佳情況 $O(n)$**（已排序，每趟只比 1 次）；**最壞情況 $O(n^2)$**（完全逆序）；**平均情況 $O(n^2)$**（第 $K$ 趟平均至少做 $(K-1)/2$ 次比較）。
- **五大優勢（p.440）**：實作簡單、對小資料或「幾乎已排序」資料極快、僅需 $O(1)$ 額外空間、具備 **online（線上）** 特性（可邊接收新元素邊排序），且比 Bubble Sort 快兩倍以上、比 Selection Sort 快近 40%。

### Selection Sort（選擇排序，14.9，p.440–443）
- 每趟掃描未排序子陣列，找出**最小值位置 `POS`**，與該區間首位 `ARR[K]` 交換一次，逐步把前端固定為有序區。
- **複雜度**：演算法行為**與輸入原始順序無關**，無論最佳或最壞都要做 $(n-1) + (n-2) + \dots + 1 = \frac{n(n-1)}{2} = O(n^2)$ 次比較（p.441–442）。
- **獨特優勢**：每趟最多只交換一次記錄（搬移成本低），且比 Bubble Sort 有效率 60%。

> **原文引用（p.441）**
> "Selection sort is generally used for sorting files with very large objects (records) and small keys."

**要記住的觀點**：三種基礎 $O(n^2)$ 排序中，Insertion Sort 最適合小規模或近乎有序的資料（且支援 online）；Selection Sort 則在「記錄很大、搬移昂貴」時具優勢。

---

## 重點 6：分治排序（上）——Merge Sort 的分割與雙指標合併

**Merge Sort（合併排序，14.10，p.443–446）** 採用標準的 **Divide, Conquer, and Combine（分、治、合）** 典範：
1. **Divide**：若陣列長度為 0 或 1 則已有序；否則切半成兩個大小約 $n/2$ 的子陣列。
2. **Conquer**：遞迴對左右兩個子陣列呼叫 Merge Sort。
3. **Combine**：呼叫 `MERGE` 將兩個已排序子陣列合併回單一有序陣列。

核心骨架（整理自 Fig. 14.9，p.444–445）：

```text
MERGE_SORT(ARR, BEG, END):
    if BEG < END:
        MID = (BEG + END) / 2
        MERGE_SORT(ARR, BEG, MID)
        MERGE_SORT(ARR, MID + 1, END)
        MERGE(ARR, BEG, MID, END)

MERGE(ARR, BEG, MID, END):
    I = BEG; J = MID + 1; INDEX = BEG
    while I <= MID and J <= END:
        if ARR[I] < ARR[J]: TEMP[INDEX++] = ARR[I++]
        else:               TEMP[INDEX++] = ARR[J++]
    // 補抄左半或右半剩餘元素進 TEMP，最後寫回 ARR[BEG..INDEX-1]
```

- **直覺與取捨**：排序小陣列步數少，且「合併兩條已排序串列」只需雙指標線性掃過一趟即可完成。無論平均或最壞情況都穩定維持 **$O(n \log n)$**，代價是必須額外配置 **$O(n)$ 輔助空間**給暫存陣列 `TEMP`。

> **原文引用（p.445）**
> "The running time of merge sort in the average case and the worst case can be given as O(n log n). Although merge sort has an optimal time complexity, it needs an additional space of O(n) for the temporary array TEMP."

**要記住的觀點**：Merge Sort 用 $O(n)$ 的額外空間，換取最壞情況也絕不退化的 $O(n \log n)$ 穩定時間保證。

---

## 重點 7：分治排序（下）——Quick Sort 的雙向交替 Partition

**Quick Sort（快速排序，14.11，p.446–450）** 由 C. A. R. Hoare 提出，又稱 **partition exchange sort**，同樣採分治法，但把關鍵工作放在**分割（Partition）**階段：選出一個基準值 **pivot**，重排陣列使小於 pivot 的都在左側、大於 pivot 的都在右側，此時 pivot 已落於最終位置，再遞迴排序左右子陣列。

> **原文引用（p.446）**
> "Quick sort is a widely used sorting algorithm developed by C. A. R. Hoare that makes O(n log n) comparisons in the average case to sort an array of n elements. However, in the worst case, it has a quadratic running time given as O(n2). Basically, the quick sort algorithm is faster than other O(n log n) algorithms, because its efficient implementation can minimize the probability of requiring quadratic time. Quick sort is also known as partition exchange sort."

本書採用的 `PARTITION`（Fig. 14.10，p.447–448）以**最左元素作為 pivot**，維護 `loc`、`left`、`right` 三個指標做**雙向交替掃描**：
1. 初始 `loc = left = beg`，`right = end`。
2. **右→左掃描**：`right` 持續左移直到找到 `a[loc] > a[right]`（或 `right == loc` 結束）；若找到違規值則交換並令 `loc = right`，轉交左側掃描。
3. **左→右掃描**：`left` 持續右移直到找到 `a[loc] < a[left]`（或 `left == loc` 結束）；若找到違規值則交換並令 `loc = left`，再轉回右側掃描，如此往復直到指標與 `loc` 重合。

![Quick Sort 雙向交替 Partition 逐步追蹤](images/ch14-quicksort-partition.png)

- **複雜度直覺（p.449）**：單趟 `PARTITION` 掃過陣列一次耗時 $O(n)$。若每次近乎對半切分，遞迴樹深度為 $O(\log n)$，總時間為 **$O(n \log n)$**；但當輸入**已排序（升序或降序）又固定選最左元素當 pivot** 時，每次切分極度偏斜，退化為 **$O(n^2)$**。實務上常採**隨機選擇 pivot**（randomized quick sort）來避免最壞切分（原書 p.449 稱隨機版 "always has an algorithmic complexity of $O(n \log n)$"，嚴謹意義上是指期望時間複雜度為 $O(n \log n)$）。

> **原文引用（p.449）**
> "Practically, the efficiency of quick sort depends on the element which is chosen as the pivot. Its worst-case efficiency is given as O(n2). The worst case occurs when the array is already sorted (either in ascending or descending order) and the left-most element is chosen as the pivot."

**要記住的觀點**：Quick Sort 的核心引擎是 $O(n)$ 就地 `PARTITION`；只要 pivot 選得好（避免已排序陣列固定選端點），就能在實務上成為最快的排序法之一。

---

## 重點 8：非比較線性排序——Radix Sort（Bucket Sort）

**Radix Sort（基數排序，14.12，p.450–453）** 是一種針對整數或固定字母表字串的**線性時間排序**（本書亦稱之為 bucket sort）。它不做兩兩大小比較，而是把元素分配進對應**桶子（buckets）**：十進位整數用 10 個桶（`0`–`9`），英文字母用 26 個桶，英數字串則至少 40 個桶。

> **原文引用（p.450）**
> "When radix sort is used on integers, sorting is done on each of the digits in the number. The sorting procedure proceeds by sorting the least significant to the most significant digit."

- **運作流程（LSD，由個位數排到最高位，Example 14.7，p.451–452）**：先找出最大值決定位數 `NOP`；第 1 趟按個位數丟進 `0`–`9` 號桶，再按桶號順序收集回陣列；第 2 趟按十位數分桶收集；第 3 趟按百位數分桶收集，全部跑完即完成排序。
- **複雜度**：設有 $n$ 個數字、最大數有 $k$ 位數，共執行 $k$ 趟、每趟處理 $n$ 個元素，總時間為 **$O(kn)$**；當資料範圍／位數 $k$ 有限時，漸近時間即為 **$O(n)$**（p.452）。
- **兩大取捨（p.452）**：① 需要額外桶子空間；② **高度綁定資料表示法（位數或字母）**，無法像比較排序一樣通用。

> **原文引用（p.452）**
> "Another drawback of radix sort is that the algorithm is dependent on digits or letters. This feature compromises with the flexibility to sort input of any data type. For every different data type, the algorithm has to be rewritten. Even if the sorting order changes, the algorithm has to be rewritten."

**要記住的觀點**：Radix Sort 靠「由低位到高位逐位分桶」突破比較排序的限制，達成 $O(kn)$ 線性時間，但代價是空間開銷與喪失型別通用性。

---

## 重點 9：樹與堆積排序——Heap Sort 與 Tree Sort

這兩節直接把前面第 10 章（BST）與第 12 章（Binary Heap）的樹結構轉化為排序演算法：

### Heap Sort（堆積排序／錦標賽排序，14.13，p.454–455）
- 又稱 **tournament sort**，分兩階段完成：
  1. **Phase 1（建堆）**：將陣列 $n$ 個元素逐一插入建立 max-heap（呼叫 `RestoreHeapUp`）。因完全二元樹高度不超過 $\log m$，總比較次數 $g(n) \le n \log n \Rightarrow O(n \log n)$。
  2. **Phase 2（反覆刪根）**：把最大值根節點與堆尾交換，堆大小減 1 後執行下沉（`RestoreHeapDown`）。每次下沉一格最多 4 次比較，刪除 $n$ 次的總比較次數 $h(n) \le 4n \log n \Rightarrow O(n \log n)$。
- 兩階段相加，**最壞情況時間複雜度為 $O(n \log n)$**。

> **原文引用（p.454）**
> "In a max heap, we know that the largest value in H is always present at the root node. So in phase 2, when the root element is deleted, we are actually collecting the elements of ARR in decreasing order."

（勘誤備註：原書 Fig. 14.12 Step 2 誤植為 `SET N = N + 1`，應為 `N - 1`；Programming Example 11 末行漏印 `=` 應為 `Heap[j/2] = val;`；另 p.454 文字稱 Heap Sort 為 "stable"，依標準定義堆積排序因長距離交換實為**不穩定**排序。）

### Tree Sort（樹排序，14.15，p.458–459）
- **步驟**：先將所有待排數字逐一插入一棵 **Binary Search Tree（BST）**，再做一次 **in-order traversal（中序走訪）** 即可直接按升序輸出。

> **原文引用（p.458）**
> "A tree sort is a sorting algorithm that sorts numbers by making use of the properties of binary search tree (discussed in Chapter 10). The algorithm first builds a binary search tree using the numbers to be sorted and then does an in-order traversal so that the numbers are retrieved in a sorted order."

- **複雜度對照（p.458）**：
  - **最佳情況**：建平衡樹 $O(n \log n)$ + 中序走訪 $O(n)$ = **$O(n \log n)$**。
  - **最壞情況**：輸入已排序導致 BST 退化成斜曲鏈結串列，建樹 $O(n^2)$ + 走訪 $O(n)$ = **$O(n^2)$**（改用自平衡 BST 可改善最壞情況）。

**要記住的觀點**：Heap Sort 靠完全二元樹鎖死最壞 $O(n \log n)$；Tree Sort 則是「建 BST + 中序走訪」，若不用自平衡樹會在已排序輸入退化為 $O(n^2)$。

---

## 重點 10：縮小增量排序——Shell Sort 的分欄插入直覺

**Shell Sort（希爾排序，14.14，p.456–458）** 由 Donald Shell 於 1959 年發明，是 **Insertion Sort 的廣義化改良**。它直指 Insertion Sort 的兩面性：對「幾乎有序」的資料極快，但平時每次只能把元素移動 1 格，若最小值落在陣列最末端就得花 $O(n)$ 步慢慢搬移。

> **原文引用（p.456）**
> "Shell sort is considered an improvement over insertion sort as it compares elements separated by a gap of several positions. This enables the element to take bigger steps towards its expected position. In Shell sort, elements are sorted in multiple passes and in each pass, data are taken with smaller and smaller gap sizes. However, the last step of shell sort is a plain insertion sort. But by the time we reach the last step, the elements are already ‘almost sorted’, and hence it provides good performance."

- **視覺化直覺（p.456–457）**：想像把陣列排成一張多欄表格（欄數即 `gap_size`），對**每一欄獨立做排序**；接著不斷減少欄數（書中採 `gap_size = (gap_size + 1) / 2` 逐趟折半），直到最後剩 **1 欄**（等同標準插入排序）——此時元素早已大致就位，最後一趟只需極少移動。全程皆為**就地排序（in-place）**，原書 Table 14.1 列出其最壞複雜度為 **$O(n \log^2 n)$**。

（勘誤備註：原書 Fig. 14.13 與 Programming Example 12 在交換後誤寫 `FLAG = 0`，應為 `FLAG = 1` 以確保發生交換時繼續迴圈；且 Fig. 14.13 升序比較符號誤寫為 `>`。）

**要記住的觀點**：Shell Sort 先用大步長把遙遠的錯位元素「大步跳回正確方向」，最後再交給步長為 1 的插入排序輕鬆收尾。

---

## 重點 11：內部排序演算法複雜度總對照（Table 14.1）

原書 14.16 節將本章介紹的主要排序演算法整理為 **Table 14.1**（照抄自 p.460）：

| Algorithm（演算法） | Average Case（平均情況） | Worst Case（最壞情況） |
|---|---|---|
| Bubble sort | $O(n^2)$ | $O(n^2)$ |
| Bucket sort（書中指 Radix / Bucket） | $O(n \cdot k)$ | $O(n^2 \cdot k)$ |
| Selection sort | $O(n^2)$ | $O(n^2)$ |
| Insertion sort | $O(n^2)$ | $O(n^2)$ |
| Shell sort | – | $O(n \log^2 n)$ |
| Merge sort | $O(n \log n)$ | $O(n \log n)$ |
| Heap sort | $O(n \log n)$ | $O(n \log n)$ |
| Quick sort | $O(n \log n)$ | $O(n^2)$ |

（註：上表忠實呈現原書 Table 14.1；書中未將 Tree Sort 納入此表，但 14.15 節正文給出最佳 $O(n \log n)$、最壞 $O(n^2)$；另表內 Bucket sort 最壞標為 $O(n^2 \cdot k)$，與 14.12 節整數 Radix Sort 的 $O(kn)$ 略有表述差異，閱讀時應區分一般桶排序與固定基底的基數排序。）

**要記住的觀點**：小規模或近有序選 Insertion，要求最壞 $O(n \log n)$ 且省空間選 Heap（空間充裕選 Merge），一般綜合速度最快選 Quick Sort。

---

## 重點 12：海量資料的解法——External Merge Sort（外部排序）

當待排資料大到無法一次塞進 RAM 時，必須借助較慢的磁碟或磁帶執行 **External Sorting（外部排序，14.17，p.460–461）**。

> **原文引用（p.460）**
> "External sorting is a sorting technique that can handle massive amounts of data. It is usually applied when the data being sorted does not fit into the main memory (RAM) and, therefore, a slower memory (usually a magnetic disk or even a magnetic tape) needs to be used."

- **核心範例（Example 14.9：用 100 MB RAM 排 700 MB 資料，p.460）**：
  1. **分塊內部排序（Run Generation）**：每次讀 100 MB 進 RAM，用 Quick Sort 等內部排序排好寫回磁碟；重複 7 次，得到 7 個已排序的 **chunks（run lists）**。
  2. **$K$-way Merge（多路合併）**：從 7 個已排序區塊各讀前 10 MB 進 RAM 作為 **7 個 Input Buffers**（共佔 70 MB），剩餘 30 MB 當作 **Output Buffer**。反覆取 7 路最小元素寫入 Output Buffer——輸出緩衝區滿就刷回最終磁碟檔，任一輸入緩衝區空就從對應區塊再補讀 10 MB，直到所有區塊耗盡。
- **廣義化與多趟合併（p.460–461）**：若資料為可用 RAM 的 $K$ 倍，則產生 $K$ 個 run lists 並配置 $K$ 個輸入緩衝區與 1 個輸出緩衝區；當 $K$ 極大時採 **multi-pass merge**（分批先合併前半與後半，再做最終合併），趟數取決於資料／RAM 比值與磁碟傳輸率、尋道時間。
- **典型應用（p.461）**：用交易檔更新主檔（如員工資料異動）、資料庫的 **Projection** 與 **Join** 運算，以及**移除重複記錄**。

**要記住的觀點**：外部排序把「超出記憶體的單一大問題」拆解為「記憶體內分塊排序 + 磁碟串流 $K$-way 緩衝合併」。

---

## 本章總結（原書收尾）

第 14 章末的 *Points to Remember*（p.461）提煉出全章記憶架構：
1. **搜尋四法**：Linear Search 逐一比對；Binary Search 折半比較中點；Interpolation Search 依端點值比例推估落點；Jump Search 先跨區塊跳躍鎖定邊界再線性搜尋。
2. **排序兩大類**：內部排序在記憶體中進行，外部排序針對檔案資料進行。
3. **九種內部排序一句話辨識**：Bubble（相鄰交換）、Insertion（往前插進有序區）、Selection（反覆選最小值放前端）、Merge（分治合併 $O(n \log n)$）、Quick（選 pivot 分區交換）、Radix（按位分桶線性排）、Heap（建堆 + 反覆刪根）、Shell（縮小步長改良插入）、Tree（建 BST + 中序走訪）。

> **原文引用（p.461）**
> "Internal sorting deals with sorting the data stored in the memory, whereas external sorting deals with sorting the data stored in files."

---

## 精選習題／思考題

- **Review Question 1**（p.462）：各種搜尋陣列元素的技術分別在什麼情境下該優先選用？
- **Review Question 3 & 6**（p.462）：有哪些排序技術？哪一種擁有最好的最壞情況複雜度？並比較 Heap Sort 與 Quick Sort。
- **Review Question 7**（p.462）：為何 Quick Sort 在特定情境下會退化為二次時間 $O(n^2)$？請說明理由。
- **Review Question 10–12**（p.462）：給定原始數列與執行兩趟（two passes）後的中間狀態（如 `45, 1, 27, 36, 54, 90` 變成 `1, 27, 45, 36, 54, 90`），反推所使用的是哪一種排序演算法。（極佳的演算法不變量檢核題）
- **True or False 6 & 7**（p.463）：判斷「Quick Sort 最壞複雜度是 $O(n \log n)$」（False）與「Heap Sort 是有效率且穩定的排序演算法」（注意本書正文與標準定義的差異）。

---

## 我的整理：本章帶走的 5 句話

1. **資料是否有序決定搜尋複雜度階梯**：無序只能 $O(n)$ 線性找；有序則依資料分布與硬體存取特性，在 Binary $O(\log n)$、Interpolation $O(\log\log n)$、Jump $O(\sqrt{n})$ 間取捨。
2. **基礎 $O(n^2)$ 排序各有小眾主場**：Insertion Sort 適合小陣列、近乎有序或線上輸入；Selection Sort 搬移次數最少；Bubble Sort 僅在教學與加旗標檢測有序時具價值。
3. **$O(n \log n)$ 比較排序的鐵三角取捨**：Merge Sort 最壞穩且穩定但吃 $O(n)$ 空間；Quick Sort 就地且平均最快但怕壞 pivot 退化為 $O(n^2)$；Heap Sort 就地且鎖死最壞 $O(n \log n)$ 但不穩定。
4. **想突破比較排序下界就得利用資料結構特徵**：Radix Sort 靠固定基底逐位分桶換得 $O(kn)$ 線性時間，代價是額外桶空間與放棄型別通用性。
5. **跨出 RAM 邊界靠「分塊 + $K$-way 串流合併」**：External Merge Sort 把受限 RAM 切成 $K$ 個輸入緩衝區與 1 個輸出緩衝區，讓磁碟海量排序與資料庫 Join／去重成為可能。

---

## 知識樹定位與對應

- **知識樹位置**：`Ch.2 複雜度分析` + `Ch.3 Arrays` + `Ch.10 BST` + `Ch.12 Heaps` → **本章 `Ch.14 Searching and Sorting`** → `Ch.15 Hashing and Collision（以雜湊把平均搜尋壓到 O(1)）` + `Ch.16 Files（檔案與外部存取）`
- **另一本書對應**：
  - [CLRS 第 2 章 Getting Started](../clrs/ch02-getting-started.md)（Insertion Sort、Merge Sort 的 Loop Invariant 正確性證明與分治分析）
  - [CLRS 第 6 章 Heapsort](../clrs/ch06-heapsort.md)（CLRS 用 $O(n)$ 由下而上 `BUILD-MAX-HEAP`，不同於 Thareja 的 $O(n \log n)$ 逐一插入建堆）
  - [CLRS 第 7 章 Quicksort](../clrs/ch07-quicksort.md)（CLRS 主採單向掃描的 Lomuto `PARTITION` 並做期望時間機率分析，Thareja 採雙向 `loc/left/right` 交替 Partition）
  - [CLRS 第 8 章 Sorting in Linear Time](../clrs/ch08-sorting-in-linear-time.md)（CLRS 給出比較排序 $\Omega(n \log n)$ 決策樹下界證明，並嚴格區分 Counting Sort、Radix Sort 與 Bucket Sort）
- **本專案實作對應**：
  - [09-binary-search/README.md](../../09-binary-search/README.md)（二元搜尋與邊界模板）
  - [10-insertion-sort/README.md](../../10-insertion-sort/README.md)（插入排序與基礎排序實作）
  - [11-merge-sort/README.md](../../11-merge-sort/README.md)（合併排序實作）
  - [12-quick-sort/README.md](../../12-quick-sort/README.md)（快速排序與分區實作）
  - [13-heap/README.md](../../13-heap/README.md)（二元堆積與堆積排序）
  - [14-linear-sort/README.md](../../14-linear-sort/README.md)（線性時間排序：Counting / Radix / Bucket Sort）
