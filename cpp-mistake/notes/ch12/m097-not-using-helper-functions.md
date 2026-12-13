# Mistake 97：沒有使用輔助函式隱藏實作細節（Not using helper functions）

> 原書：Ch12 §12.7（Part 3 Classic (premodern) C++ ／ 第 12 章 General coding）｜分類：有效性（effectiveness）、可讀性（readability），部分情況影響正確性（correctness）｜最低標準：C++98

把遞迴演算法的內部狀態參數（如起始索引 `start`、結束索引 `end`、累加器或拜訪深度）直接攤在對外函式介面裡，會逼著每個呼叫端去猜「結束索引要填 `size` 還是 `size - 1`」。一旦呼叫端把邊界寫死或猜錯，不只提高認知負擔，更會在容器大小改變或演算法重構時釀成越界存取（out-of-bounds access）與大面積介面破壞。

---

## 1. 基本概念

- **輔助函式／外觀函式（helper function / wrapper function）**：在呼叫端與內部實作函式之間建立一層薄薄的介面，只要求呼叫端提供問題本質上必要的資料（例如容器與搜尋目標），由輔助函式負責推導初始邊界、防呆檢查或準備內部狀態，再轉交給真正的遞迴或底層實作。
- **函式多載（function overloading）與命名空間封裝**：在 C++ 中，對外輔助函式與內部遞迴函式可以同名多載（原書作法），但更嚴謹的工程作法是將內部實作放入具名內部命名空間（如 `namespace detail`）或匿名命名空間（unnamed namespace，限單一編譯單元），避免呼叫端誤用內部版本。
- **常見「不該暴露給呼叫端」的四類內部參數** *(筆者補充)*：

| 暴露的實作參數 | 常見出現場合 | 呼叫端容易踩的坑 | 用 helper 隱藏後的乾淨介面 |
| --- | --- | --- | --- |
| 起始／結束索引（`start`, `end`） | 遞迴二分搜尋、快速排序、合併排序 | 搞混閉區間 `[0, n-1]` 與半開區間 `[0, n)`，或硬編碼常數 | `bin_search(values, key)` |
| 遞迴深度／縮排層級（`depth`, `indent`） | 樹狀結構走訪、JSON／AST 列印 | 呼叫端被迫每次都寫 `print_tree(root, 0)` | `print_tree(root)` |
| 內部暫存容器／已拜訪集合（`visited`, `memo`） | DFS／BFS 圖搜尋、動態規劃記憶化 | 呼叫端忘了初始化大小或誤重複使用髒狀態 | `has_path(graph, src, dst)` |
| 尾遞迴累加器（`acc`） | 階乘、費氏數列、串列反轉 | 呼叫端誤傳初始值（例如乘法傳成 `0`） | `factorial(n)` |

> "Client code should never have to know specific details about how an algorithm or function works; instead, it should intuitively call functions, supplying only the necessary data for the problem." — Ch12 §12.7 Mistake 97

---

## 2. 錯誤長什麼樣（全景）

![呼叫端直接暴露遞迴參數與透過 Helper Function 封裝的介面比較](figs/m097-helper-interface.png)

- **辨識特徵（code smell）**：
  - 幾乎所有呼叫端每次都傳入一模一樣的「固定魔術初始值」，例如 `search(v, key, 0, 99)`、`dfs(root, 0, visited)`、`quicksort(arr, 0, n - 1)`。
  - 呼叫端必須讀懂函式內部實作，才知道邊界究竟是「包含最後一個元素（inclusive, `size - 1`）」還是「不包含（exclusive, `size`）」。
  - 測試程式或呼叫端直接寫死常數（如 `99`），容器容量一旦改動，程式編譯依然通過，執行期卻少搜或越界。
  - 編譯器警告：若 helper 直接寫 `values.size() - 1` 傳給 `int` 參數，開啟 `-Wconversion` / `-Wsign-conversion` 會警告無號轉有號；若容器為空，`size_t(0) - 1` 更會下溢成極大無號數再轉成 `-1`。
- **出事層級**：**維護期（maintainability）與執行期（runtime）**（認知負荷高、硬編碼邊界脆弱、重構演算法牽一髮動全身；邊界傳錯時直接導致越界讀取 UB）。

### 2.1 相關語言規則地圖

```text
C++98  function overloading                   ---- 對外 helper 與內部實作可同名（原書作法）
C++98  unnamed namespace / detail namespace   ---- 真正隱藏內部遞迴實作，避免呼叫端誤呼叫
C++98  std::binary_search (<algorithm>)       ---- 標準庫已提供迭代版二分搜尋，無須重複造輪子
C++20  std::ssize() / std::span<const T>      ---- 安全取得有號長度避免空容器下溢，並泛化連續區間介面
```

---

## 3. 判斷與修正流程

入口：在設計或 review 一個函式（特別是遞迴函式）時，檢查參數清單中是否含有「只為了演算法運作而存在的狀態參數」。

```text
檢查函式的參數清單：有沒有「呼叫端幾乎永遠填固定初始值或容器邊界」的參數？
    沒有（每個參數都是問題本質必需資料）-> 介面已足夠精簡
    有（如 start/end、depth、memo、acc）->
        直接把這些參數暴露給呼叫端嗎？
            是 -> 呼叫端被迫猜閉區間/半開區間、容易硬編碼出錯          ## 4.1 / 4.2
            改寫 -> 新增對外 helper function，只收必要資料（如 container, key）## 4.3
                檢查 helper 內部邊界計算：
                    空容器（size() == 0）會不會讓 size()-1 無號下溢？
                        會 -> 先判斷 empty() 或改用有號型別 / std::ssize     ## 4.4 / 4.5
                檢查內部實作是否需要隔離與驗證：
                    把遞迴實作藏進 detail / unnamed namespace，並檢驗終止條件 ## 4.4 / 4.5
                    未來改用迭代或 std::binary_search 時，呼叫端零修改       ## 4.3 / 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：把遞迴索引細節直接攤給呼叫端（Listing 12.13）

> "The client code calls the recursive function and supplies the initial starting and ending index values. In cases like this, there is a tendency for client code to hardcode the index values, since they must determine the mechanics of the function call and the relationship of the data container to that call." — Ch12 §12.7 Mistake 97 / Problem

原書 `Listing 12.13` 寫了一個遞迴二分搜尋 `bin_search`，直接要求呼叫端提供 `start` 與 `end` 兩個索引；`main()` 為了湊出呼叫，直接硬編碼了 `0` 與 `99`：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 12.13，補上標頭檔）
#include <iostream>
#include <vector>

// ⚠ 介面將遞迴邊界 start/end 暴露給外部（且本實作另含演算法缺陷，詳見 §4.5）
bool bin_search(const std::vector<int>& values, int key, int start, int end) {
    int mid = start + (end - start) / 2;
    if (values[mid] == key)
        return true;
    else if (values[mid] < key)
        return bin_search(values, key, start + 1, end);
    else
        return bin_search(values, key, start, end - 1);
}

int main() {
    std::vector<int> values;
    for (int i = 0; i < 100; ++i)
        values.push_back(i);
    // ⚠ 呼叫端被迫自己算出並寫死 0 與 99（TMI: Too Much Information）
    std::cout << bin_search(values, 55, 0, 99) << '\n';
}
```

只要呼叫端日後把迴圈改成 `i < 200` 卻忘了改 `99`，後半段資料永遠搜不到；反過來改成 `i < 50` 卻仍傳 `99`，立刻發生越界讀取。

### 4.2 Analysis：為什麼暴露內部參數會傷害可讀性與可維護性

> "Ideally, the developer of the search function should code it so that the client does not need to know anything about index values or how the function is implemented. In class development, encapsulation abstracts such details and presents a minimal, hopefully intuitive, interface. The same should be done with functions." — Ch12 §12.7 Mistake 97 / Analysis

類別設計重視封裝（encapsulation），不該把內部狀態洩漏給外部；**自由函式（free function）與演算法同樣適用這條原則**。

在 `Listing 12.13` 中，即便 `main()` 的作者碰巧寫對了 `99`，閱讀這段程式的人仍無法一眼確認：
1. `end` 究竟是「合法最大索引（`size - 1`）」還是「尾後位置（`size`，如 STL 迭代器 `[begin, end)` 慣例）」？很多熟悉 STL 的工程師會下意識傳入 `100`。
2. 為什麼只是想問「`values` 裡面有沒有 `55`」，呼叫端卻得先讀完函式實作才能正確呼叫？
3. 將來若想把這個搜尋改成迭代版二分搜尋、改用 `std::binary_search`，甚至底層改用雜湊表，因為所有呼叫端都綁死了 4 個參數的簽章，根本無法無痛替換。

### 4.3 Solution：加入輔助函式封裝初始參數（Listing 12.14）

> "Encapsulating the functionality of the recursive function can be achieved by creating a helper function. This function takes on the name of the search function but eliminates any knowledge about the index values or other implementation details. Function overloading permits the names to remain the same." — Ch12 §12.7 Mistake 97 / Solution

原書的解法是增加一個同名多載的對外輔助函式（wrapper），只接收必要資料 `values` 與 `key`，由函式作者自己依容器動態算出初始索引並轉呼叫遞迴版本：

```cpp
// 原書 Listing 12.14 概念（僅展示介面封裝；實際可用的正確演算法見 §4.4 實測檔）
bool bin_search(const std::vector<int>& values, int key, int start, int end) {
    int mid = start + (end - start) / 2;
    if (values[mid] == key)
        return true;
    if (values[mid] < key)
        return bin_search(values, key, start + 1, end); // 註：原書寫法有演算法缺陷，見 §4.5
    return bin_search(values, key, start, end - 1);
}

// 對外 helper function：替呼叫端隱藏起訖索引，並依容器動態計算邊界
bool bin_search(const std::vector<int>& values, int key) {
    return bin_search(values, key, 0, values.size() - 1);
}

int main() {
    std::vector<int> values;
    for (int i = 0; i < 100; ++i)
        values.push_back(i);
    // 呼叫端介面簡化到極致，且容器大小改動也不必修改呼叫端
    std::cout << bin_search(values, 55) << '\n';
}
```

透過這層輔助函式，呼叫端的認知負擔降到最低，硬編碼 `99` 的脆弱點也徹底消失；往後即使將內部實作整個抽換成迭代版或標準演算法，所有呼叫端都無須更改一行程式碼。

### 4.4 實測（本機編譯執行）

以下以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch12/code/m097-no-helper.cpp`](code/m097-no-helper.cpp) 與修正版 [`notes/ch12/code/m097-helper-solution.cpp`](code/m097-helper-solution.cpp)）。

**1. 原書寫法實測：找得到時已退化為線性遞迴，找不到時直接越界崩潰**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch12/code/m097-no-helper.cpp -o /tmp/m097-bad && /tmp/m097-bad
find 55 (0..99): 1 (recursive calls = 12)
```

開啟 `-DTEST_BOOK_BUG` 搜尋不存在的鍵值 `105` 並搭配 ASan，立刻觸發堆積緩衝區溢位（heap-buffer-overflow）：

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined -DTEST_BOOK_BUG notes/ch12/code/m097-no-helper.cpp -o /tmp/m097-bug && /tmp/m097-bug
find 55 (0..99): 1 (recursive calls = 12)
=================================================================
==43952==ERROR: AddressSanitizer: heap-buffer-overflow on address 0x515000000280 at pc 0x558a02b5b6a6 bp 0x7fff96e43230 sp 0x7fff96e43220
READ of size 4 at 0x515000000280 thread T0
    #0 0x558a02b5b6a5 in bin_search_book(std::vector<int, std::allocator<int> > const&, int, int, int) notes/ch12/code/m097-no-helper.cpp:12
    #1 0x558a02b5b7a0 in bin_search_book(std::vector<int, std::allocator<int> > const&, int, int, int) notes/ch12/code/m097-no-helper.cpp:15
    ...
    #157 0x558a02b5bd5a in main notes/ch12/code/m097-no-helper.cpp:35
SUMMARY: AddressSanitizer: heap-buffer-overflow notes/ch12/code/m097-no-helper.cpp:12 in bin_search_book(...)
```

**2. 修正版（`detail::bin_search_impl` + 對外 `bin_search` helper + `mid ± 1` + 終止條件 + `-Wconversion` + ASan／UBSan）：0 警告、真正 $O(\log n)$、空容器與未命中皆安全**

```text
$ g++ -std=c++20 -Wall -Wextra -Wconversion -O0 -g -fsanitize=address,undefined notes/ch12/code/m097-helper-solution.cpp -o /tmp/m097-good && /tmp/m097-good
find 55  (n=100): true (calls = 4)
find 105 (n=100): false (calls = 7)
find 42  (empty): false (calls = 0)
std::binary_search 55: true
```

### 4.5 筆者補充：命名空間隔離、標準庫取代與原書勘誤

*(筆者補充)*

1. **別讓內部實作與對外 helper 留在同一公開命名空間**：原書 `Listing 12.14` 透過同名多載把兩個 `bin_search` 放在同一個全域命名空間，呼叫端其實仍然能「不小心」呼叫到 4 參數版本。工程實務上，若實作只在 `.cpp` 內使用，應把遞迴實作放進匿名命名空間（`namespace { ... }`）；若在標頭檔內（例如樣板函式），則應放進 `namespace detail` 並改名為 `bin_search_impl`，明確宣示「這是內部細節」。
2. **用對外 helper 換掉實作的威力**：一旦所有呼叫端都只呼叫 `bin_search(values, key)`，你隨時能把內部實作換成標準庫 `<algorithm>` 的 `std::binary_search(values.begin(), values.end(), key)`（不需自寫遞迴，也免於堆疊溢位風險），所有呼叫端零修改。C++20 起對外參數甚至可用 `std::span<const int>` 讓 `std::vector`、`std::array`、C 陣列一次通吃。
3. **原書重要勘誤（`Listing 12.13` 與 `Listing 12.14`）**：
   - 兩份 listing 皆省略 `#include <iostream>` 與 `#include <vector>`；`Listing 12.13` 第 4 行殘留作者草稿註解 `// mention previous 'else' issue`；§12.7 開頭首段結尾多印一個句點（`problem..`）。
   - **三處實質演算法與邊界缺陷**：(a) 遞迴縮小範圍誤寫成 `start + 1` 與 `end - 1`（應為 `mid + 1` 與 `mid - 1`），使 $O(\log n)$ 二分搜尋退化為 $O(n)$（上面實測找 `55` 花了 12 次呼叫而非 4 次）；(b) **缺少基底終止條件 `if (start > end) return false;`**，導致搜尋不存在的值時不斷遞迴並越界讀取，經本機 ASan 實測直接觸發 `heap-buffer-overflow`；(c) `Listing 12.14` 的 `values.size() - 1` 傳入 `int` 除了觸發 `-Wconversion`，在空向量時更會造成無號下溢與越界存取。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 輔助函式（helper function） | 封裝內部實作細節、只暴露最小必要介面給呼叫端的薄層包裝函式 |
| 封裝（encapsulation） | 隱藏資料結構或演算法的實作細節，僅透過穩定介面與外部互動的設計原則 |
| 函式多載（function overloading） | 在同一作用域內以相同函式名稱搭配不同參數列定義多個函式 |
| 認知負擔（cognitive load） | 開發者在閱讀或呼叫一段程式碼時，必須同時記住與推論的額外細節量 |
| 越界存取（out-of-bounds access） | 以超出容器有效索引範圍的位置讀寫記憶體，在 C++ 中屬未定義行為 |

---

## 6. 重點整理

**原書 Recommendations**
- 將函式呼叫端必須提供的資料量壓到最低，只要求問題本質上真正必要的資料。
- 積極尋找適合引入輔助函式（helper function）的場合，以精簡對外介面並讓呼叫端寫起來最直覺、最安全。

**筆者實務補充**
- 把內部遞迴實作藏進匿名命名空間或 `namespace detail`，並在 helper 裡妥善處理空容器與型別轉換；若標準庫已有現成演算法（如 `std::binary_search`），直接呼叫標準庫往往比自寫遞迴更安全高效。

- **See also**：
  - [Mistake 13：Writing common algorithms](../ch03/m013-writing-common-algorithms.md)（能用 `<algorithm>` 標準演算法就別自己手刻）
  - [Mistake 82：Using overloaded functions instead of parameter defaulting](../ch11/m082-using-overloaded-functions-instead-of-parameter-defaulting.md)（何時該用預設參數、何時該用多載）
  - [Mistake 88：Passing excessive parameters](../ch11/m088-passing-excessive-parameters.md)（精簡函式介面、減少呼叫端參數負擔）
  - [Mistake 96：Using extraneous else keywords](m096-using-extraneous-else-keywords.md)（原書 `Listing 12.13` 註解提及的 `else` 精簡原則）
- **所以呢**：學會用輔助函式把「呼叫端不該煩惱的細節」封裝起來之後，下一篇 Mistake 98 要面對一個幾乎所有工程師都中過招的底層硬體現實——**為什麼在程式裡用 `==` 比較浮點數，連 `0.1 + 0.2 == 0.3` 都會回傳 `false`？**
