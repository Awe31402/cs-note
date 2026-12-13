# Mistake 79：混用 new 與 delete 的單一物件／陣列形式（Mixing new and delete forms）

> 原書：Ch10 §10.7（Part 3 Classic (premodern) C++ ／ 第 10 章 Exceptions and resources）｜分類：正確性（correctness）｜最低標準：C++98

把 `new[]` 配置的動態陣列交給單一物件版本的 `delete` 釋放（或反過來把 `new` 交給 `delete[]`），在 `double` 這類基本型別上常常看起來「毫無異狀、算得完全正確」，因此特別容易溜過日常測試；然而這在 C++ 標準下直接屬於未定義行為（undefined behavior, UB），換成帶有解構子的類別物件時更會跳過後續元素的解構子、把偏移後的錯誤位址傳給記憶體配置器，導致資源洩漏甚至當場崩潰。

---

## 1. 基本概念

- **配置與釋放必須嚴格成對**：C++ 的 `new`／`delete` 分別有「單一物件」與「陣列」兩種形式，底層對應的是不同的配置函式（`operator new` vs `operator new[]`）與釋放函式（`operator delete` vs `operator delete[]`），且只有陣列版本會負責逐一呼叫多個元素的建構與解構子。
- **陣列資訊餅乾（array cookie）**：當使用 `new T[n]` 配置「具有非平凡解構子（non-trivial destructor）」的類別陣列時，編譯器必須記住元素個數 `n`，好讓日後 `delete[]` 知道要逆序呼叫幾次 `~T()`。在 Linux 常用的 Itanium C++ ABI 下，配置器會在實際區塊開頭多配置一個 `std::size_t`（64 位元平台為 8 bytes）存放 `n`，再把往後偏移 `+8` bytes 的位址回傳給呼叫端。
- **動態記憶體配置與釋放的四種配對組合**：

| 配置寫法 | 釋放寫法 | 行為結果 | 實務風險與特徵 |
| --- | --- | --- | --- |
| `new T` | `delete p` | 正確（成對） | 呼叫單一物件解構子並歸還 `sizeof(T)` 區塊 |
| `new T[n]` | `delete[] p` | 正確（成對） | 讀取元素數量（若有 cookie）、逆序呼叫 `n` 次解構子並從真正起點釋放 |
| `new T[n]` | `delete p` | **未定義行為（UB）** | 平凡型別常靜默漏錯（ASan 報 `alloc-dealloc-mismatch`）；類別陣列跳過 `[1..n-1]` 解構並因位址偏移 +8 立刻崩潰 |
| `new T` | `delete[] p` | **未定義行為（UB）** | 誤將 `p - 8` 的未知記憶體讀作元素個數，對越界區域狂呼解構子造成堆積損毀（heap corruption） |

> "C++ provides the new and delete operators to allocate and release memory. There are two forms of each: the single entity and array forms." — Ch10 §10.7 Mistake 79

---

## 2. 錯誤長什麼樣（全景）

![new 與 delete 單一物件與陣列形式記憶體佈局與混用後果](figs/m079-array-cookie-layout.png)

- **辨識特徵（code smell）**：
  - 同一個函式或類別中，配置寫成 `T* p = new T[n];`，釋放卻少寫了方括號變成 `delete p;`（或反過來把單一物件 `new T` 配上 `delete[] p;`）。
  - 同一個函式內同時出現多個 `new` 與 `new[]` 裸指標，清理區段一長就極容易張冠李戴。
  - **編譯器警告**：本機實測 `g++ 11.4` 在 `-Wall -Wextra` 下對具非平凡解構子類別（`new ScoreItem[3]` 配 `delete`）會直接發出 `warning: 'void operator delete(void*, std::size_t)' called on pointer '<unknown>' with nonzero offset 8 [-Wfree-nonheap-object]`，但對 `new double[count]` 配 `delete` 卻沒有警告；`clang++ 14` 開啟 `-Wall` 則會以 `-Wmismatched-new-delete` 同時抓出兩者（`'delete' applied to a pointer that was allocated with 'new[]'; did you mean 'delete[]'?`）。
  - **Sanitizer 訊息**：開啟 `-fsanitize=address,undefined` 執行時，AddressSanitizer（ASan）對 `double[]` 會立刻回報 `ERROR: AddressSanitizer: alloc-dealloc-mismatch (operator new [] vs operator delete)`；對 `ScoreItem[]` 則回報 `attempting free on address which was not malloc()-ed ... located 8 bytes inside of 128-byte region`。
- **出事層級**：**執行期（runtime）**（`double` 等平凡型別在未開 sanitizer 時可能看似正常結束，一旦換成具解構子型別或更換配置器即會洩漏或當機）。

### 2.1 相關語言規則地圖

```text
C++98  new / delete 與 new[] / delete[]   ---- [expr.delete]/2 規定混用形式直接屬未定義行為（本篇核心）
C++98  std::vector<T>                     ---- 大多數動態陣列需求的首選，完全避免手寫 new[] / delete[]
C++11  std::unique_ptr<T[]>               ---- 陣列特化版智慧指標，預設刪除器自動呼叫 delete[]
C++14  std::make_unique<T[]>(n)           ---- 安全建立動態陣列智慧指標，不再直接寫出裸 new[]
C++14  sized operator delete              ---- 單一 delete 會傳入 sizeof(T)，更容易暴露與 new[] 的尺寸落差
```

---

## 3. 判斷與修正流程

入口：在 code review 看到函式或類別中出現動態配置陣列或裸 `new`／`delete`。

```text
看到動態大小的陣列需求（例如 new double[count]）->
    真的需要手寫動態陣列嗎？
        不需要（99% 的情境）-> 改用 std::vector<T>，徹底消滅 new[] / delete[]    ## 4.4 / 4.5
        確實需要固定大小動態緩衝區（如 C API 介面或自訂容器底層）->
            可以使用 Modern C++（C++11/14+）嗎？
                可以 -> 改用 std::unique_ptr<T[]> + std::make_unique<T[]>(n)   ## 4.4 / 4.5
                不行（受限於既有程式碼或 C++98）->
                    逐一核對每個配置的配對形式：
                        new T    -> 必須配對 delete ptr                        ## 4.2 / 4.3
                        new T[n] -> 必須配對 delete[] ptr（絕不可漏 []）        ## 4.1 / 4.3
                    檢查是否有例外安全風險（見 Mistake 76 / 77）與函式過長問題    ## 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：用 `delete` 釋放 `new[]` 配置的分數陣列（Listing 10.13）

> "The std::vector is a superior choice in most cases; however, arrays are here to stay, as they should be." — Ch10 §10.7 Mistake 79 / Problem

原書 `Listing 10.13` 示範了一個幫老師計算學生平均分數的小程式：因為每位學生的作業與加分題數量不同，程式在執行期向使用者詢問筆數 `count`，並用 `new double[count]` 動態配置陣列；但算完總和後，清理時卻少寫了方括號：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 10.13，補上 #include <iostream> 以便編譯）
#include <iostream>

int main() {
    int count;
    std::cout << "Enter number of items to average: ";
    std::cin >> count;
    // 以陣列形式動態配置 count 個 double
    double* scores = new double[count];
    for (int i = 0; i < count; ++i) {
        std::cout << "Enter score: ";
        std::cin >> scores[i];
    }

    double sum = 0.0;
    for (int i = 0; i < count; ++i)
        sum += scores[i];
    // ⚠ 關鍵錯誤：使用單一物件形式的 delete 釋放 new[] 配置的陣列 -> UB
    delete scores;

    if (count > 0)
        std::cout << "Average score is " << sum/count << '\n';
    else
        std::cout << "No items to average\n";
    return 0;
}
```

這段程式在未啟用 sanitizer 的情況下通常會平靜地印出正確平均值並回傳 `0`，讓開發者誤以為記憶體早已妥善釋放。

### 4.2 Analysis：為什麼不能混用——Array Cookie 與配置器契約

> "Compilers are free to implement memory management as they wish, but in many cases, the additional information for the size of the array is stored in the allocated memory. Compilers that do this usually store the count preceding the start of returned memory; therefore, the first array element follows the array size without the array access code knowing anything about the size." — Ch10 §10.7 Mistake 79 / Analysis

為什麼 `delete` 與 `delete[]` 絕對不能混用？核心原因有兩層：

1. **記憶體佈局與元素數量資訊（Array Cookie）**：編譯器在實作 `new T[n]` 時，經常會把陣列元素個數存放在回傳指標之前的隱藏標頭中（array cookie），讓陣列存取語法 `scores[i]` 完全無須知道大小，卻能讓 `delete[]` 往回讀出元素總數、依逆序呼叫每一個元素的解構子，最後再從真正的配置起點把記憶體歸還給配置器。
2. **兩種混用方向的災難**：
   - **`new[]` 配 `delete`**：`delete` 認為指標指向的只是單一物件，既不會讀取元素個數（只對第 0 個元素呼一次解構子，後續元素全數洩漏），在有 array cookie 的型別上更會把「偏移後的指標」直接傳給 `operator delete`，立刻破壞堆積結構。
   - **`new` 配 `delete[]`**：情況更加險惡——單一物件前面根本沒有 array cookie，`delete[]` 卻會盲目把指標前方的未知記憶體位元組解讀成元素個數，對越界記憶體瘋狂呼叫解構子並釋放錯誤位址。

就算在 `double` 這類沒有自訂解構子的平凡型別上，程式看似「剛好沒當機」，它依然違反了 C++ 標準對 `operator new[]`／`operator delete[]` 的成對契約，換成自訂配置器、除錯堆積或啟用 ASan 便會立刻原形畢露。

### 4.3 Solution：嚴格成對使用 `new[]` 與 `delete[]`（Listing 10.14）

> "Think of the new and delete operators in terms of a pair; for every new, there must be a corresponding delete, and for every new [], there must be a corresponding delete []. Never mix these pairs. Mixing them results in undefined behavior that is always bad, and even if a program seems to work, it is incorrect." — Ch10 §10.7 Mistake 79 / Solution

原書 `Listing 10.14` 的修正看似只多了兩個字元 `[]`，卻是正確性與 UB 的分水嶺：

```cpp
// 正確寫法（節錄自原書 Listing 10.14，補上 #include <iostream>）
#include <iostream>

int main() {
    int count;
    std::cout << "Enter number of items to average: ";
    std::cin >> count;
    // 陣列形式配置
    double* scores = new double[count];
    for (int i = 0; i < count; ++i) {
        std::cout << "Enter score: ";
        std::cin >> scores[i];
    }

    double sum = 0.0;
    for (int i = 0; i < count; ++i)
        sum += scores[i];
    // 與 new[] 嚴格成對的陣列形式釋放
    delete [] scores;

    if (count > 0)
        std::cout << "Average score is " << sum/count << '\n';
    else
        std::cout << "No items to average\n";
    return 0;
}
```

此外，原書提醒應盡量縮短函式長度，避免在同一個長函式內交錯出現多個 `new` 與 `new[]` 導致配對錯亂。而在 Modern C++ 中，最徹底的防呆之道是優先改用 `std::vector<double>`，或於必要時使用 `std::unique_ptr<double[]>`（詳見 §4.4 與 §4.5）。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch10/code/m079-mismatch-bad.cpp`](code/m079-mismatch-bad.cpp) 與 [`notes/ch10/code/m079-paired-good.cpp`](code/m079-paired-good.cpp)）。

**1. 錯誤版（無 sanitizer）：`double[]` 靜默過關，具解構子類別 `ScoreItem[]` 當場 `SIGABRT`**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch10/code/m079-mismatch-bad.cpp -o /tmp/m079-bad
notes/ch10/code/m079-mismatch-bad.cpp: In function ‘void test_nontrivial_mismatch()’:
notes/ch10/code/m079-mismatch-bad.cpp:53:12: warning: ‘void operator delete(void*, std::size_t)’ called on pointer ‘<unknown>’ with nonzero offset 8 [-Wfree-nonheap-object]
   53 |     delete items;
      |            ^~~~~
notes/ch10/code/m079-mismatch-bad.cpp:47:39: note: returned from ‘void* operator new [](std::size_t)’
   47 |     ScoreItem* items = new ScoreItem[3];
      |                                       ^

$ /tmp/m079-bad
=== 測試 1：Listing 10.13（new double[3] 誤配 delete）===
Average score is 85.1667

$ /tmp/m079-bad class
=== 測試 2：具解構子類別（new ScoreItem[3] 誤配 delete）===
  ScoreItem() @0x55a7b75582c8
  ScoreItem() @0x55a7b75582f0
  ScoreItem() @0x55a7b7558318
  ~ScoreItem() @0x55a7b75582c8 (quiz1)
munmap_chunk(): invalid pointer
Aborted (core dumped)
```

注意看 `ScoreItem` 的輸出：建構了 3 個物件，卻只呼叫了第 0 個（`quiz1`）的解構子，接著 glibc 立刻因收到偏移 `+8` 的無效指標而中止程式！

**2. 錯誤版（開啟 ASan／UBSan）：立即抓出 `alloc-dealloc-mismatch` 與 `+8` bytes array cookie 偏移**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch10/code/m079-mismatch-bad.cpp -o /tmp/m079-bad-asan

$ /tmp/m079-bad-asan
=== 測試 1：Listing 10.13（new double[3] 誤配 delete）===
=================================================================
==40160==ERROR: AddressSanitizer: alloc-dealloc-mismatch (operator new [] vs operator delete) on 0x503000000040
    #0 0x7f8aedeb724f in operator delete(void*, unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:172
    #1 0x5627bb431b87 in test_double_mismatch() notes/ch10/code/m079-mismatch-bad.cpp:35
...
0x503000000040 is located 0 bytes inside of 24-byte region [0x503000000040,0x503000000058)
allocated by thread T0 here:
    #0 0x7f8aedeb6357 in operator new[](unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:102
    #1 0x5627bb43186a in test_double_mismatch() notes/ch10/code/m079-mismatch-bad.cpp:24
SUMMARY: AddressSanitizer: alloc-dealloc-mismatch ../../../../src/libsanitizer/asan/asan_new_delete.cpp:172 in operator delete(void*, unsigned long)
==40160==ABORTING

$ /tmp/m079-bad-asan class
=== 測試 2：具解構子類別（new ScoreItem[3] 誤配 delete）===
  ScoreItem() @0x50c000000048
  ScoreItem() @0x50c000000070
  ScoreItem() @0x50c000000098
  ~ScoreItem() @0x50c000000048 (quiz1)
=================================================================
==40161==ERROR: AddressSanitizer: attempting free on address which was not malloc()-ed: 0x50c000000048 in thread T0
    #0 0x7f49d66b724f in operator delete(void*, unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:172
    #1 0x55eac72800f1 in test_nontrivial_mismatch() notes/ch10/code/m079-mismatch-bad.cpp:53
...
0x50c000000048 is located 8 bytes inside of 128-byte region [0x50c000000040,0x50c0000000c0)
allocated by thread T0 here:
    #0 0x7f49d66b6357 in operator new[](unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:102
    #1 0x55eac727fd9e in test_nontrivial_mismatch() notes/ch10/code/m079-mismatch-bad.cpp:47
SUMMARY: AddressSanitizer: bad-free ../../../../src/libsanitizer/asan/asan_new_delete.cpp:172 in operator delete(void*, unsigned long)
==40161==ABORTING
```

**3. 修正版（`delete[]`、`std::vector`、`std::unique_ptr<double[]>` + ASan／UBSan）：0 警告、0 錯誤、逆序完整解構**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch10/code/m079-paired-good.cpp -o /tmp/m079-good && /tmp/m079-good
=== 1. 原書 Listing 10.14：成對使用 new[] 與 delete[] ===
Average score is 85.1667
=== 2. 具解構子類別：new[] 配 delete[] 逆序完整解構 ===
  ScoreItem() @0x50b0000000f8
  ScoreItem() @0x50b000000118
  ScoreItem() @0x50b000000138
  ~ScoreItem() @0x50b000000138 (quiz3)
  ~ScoreItem() @0x50b000000118 (quiz2)
  ~ScoreItem() @0x50b0000000f8 (quiz1)
=== 3. Modern C++：優先用 std::vector，必要時用 std::unique_ptr<T[]> ===
std::vector average is 85.1667
std::unique_ptr<double[]> average is 85.1667
```

### 4.5 筆者補充：Itanium ABI 細節、智慧指標陣列特化與原書勘誤

*(筆者補充)* 以下三點補充原書未展開的實務細節：

1. **為什麼實測中 `double[3]` 是 24 bytes、沒有 array cookie，而 `ScoreItem[3]` 卻多出 8 bytes？** 依據 Linux x86-64 的 Itanium C++ ABI §2.7，只有在元素型別具備**非平凡解構子**（或使用自訂的 `operator delete[](void*, std::size_t)`）時，編譯器才需要配置 8-byte array cookie；像 `double` 這類平凡型別根本不需要執行解構子，因此 `new double[3]` 直接配置 24 bytes（回傳位址即偏移 0）。但 C++ 標準 `[expr.delete]/2` 不管有沒有 cookie，一律將混用 `new[]` 與 `delete` 定義為 UB——且 C++14 起單一 `delete` 呼叫的是 sized `operator delete(ptr, sizeof(double))`，與 `operator new[](24)` 不符，因此 ASan 仍會立刻抓包。
2. **用型別系統根治配對錯誤**：現代 C++ 幾乎不需要手寫 `new[]`／`delete[]`。一般情境首選 `std::vector<T>`；若真的需要固定大小的動態陣列，使用 `std::unique_ptr<T[]>`（搭配 C++14 `std::make_unique<T[]>(n)`），它的陣列特化版預設刪除器 `std::default_delete<T[]>` 會自動呼叫 `delete[]`（同理 C++17 起 `std::shared_ptr<T[]>` 亦支援陣列形式，但**切記絕不可把 `new T[n]` 放進非陣列的 `std::unique_ptr<T>`**，否則解構時仍會誤呼單一 `delete` 造成 UB！）。另也不可混用 C 的 `malloc`/`free` 與 C++ 的 `new`/`delete`（見 Mistake 38）。
3. **原書小註記／勘誤**：
   - 原書 §10.7 開頭首段寫道 `"Improper use of new and deleted forms"`，應為 `"new and delete forms"` 的小筆誤。
   - 原書 `Listing 10.13` 與 `Listing 10.14` 省略了 `#include <iostream>`，且未對使用者輸入的 `count < 0` 做前置檢查（C++11 起負數會拋出 `std::bad_array_new_length`）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 陣列資訊餅乾（array cookie） | 編譯器為具非平凡解構子的 `new T[n]` 額外放在回傳位址前的隱藏欄位，用來記錄陣列元素個數 |
| 平凡解構子（trivial destructor） | 不需執行任何清理動作的解構子（如 `int`、`double` 或無自訂資源成員的 POD 結構） |
| 非平凡解構子（non-trivial destructor） | 具有自訂清理邏輯或含需解構之成員（如 `std::string`）的解構子，釋放陣列時必須逐一呼叫 |
| 配置／釋放不匹配（alloc-dealloc mismatch） | 配置與釋放使用了不同家族的函式（如 `new[]` 配 `delete`、`malloc` 配 `delete`），屬 UB |
| 智慧指標陣列特化（`std::unique_ptr<T[]>`） | C++11 標準庫專為動態陣列提供的 `unique_ptr` 特化版，提供 `operator[]` 並自動呼叫 `delete[]` |

---

## 6. 重點整理

**原書 Recommendations**
- 務必依據當初配置的 `new` 形式選擇對應的 `delete` 形式（`new` 配 `delete`、`new[]` 配 `delete[]`），混用必導致未定義行為。
- 使用 `new` 與 `delete` 時仔細檢查配對關係；同一個函式若包含多個 `new` 與 `new[]`，極容易混亂配對。
- 盡量縮小函式規模，減少在同一作用域內管理多種裸配置形式的機會。

**筆者實務補充**
- 在 Modern C++ 中，99% 的動態陣列需求應直接改用 `std::vector<T>`（必要時才用 `std::make_unique<T[]>(n)`），從源頭消滅手寫 `delete[]` 漏寫方括號的可能；測試階段務必搭配 `-fsanitize=address,undefined`（或 `clang++ -Wmismatched-new-delete`）把靜默的 `new[]`/`delete` 混用攔下。

- **See also**：
  - [Mistake 8：Not using unique_ptrs for exclusive ownership](../ch02/m008-not-using-uniqueptrs-for-exclusive-ownership.md)（用 `std::unique_ptr` 與 `std::unique_ptr<T[]>` 管理獨佔資源）
  - [Mistake 35：Preferring arrays to vectors](../ch05/m035-preferring-arrays-to-vectors.md)（為何大多數情況應優先選擇 `std::vector` 而非原生陣列）
  - [Mistake 38：Dynamic allocation with malloc and free](../ch06/m038-dynamic-allocation-with-malloc-and-free.md)（不可混用 `malloc`/`free` 與 `new`/`delete`）
  - [Mistake 78：Using raw pointers to resources](m078-using-raw-pointers-to-resources.md)（以智慧指標取代裸指標管理動態資源）
- **所以呢**：配對好 `new`/`delete` 避開了記憶體釋放的未定義行為；下一篇 Mistake 80 要檢視 C++98 時代另一個看似體貼、實則處處是坑的歷史設計——**動態例外規格（`throw(T)`）為何反而會讓程式繞過 `catch` 直接崩潰？**
