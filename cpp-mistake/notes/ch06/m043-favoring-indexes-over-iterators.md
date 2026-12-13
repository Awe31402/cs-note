# Mistake 43：偏好使用索引而非迭代器（Favoring indexes over iterators）

> 原書：Ch6 §6.8（Part 2 Transitional C++ ／ 第 6 章 Better premodern C++）｜分類：有效性（effectiveness）／效能（performance）｜最低標準：C++98（現代簡化：range-based `for` 與 `auto` 為 C++11）

從 C 語言帶來的 `for (int i = 0; i < size; ++i)` 肌肉記憶，不只讓你在傳遞陣列長度時極容易寫出「差一錯誤（off-by-one）」（少算最後一筆或越界讀取），更會把你的程式碼死死綁在支援隨機存取的陣列或 `std::vector` 上——哪天需求需要去重換成 `std::set` 或頻繁中間插入換成 `std::list`，整份用 `c[i]` 寫的迴圈就得全部重寫。

---

## 1. 基本概念

- **迭代器（iterator）**：STL 為所有容器提供的統一存取抽象層，把「怎麼走到下一個元素」藏在 `++it` 與 `*it` 背後，以左閉右開區間 `[begin(), end())` 表達容器起點與終點。不論底層是連續記憶體（`vector`）、雙向鏈結串列（`list`）還是紅黑樹（`set`/`map`），遍歷語法完全一致。
- **差一錯誤（off-by-one error）**：使用 C 陣列搭配外傳長度 `size` 或手動寫結束邊界時，常把最後索引 `N - 1` 當成個數 `N` 傳進去（漏算最後一筆），或把 `<=` 寫錯成越界存取（`stack-buffer-overflow`）。
- **四種容器遍歷方式比較** *(筆者補充)*：

| 遍歷方式 | 最低標準 | 適用容器 | 會差一越界嗎？ | 可讀性／簡潔度 |
| --- | --- | --- | --- | --- |
| 裸陣列＋外傳 `size`＋索引 `vals[i]`（本篇錯誤） | C89 / C++98 | 僅裸陣列 | **極容易（傳錯 `size`）** | 差，且呼叫端須手動管長度 |
| `container[i]` 索引迴圈 | C++98 | 僅隨機存取（`vector`/`deque`/`array`） | 可能（且常出 `-Wsign-compare`） | 中，換成 `list`/`set` 就編不過 |
| 顯式迭代器 `begin()` .. `end()`（原書修正） | C++98（C++11 可用 `auto`） | **全部 STL 容器** | 不會（容器自帶起訖點） | C++98 較長；C++11 `auto` 簡潔 |
| Range-based `for`／STL 演算法（`std::accumulate`） | C++11 / C++98 | **全部 STL 容器** | **不會** | **最佳（直接表達意圖）** |

> "Using indexing in a loop is common and applies to many problems; however, using indexing may unnecessarily constrain one’s thinking and cause problems when different containers are used." — Ch6 §6.8 Mistake 43 / Problem

---

## 2. 錯誤長什麼樣（全景）

![Mistake 43：綁死索引（operator）vs 統一迭代器抽象層（begin / end）](figs/m043-index-vs-iterator.png)

- **辨識特徵（code smell）**：
  - 函式簽章是 `(const T* values, int size)`，要求呼叫端手動數元素個數並與陣列分開傳入。
  - 迴圈寫成 `for (int i = 0; i < container.size(); ++i) sum += container[i];`（不只觸發 `-Wsign-compare`，還鎖死了容器只能用支援 `operator[]` 的型別）。
  - 編譯器警告：對裸陣列漏算最後一筆（傳 `3` 而非 `4`）**完全不會有任何警告**，程式安靜地算出錯誤總和 `9.37`（正確應為 `17.14`）；一旦換成 `std::list` 或 `std::set`，則立刻編譯失敗（`no match for 'operator[]'`）。
- **出事層級**：**執行期（runtime）**（差一漏算或越界讀取 UB）與 **維護期（maintainability）**（容器耦合，更換資料結構需大改遍歷程式碼）。

### 2.1 相關語言規則地圖

```text
C++98  STL 迭代器 [begin(), end())        ---- 統一所有容器的遍歷介面，消滅差一錯誤（本篇核心）
C++98  <numeric> std::accumulate          ---- 連加總迴圈都不用手寫（見 Mistake 13）
C++11  auto + cbegin() / cend()           ---- 消除冗長的 ::const_iterator 型別書寫（見 Mistake 11）
C++11  Range-based for (const auto& v : c)---- 底層自動展開為 begin()/end() 迭代器迴圈（見 Mistake 6）
```

---

## 3. 判斷與修正流程

入口：在 code review 看到 `for (int i = 0; i < size; ++i)` 或 `(const T* arr, int size)`。

```text
看到索引迴圈或裸陣列＋size 參數 ->
    這個迴圈在做標準聚合／搜尋／過濾（加總、計數、找元素）嗎？
        是 -> 優先直接用 <numeric> / <algorithm>（如 std::accumulate、count_if） ## 4.4 / 4.5
              （詳見 Mistake 13）
    真的需要逐元素自訂處理，且不需要元素位置編號 i？
        是 -> C++11 起改用 range-based for（for (const auto& v : c)）            ## 4.4 / 4.5
              C++98 則用容器迭代器（c.begin() 到 c.end()，見 Listing 6.17/6.18）  ## 4.3
    需要同時遍歷並刪除元素，或要泛用支援 list / set / map？
        是 -> 使用迭代器搭配 auto（it = c.begin(); it != c.end(); ++it）          ## 4.3 / 4.4
    真的需要索引編號（如矩陣座標、同時對照兩條等長陣列）？
        是 -> 使用 std::vector / std::array 並以 size_t（或 C++20 std::ssize）    ## 4.1 / 4.2
              避免裸陣列手傳 size
```

---

## 4. 詳細分析

### 4.1 Problem：手傳陣列長度造成靜默差一錯誤（Listing 6.16）

> "Passing arrays to functions has the inconvenience of requiring the number of elements to be passed as an additional parameter. It is easy to get this value wrong, resulting in missed data or access beyond the array’s end." — Ch6 §6.8 Mistake 43 / Problem

⚠ 錯誤示範（節錄自原書 `Listing 6.16`，完整對照程式見 [`notes/ch06/code/m043-index-offbyone.cpp`](code/m043-index-offbyone.cpp)）：

```cpp
double sum(const double* values, int size) {
    double total = 0.0;
    for (int i = 0; i < size; ++i)
        total += values[i];
    return total;
}

int main() {
    double vals[] = { 3.14, 2.78, 3.45, 7.77 };
    // ⚠ 陣列有 4 個元素（最後索引是 3），卻手滑把最後索引 3 當成個數傳入！
    std::cout << sum(vals, 3) << '\n'; // 靜默少算 7.77，印出 9.37 而非 17.14
    return 0;
}
```

### 4.2 Analysis：索引思維不只容易差一，還讓你放棄了大半 STL 容器

> "While mistakes are not an inherent indexing feature, the risk of being off by one was tremendous in C. The main reason was that the developer had to keep track of the list of values and the size and pass those to functions or use them in a loop." — Ch6 §6.8 Mistake 43 / Analysis

把「索引」當成預設工具會帶來雙重傷害：第一，陣列退化成指標後遺失長度，呼叫端很容易像上面那樣把「最大索引 3」和「元素個數 4」搞混（傳小了靜默漏算，傳大了直接越界 UB）；第二，開發者會因此下意識只敢用 `vector` 或裸陣列，錯過 `std::set`（自動去重排序）、`std::list`、`std::unordered_map` 等更合適的資料結構。

### 4.3 Solution：改用 STL 容器與迭代器（Listing 6.17 & 6.18）

> "Using iterators is ideal in most situations. First, all Standard Template Library containers use them. Second, they are optimized and often more performant than indexes. Third, the do not allow for off-by-one mistakes." — Ch6 §6.8 Mistake 43 / Solution

原書先在 `Listing 6.17` 改用 `std::vector<double>` 與 `const_iterator`，接著在 `Listing 6.18` 把容器換成自動去重的 `std::set<double>`，證明**遍歷邏輯幾乎一字未改**：

```cpp
// 原書 Listing 6.17（vector）與 Listing 6.18（set）的核心遍歷完全一致
double sum(const std::set<double>& values) {
    double total = 0.0;
    // 容器自己決定 begin() 與 end()，不會差一，也適用於不支援 [] 的 set/list
    for (std::set<double>::const_iterator it = values.begin();
         it != values.end(); ++it)
        total += *it;
    return total;
}
```

在 Modern C++ 中，透過函式樣板加上 `auto`（甚至直接用 range-based `for` 或 `std::accumulate`），連 `std::vector` 和 `std::set` 的重複函式都不必分開寫兩份。

### 4.4 實測（本機編譯執行）

以下以本機 `g++ 11.4.0` 實測索引差一版（[`m043-index-offbyone.cpp`](code/m043-index-offbyone.cpp)）與迭代器／現代寫法版（[`m043-iterators-and-modern.cpp`](code/m043-iterators-and-modern.cpp)）：

**1. 索引差一版：傳錯 `size=3` 靜默漏算，編譯器 0 警告**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined -D_GLIBCXX_SANITIZE_VECTOR notes/ch06/code/m043-index-offbyone.cpp -o /tmp/m043-bad && /tmp/m043-bad
=== 1. 原書 Listing 6.16：傳入 size=3（少算最後一筆）===
sum_array(vals, 3) = 9.37 (正確應為 17.14)
=== 3. 使用索引加總 vector ===
sum_indexed(container) = 17.14
```

**2. 迭代器、C++11 `auto`、range-based `for` 與 `<numeric>`/`<algorithm>` 跨容器實測（`vector` / `list` / `set` 無縫共用）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch06/code/m043-iterators-and-modern.cpp -o /tmp/m043-good && /tmp/m043-good
=== 1. 原書 C++98 顯式迭代器（Listing 6.17 / 6.18）===
vector sum = 17.14
set    sum = 17.14 (size=4, 重複值已自動忽略)

=== 2. C++11 auto 迭代器（vector / list / set 無縫共用）===
vector = 17.14
list   = 17.14
set    = 17.14

=== 3. C++11 range-based for ===
vector = 17.14
list   = 17.14
set    = 17.14

=== 4. <numeric> std::accumulate 與 <algorithm> std::count_if ===
accumulate(vector) = 17.14
accumulate(list)   = 17.14
accumulate(set)    = 17.14
count_if(>3.0) vector = 3
count_if(>3.0) list   = 3
```

### 4.5 筆者補充：善用 `std::accumulate` 時別忘了初始值型別

*(筆者補充)*
1. **用 `std::accumulate` 加總浮點數務必寫 `0.0` 而非 `0`**：如同 [Mistake 13](../ch03/m013-writing-common-algorithms.md) 實測，若傳整數 `0` 當初始值，每次加法都會被靜默截斷成 `int`（例如 `3.14 + 2.78 + 3.45 + 7.77` 會算錯成 `15` 而非 `17.14`），且 `<numeric>` 才是 `std::accumulate` 的標頭檔。
2. **效能補充**：對 `std::vector` 而言，現代編譯器在 `-O2` 下把索引迴圈與迭代器迴圈最佳化出來的機器碼幾乎相同（迭代器優勢主要在跨容器統一性、正確性與相容所有標準演算法，而非「永遠比 `vector[i]` 快」）。
3. **原書小註記**：`Listing 6.16`–`6.18` 省略 `<iostream>`／`<vector>`／`<set>`；Solution 首段有小筆誤 `"Third, the do not allow"`（應為 `they`）；Problem 正文提到 `Listing 6.16` 示範 `"a few containers"`，實則 `Listing 6.16` 只示範了單一裸陣列 `double vals[]`。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 迭代器（iterator） | 抽象化容器元素位置與移動方式的泛型物件，支援 `*it` 取值與 `++it` 前進 |
| 左閉右開區間（half-open range `[begin, end)`） | STL 統一區間慣例：`begin()` 指向首元素，`end()` 指向尾後哨兵位置，迴圈條件固定為 `it != end()` |
| 差一錯誤（off-by-one error） | 迴圈邊界或長度多 1 或少 1 的經典錯誤，導致漏算元素或越界存取 |
| 範圍式 `for` 迴圈（range-based `for`） | C++11 語法糖，編譯器自動以 `begin()`／`end()` 迭代器展開，不需手動維護索引或迭代器 |

---

## 6. 重點整理

**原書 Recommendations**
- 凡是可行的場合，一律優先使用 STL 容器。
- 透過迭代器遍歷容器以消滅差一錯誤，讓容器型別自己決定起點與終點。
- 整體而言，停止把原始 C 陣列當作一般資料容器使用。

**筆者實務補充**
- 在 Modern C++ 裡把「迭代器抽象」更進一步：一般走訪用 range-based `for`，加總／篩選直接用 `<numeric>` 與 `<algorithm>`（如 `std::accumulate(c.cbegin(), c.cend(), 0.0)`），程式碼更短、對 `vector`/`list`/`set` 一體適用。

- **See also**：
  - [Mistake 6：Overusing index-based loops](../ch02/m006-overusing-index-based-loops.md)（range-based `for` 取代索引迴圈）
  - [Mistake 11：Not using type inference for variables](../ch03/m011-not-using-type-inference-for-variables.md)（用 `auto` 簡化冗長的迭代器型別宣告）
  - [Mistake 13：Writing common algorithms](../ch03/m013-writing-common-algorithms.md)（用 STL 標準演算法取代手寫迴圈）
  - [Mistake 35：Preferring arrays to vectors](../ch05/m035-preferring-arrays-to-vectors.md)（為何應以 `std::vector` 取代裸陣列）
- **所以呢**：到這裡 Part 2（Transitional C++）正式告一段落；接下來進入 Part 3（Classic C++）的核心主題——下一篇 [7.1 Class invariants enforce proper class design](../ch07/7.1-class-invariants-enforce-proper-class-design.md) 將從「類別即資料型別」與「類別不變式」出發，建立扎實的物件導向設計地基。
