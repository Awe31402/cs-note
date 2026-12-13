# Mistake 54：混淆複製指定運算子與複製建構子語意（Mistaking operator= and copy constructor semantics）

> 原書：Ch8 §8.5（Part 3 Classic (premodern) C++ ／ 第 8 章 Maintaining the class invariant）｜分類：正確性（correctness）、可讀性（readability）｜最低標準：C++98（移動語意補充為 C++11）

當類別持有動態配置的記憶體、檔案控制代碼或連線等資源時，如果把複製建構子（copy constructor）與複製指定運算子（copy assignment operator, `operator=`）混為一談，甚至放任編譯器自動產生淺層複製版本，兩個物件就會默默共用同一塊底層資源。結果不僅修改一個物件會把另一個物件的資料蓋掉，離開作用域解構時更會對同一塊記憶體重複釋放（double-free），直接引發未定義行為與程式崩潰。

---

## 1. 基本概念

- **目標物件狀態的根本差異**：
  - **複製建構子（copy constructor）**：用來**建立全新物件**，目標是一塊**尚未初始化的原始記憶體（uninitialized raw memory）**，裡面沒有舊資源需要釋放。
  - **複製指定運算子（copy assignment operator, `operator=`）**：用來**覆寫已存在的物件**，目標是**已經初始化完成且可能正持有資源的物件**，必須考慮自我指定（self-assignment）以及舊資源的覆寫或安全釋放。
- **語法陷阱：`T b = a;` 不是呼叫 `operator=`！**：在 C++ 中，寫在**變數宣告**裡的 `=`（如 `InputReader ir3 = ir2;`）屬於**複製初始化（copy-initialization）**，呼叫的是**複製建構子**；只有對**已經宣告存在的變數**執行 `ir4 = ir3;` 才會呼叫複製指定運算子 `operator=`。
- **淺層複製（shallow copy）與深層複製（deep copy）**：編譯器預設產生的複製操作只做逐成員複製（member-wise copy）。當成員是裸指標（raw pointer）時，只複製指標位址值（淺層複製），導致多個物件指向同一塊資源；深層複製則會為目標物件配置獨立的資源並複製內容。
- **C++11 特殊成員函式（Rule of 5）與編譯器自動產生規則** *(筆者補充：整合原書 Problem／Solution 與 C++11 標準 `[class.copy]`)*：

| 特殊成員函式 | 簽章範例 | 目標物件狀態 | 常見觸發語法 | 若手動宣告移動操作時的自動產生行為（C++11+） |
| --- | --- | --- | --- | --- |
| 解構子（destructor） | `~T()` | 已初始化（即將銷毀） | 離開作用域、`delete` | 若未宣告則自動產生；手動宣告會抑制移動操作產生 |
| 複製建構子（copy ctor） | `T(const T&)` | **未初始化** | `T b(a);`、`T b = a;`、傳值參數／回傳 | 若自訂 move ctor 或 move assign，**不會自動產生（implicitly deleted）** |
| 複製指定運算子（copy assign） | `T& operator=(const T&)` | **已初始化** | `b = a;`（`b` 已存在） | 若自訂 move ctor 或 move assign，**不會自動產生（implicitly deleted）** |
| 移動建構子（move ctor，C++11） | `T(T&&) noexcept` | **未初始化** | `T b(std::move(a));`、從右值建構 | 若自訂 copy／dtor／move assign，**不會自動產生** |
| 移動指定運算子（move assign，C++11） | `T& operator=(T&&) noexcept` | **已初始化** | `b = std::move(a);` | 若自訂 copy／dtor／move ctor，**不會自動產生** |

> "The copy constructor is called when a new object is created and is currently uninitialized—it is raw memory, whether stack- or heap-based. The copy assignment operator is called when an existing, initialized target object is overwritten with source object values. The difference is whether the target object is uninitialized or initialized—the meaning subtly differs between the two." — Ch8 §8.5 Mistake 54 / Problem

---

## 2. 錯誤長什麼樣（全景）

![淺層複製造成的指標共享、資料覆蓋與深層複製建構／指定對比](figs/m054-copy-vs-assign-memory.png)

- **辨識特徵（code smell）**：
  - 類別裡有**裸指標成員**（如 `std::string* filenames;`）與**自訂解構子**（`delete[] filenames;`），卻沒有對應的複製建構子與複製指定運算子（違反 Rule of 3 / Rule of 5）。
  - 看到 `InputReader ir3 = ir2;` 的等號就誤以為走的是 `operator=`，忽略了它其實走複製建構子（這點連原書 `Listing 8.8`/`8.9` 的標註也不慎寫錯，詳見 §4.5）。
  - 編譯器警告：單開 `-Wall -Wextra` 時 GCC 11 預設不會報錯，但加上 `-Wdeprecated-copy-dtor` 會立刻跳出 `warning: implicitly-declared 'constexpr InputReader::InputReader(const InputReader&)' is deprecated ... because 'InputReader' has user-provided 'InputReader::~InputReader()'`。
  - Sanitizer 訊息：開啟 `-fsanitize=address,undefined` 執行時，AddressSanitizer（ASan）會在離開 `main()` 執行第二個物件解構子的 `delete[] filenames;` 時，立即回報 `ERROR: AddressSanitizer: heap-use-after-free`（無 sanitizer 執行則直接 `Segmentation fault`）。
- **出事層級**：**執行期（runtime）**（靜默資料互相覆寫、雙重釋放記憶體、UB 與分段錯誤）。

### 2.1 相關語言規則地圖

```text
C++98  Rule of 3（dtor / copy ctor / copy assign）  ---- 管理資源的類別三者缺一不可（本篇核心）
C++98  copy-initialization（T b = a;）              ---- 呼叫 copy ctor 而非 operator=
C++11  Rule of 5（+ move ctor / move assign）       ---- 自訂任一 move 操作會抑制 copy 與另一 move 自動產生
C++11  [depr.impldec]                               ---- 有自訂 dtor 或另一 copy 時，隱式產生 copy 已棄用
C++11  Rule of Zero（std::vector / unique_ptr）     ---- 改用標準容器即可徹底免去手寫 Big 3 / Big 5
```

---

## 3. 判斷與修正流程

入口：類別內持有動態配置資源（或需要複製物件），或在 code review 看到 `T b = a;`／`b = a;`。

```text
這個類別是否直接管理裸指標或其他獨佔動態資源？
    不是（全為標準值型別／容器，如 std::vector<std::string>）->
        採 Rule of Zero，不手寫特殊成員函式（讓編譯器安全生成）        ## 4.5
    是（自行 new / delete[] 管理資源）->
        先確認需求：這個類別允許被複製嗎？
            不允許 -> 明確將 copy ctor 與 copy assign 設為 = delete    ## 4.1
            允許 -> 必須同時實作 Rule of 3（C++11 起建議補齊 Rule of 5）
                1. 複製建構子（目標未初始化）->
                    在成員初始化串列 new 新空間，再逐一複製元素         ## 4.3
                2. 複製指定運算子（目標已初始化）->
                    所有實例容量永遠相同嗎？
                        是 -> 檢查自我指定後直接覆寫既有緩衝與 count    ## 4.3 / 4.4
                        否（容量可能不同）->
                            不可先 delete[] 再 new（有例外安全風險）！
                            改用 copy-and-swap（同時保自我指定＋強例外安全）## 4.3 / 4.5
                3. 補寫移動建構子／移動指定時 ->
                    記得標 noexcept 並將來源指標歸零（nullptr）        ## 4.3 / 4.4
```

![複製建構子與複製指定運算子的呼叫語法與執行步驟](figs/m054-syntax-dispatch.png)

---

## 4. 詳細分析

### 4.1 Problem：預設淺層複製讓多個物件共用同一塊動態陣列（Listing 8.8）

> "The compiler generously provides its default versions, since the developer did not provide a copy constructor or copy assignment operator. Each of these provided versions uses shallow copy semantics, copying the value from the source instance variable to the target instance variable." — Ch8 §8.5 Mistake 54 / Problem

原書 `Listing 8.8` 的 `InputReader` 用裸指標 `std::string* filenames` 管理一塊長度為 5 的動態陣列，也寫了解構子 `delete[] filenames;`，卻**完全沒寫**複製建構子與複製指定運算子：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 8.8，補齊標頭檔以便編譯）
#include <iostream>
#include <stdexcept>
#include <string>

class InputReader {
private:
    std::string* filenames; // ⚠ 裸指標持有動態陣列，卻未自訂複製建構子與 operator=
    int count;
public:
    InputReader() : filenames(new std::string[5]), count(0) {}
    ~InputReader() { delete[] filenames; }
    void addFileName(const std::string& n) {
        if (count == 5)
            throw std::runtime_error("too many files specified");
        filenames[count++] = n;
    }
    int getCount() const { return count; }
    const std::string& operator[](int index) {
        return filenames[index];
    }
};

int main() {
    InputReader ir1;
    ir1.addFileName("statistics.txt");
    InputReader ir2(ir1);                  // 呼叫預設複製建構子（淺層複製指標）
    ir2.addFileName("numbers.txt");
    InputReader ir3 = ir2;                 // 註：這是複製初始化，呼叫的同樣是複製建構子（見 §4.5 勘誤）
    ir3.addFileName("categories.txt");
    ir1.addFileName("questions.txt");      // ⚠ 寫入共享陣列 [1]，覆蓋了 numbers.txt！

    for (int i = 0; i < ir1.getCount(); ++i)
        std::cout << ir1[i] << '\n';
    for (int i = 0; i < ir2.getCount(); ++i)
        std::cout << ir2[i] << '\n';
    for (int i = 0; i < ir3.getCount(); ++i)
        std::cout << ir3[i] << '\n';
    return 0; // ⚠ ir3、ir2、ir1 依序 delete[] 同一個位址 -> 雙重釋放（UB）
}
```

### 4.2 Analysis：資料互相覆寫與解構時的雙重釋放

> "The default copy constructor and copy assignment operator made a shallow copy of the filenames pointer, sharing the array data. Each reader updates the next element independently of the others, causing data corruption. This situation causes unexpected output and dangerously wrong behavior, including a double deletion." — Ch8 §8.5 Mistake 54 / Analysis

逐步追蹤 `main()` 裡每一個物件的 `count` 與那塊**唯一**的共用陣列，就能看清災難是如何一步步發生的：
1. `ir1.addFileName("statistics.txt")` → 共用陣列 `[0] = "statistics.txt"`，`ir1.count = 1`。
2. `InputReader ir2(ir1)` → 淺層複製讓 `ir2.filenames == ir1.filenames`、`ir2.count = 1`；接著 `ir2.addFileName("numbers.txt")` → `[1] = "numbers.txt"`，`ir2.count = 2`（此時 `ir1.count` 仍是 `1`！）。
3. `InputReader ir3 = ir2` → `ir3.filenames` 同樣指向同一塊陣列、`ir3.count = 2`；接著 `ir3.addFileName("categories.txt")` → `[2] = "categories.txt"`，`ir3.count = 3`。
4. `ir1.addFileName("questions.txt")` → 因為 `ir1` 以為自己只有 1 個元素（`ir1.count == 1`），於是把 `"questions.txt"` 寫入共用陣列的索引 `[1]`，**直接把 `ir2` 剛剛放進去的 `"numbers.txt"` 覆寫掉**！
5. 最後離開 `main()` 作用域時，`ir3`、`ir2`、`ir1` 依建構逆序執行 `~InputReader()`，對同一個 `filenames` 指標連續呼叫三次 `delete[]`，觸發雙重釋放（double-free）與 `Segmentation fault`。

### 4.3 Solution：區分未初始化與已初始化目標，實作深層複製與移動語意（Listing 8.9、8.10）

> "In the case of the copy constructor, the new instance is uninitialized; therefore, a new dynamic array must be created in the initializer list. The copy of the existing values is done in the constructor body." — Ch8 §8.5 Mistake 54 / Solution

修正的第一步，是為 `InputReader` 明確實作深層複製的複製建構子與複製指定運算子（對應原書 `Listing 8.9`）。請特別留意兩者的結構差異：
- **複製建構子**：目標物件尚未初始化，因此在成員初始化串列裡以 `new std::string[5]` 配置全新陣列，再於建構子本體複製元素。
- **複製指定運算子**：目標物件已經初始化完成且**原本就擁有自己獨立的固定長度陣列**，因此無需重新配置，直接覆寫既有元素與 `count` 並回傳 `*this`（實務上應加上自我指定檢查 `if (this == &r) return *this;`）：

```cpp
// 正確寫法（對應原書 Listing 8.9，補上自我指定檢查）
class InputReader {
private:
    std::string* filenames;
    int count;
public:
    InputReader() : filenames(new std::string[5]), count(0) {}
    ~InputReader() { delete[] filenames; }

    // 複製建構子：目標為未初始化記憶體 -> 必須配置新陣列並複製內容
    InputReader(const InputReader& r)
        : filenames(new std::string[5]), count(r.count) {
        for (int i = 0; i < r.count; ++i)
            filenames[i] = r.filenames[i];
    }

    // 複製指定運算子：目標已初始化並已有獨立陣列 -> 覆寫元素並更新 count
    InputReader& operator=(const InputReader& r) {
        if (this == &r) return *this; // 保護自我指定（詳見 Mistake 65）
        for (int i = 0; i < r.count; ++i)
            filenames[i] = r.filenames[i];
        count = r.count;
        return *this;
    }
    // ... 其餘成員同 Listing 8.9
};
```

若類別改為**可變容量**（每個物件的 `capacity` 可能不同），目標物件既有陣列的大小可能與來源不符。原書 `Listing 8.10` 給出了一個基本版本，並提醒讀者其中仍潛藏自我指定（以及見 §4.5 的例外安全）風險：

```cpp
// 節錄自原書 Listing 8.10（示範不同容量時的重新配置；注意未處理自我指定與例外安全）
InputReader& operator=(const InputReader& r) {
    if (capacity != r.capacity) {
        delete[] filenames;
        filenames = new std::string[r.capacity];
        capacity = r.capacity;
    }
    for (int i = 0; i < r.capacity; ++i)
        filenames[i] = r.filenames[i];
    count = r.count;
    return *this;
}
```

> "Modern C++ modifies how default members are generated. If only a move constructor is provided, the compiler will not automatically generate a copy constructor, copy assignment operator, or move assignment operator. If only a move assignment operator is provided, the compiler will not automatically generate a copy constructor, copy assignment operator, or move constructor." — Ch8 §8.5 Mistake 54 / Solution

在現代 C++（C++11 起）中，若進一步為資源管理類別補上移動語意（move semantics），同樣必須區分「未初始化（move ctor）」與「已初始化（move assign，需先釋放舊陣列並檢查自我移動）」：

```cpp
// 節錄自原書 Solution（C++11 移動建構子與移動指定運算子；實務上建議補上 noexcept）
InputReader(InputReader&& r) noexcept
    : filenames(r.filenames), count(r.count) {
    r.filenames = nullptr;
    r.count = 0;
}

InputReader& operator=(InputReader&& r) noexcept {
    if (this != &r) {
        delete[] filenames;       // 目標已初始化，須先釋放舊資源
        filenames = r.filenames;
        count = r.count;
        r.filenames = nullptr;
        r.count = 0;
    }
    return *this;
}
```

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch08/code/m054-shallow-copy.cpp`](code/m054-shallow-copy.cpp) 與 [`notes/ch08/code/m054-deep-copy.cpp`](code/m054-deep-copy.cpp)）。

**1. 錯誤版（加 `-Wdeprecated-copy-dtor`）：編譯器親自證實 `ir3 = ir2` 呼叫的是複製建構子**

```text
$ g++ -std=c++20 -Wall -Wextra -Wdeprecated-copy-dtor -O0 -g notes/ch08/code/m054-shallow-copy.cpp -o /tmp/m054-warn
notes/ch08/code/m054-shallow-copy.cpp: In function ‘int main()’:
notes/ch08/code/m054-shallow-copy.cpp:28:24: warning: implicitly-declared ‘constexpr InputReader::InputReader(const InputReader&)’ is deprecated [-Wdeprecated-copy-dtor]
   28 |     InputReader ir2(ir1);    // 呼叫編譯器預設複製建構子（淺層複製 filenames 指標）
      |                        ^
notes/ch08/code/m054-shallow-copy.cpp:13:5: note: because ‘InputReader’ has user-provided ‘InputReader::~InputReader()’
   13 |     ~InputReader() { delete[] filenames; } // 三個物件解構時會對同一位址連續 delete[]！
      |     ^
notes/ch08/code/m054-shallow-copy.cpp:30:23: warning: implicitly-declared ‘constexpr InputReader::InputReader(const InputReader&)’ is deprecated [-Wdeprecated-copy-dtor]
   30 |     InputReader ir3 = ir2;   // 注意：這是 copy-initialization，呼叫的同樣是複製建構子！
      |                       ^~~
```

**2. 錯誤版執行（無 sanitizer 與開啟 ASan）：資料遭覆寫且結束時崩潰**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch08/code/m054-shallow-copy.cpp -o /tmp/m054-bad && /tmp/m054-bad
--- ir1 ---
statistics.txt
questions.txt
--- ir2 ---
statistics.txt
questions.txt
--- ir3 ---
statistics.txt
questions.txt
categories.txt
Segmentation fault (core dumped)
```

開啟 `-fsanitize=address,undefined` 後，ASan 精準抓出第二次 `delete[]` 讀取已被釋放的 168-byte 堆積區塊（8 bytes array cookie + 5 × 32 bytes `std::string`）：

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch08/code/m054-shallow-copy.cpp -o /tmp/m054-bad-asan && /tmp/m054-bad-asan
--- ir1 ---
statistics.txt
questions.txt
--- ir2 ---
statistics.txt
questions.txt
--- ir3 ---
statistics.txt
questions.txt
categories.txt
=================================================================
==35334==ERROR: AddressSanitizer: heap-use-after-free on address 0x50f000000040 at pc 0x55cacbaba82d bp 0x7ffc87cfaa20 sp 0x7ffc87cfaa10
READ of size 8 at 0x50f000000040 thread T0
    #0 0x55cacbaba82c in InputReader::~InputReader() notes/ch08/code/m054-shallow-copy.cpp:13
    #1 0x55cacbab9f3e in main notes/ch08/code/m054-shallow-copy.cpp:44
...
freed by thread T0 here:
    #0 0x7f0026ab73af in operator delete[](void*, unsigned long)
    #1 0x55cacbabaa42 in InputReader::~InputReader() notes/ch08/code/m054-shallow-copy.cpp:13
SUMMARY: AddressSanitizer: heap-use-after-free notes/ch08/code/m054-shallow-copy.cpp:13 in InputReader::~InputReader()
==35334==ABORTING
```

**3. 修正版（深層複製＋真實 `operator=` 呼叫＋Rule of 5＋copy-and-swap，開啟 ASan／UBSan）：0 警告、0 錯誤**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch08/code/m054-deep-copy.cpp -o /tmp/m054-good && /tmp/m054-good
=== 1. 驗證複製建構子與 operator= 的真實呼叫時機 ===
[default ctor] 新建物件
[copy ctor] 配置新陣列並深層複製
[copy ctor] 配置新陣列並深層複製
[default ctor] 新建物件
[copy assign operator=] 覆寫既有物件內容
[copy assign operator=] 覆寫既有物件內容
[move ctor] 轉移資源所有權
ir1 (2): statistics.txt questions.txt
ir2 (2): statistics.txt numbers.txt
ir3 (3): statistics.txt numbers.txt categories.txt
ir5 (moved from ir4) (3): statistics.txt numbers.txt categories.txt
=== 2. 可變容量 + copy-and-swap 測試 ===
small capacity=10, count=3, last=z.txt
```

從追蹤輸出可以清楚看見：`InputReader ir2(ir1);` 與 `InputReader ir3 = ir2;` **連續兩次印出 `[copy ctor]`**；直到先建立 `InputReader ir4;` 再執行 `ir4 = ir3;` 時，才真正印出 `[copy assign operator=]`！

### 4.5 筆者補充：Copy-and-Swap、Rule of Zero 與原書勘誤

*(筆者補充)* 以下三點是閱讀本節時最容易踩坑或值得延伸的實務知識：

1. **原書重要勘誤（極具反諷意味的筆誤）**：
   - 在原書 `Listing 8.8`（callout ❸）與 `Listing 8.9`（callout ❹）中，作者把 `InputReader ir3 = ir2;` 標註成呼叫 **copy assignment operator**（`"The compiler default copy assignment operator is called..."`／`"Calls the user-written copy assignment operator"`）。但正如上面 GCC 警告與實測輸出所證實的，`T x = y;` 是 **copy-initialization**，呼叫的是**複製建構子**；這意味著原書 `Listing 8.9` 的 `main()` 從頭到尾**根本沒有執行到**新寫的 `operator=`！（作者剛好掉進了 Mistake 54 標題本身的陷阱。）
   - 此外，`Listing 8.8` 與 `Listing 8.9` 均省略了 `#include <iostream>`、`#include <stdexcept>`、`#include <string>`；`Analysis` 段內文將 `"second and third readers"` 誤拼為 `"second- and third-grade readers"`。
2. **`Listing 8.10` 的真實隱患：不只自我指定，更是例外安全問題**：原書在 `Listing 8.10` 前提醒「若發生自我指定會失敗」——其實因為該函式有 `if (capacity != r.capacity)` 條件，自我指定時不會進入 `delete[]` 分支，頂多是多跑一遍無意義的迴圈。真正更致命的風險是**例外安全（exception safety）**：當 `capacity != r.capacity` 時，它**先 `delete[] filenames;`** 再呼叫 `new std::string[r.capacity]`；萬一 `new[]` 記憶體不足拋出 `std::bad_alloc`，`filenames` 就成了懸置指標（dangling pointer），等物件解構時仍會 double-free！標準解法是 **copy-and-swap 慣用法**（見 `code/m054-deep-copy.cpp` 的 `ResizableInputReader`）：先在參數傳值時建構臨時副本，成功後才以 `noexcept` 的 `swap` 交換指標，一舉同時解決自我指定安全與強例外安全保證（strong exception guarantee）。
3. **Modern C++ 的終極解——Rule of Zero 與 `noexcept`**：原書也在 `Listing 8.8` callout ❶ 承認裸指標陣列只是為了教學簡化。實務上直接改用 `std::vector<std::string> filenames;`，就完全不需要手寫解構子、複製建構子、複製指定、移動建構子或移動指定（**Rule of Zero**），天然享有深層複製、移動語意與強例外安全。若真的必須手寫移動操作，務必加上 `noexcept`（原書 Solution 片段未加），否則 `std::vector` 擴容搬移元素時會被迫退回昂貴的複製（詳見 Mistake 1）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 複製建構子（copy constructor） | 以既有同型別物件為來源，將**尚未初始化**的新物件建構完成的特殊建構子 |
| 複製指定運算子（copy assignment operator） | 將來源物件的值複製到**已初始化**目標物件的 `operator=` 成員函式 |
| 複製初始化（copy-initialization） | 宣告新變數時使用 `=` 語法（如 `T b = a;`），呼叫的是複製建構子而非 `operator=` |
| 淺層複製（shallow copy） | 僅逐成員複製數值與指標位址，使多個物件共用同一份底層動態資源 |
| 深層複製（deep copy） | 為目標物件配置獨立的底層資源並逐一複製內容，確保物件彼此狀態隔離 |
| 自我指定（self-assignment） | 將物件指定給自己（如 `a = a;` 或透過別名指標／參考指向同一物件） |
| 雙重釋放（double-free / double deletion） | 對同一塊動態配置記憶體重複執行 `delete`／`delete[]`，屬 C++ 未定義行為 |
| Copy-and-Swap 慣用法 | 透過傳值建構副本再 `noexcept` 交換成員來實作 `operator=`，同時確保自我指定與強例外安全 |

---

## 6. 重點整理

**原書 Recommendations**
- 設計每個類別時，務必仔細思考複製指定運算子與複製建構子的運作機制，主動判斷編譯器預設的逐成員複製是否足夠。
- 實作指定運算子時務必處理自我指定（self-assignment），忽略它可能導致未定義行為。
- 牢記兩者的根本語意差異：**複製建構子操作的是未初始化的記憶體，複製指定運算子操作的是已初始化的物件**。
- 只要類別持有動態資源，務必審慎設計初始化與複製期間的資源配置與釋放流程。

**筆者實務補充**
- 在變數宣告中看到 `=`（`T b = a;`）一律記得它呼叫的是**複製建構子**而非 `operator=`；實務程式碼能用 `std::vector`／智慧指標遵守 **Rule of Zero** 就絕不手寫裸指標與 Big 3／Big 5，若必須手寫則用 **copy-and-swap** 搭配 `noexcept` 移動操作。

- **See also**：
  - [Mistake 47：Failing to code the big 3](../ch07/m047-failing-to-code-the-big-3.md)（只要手寫了解構子，就該一併審視複製建構子與複製指定運算子）
  - [Mistake 55：Misunderstanding shallow and deep copy semantics](m055-misunderstanding-shallow-and-deep-copy-semantics.md)（更深入探討獨佔資源下的淺層與深層複製）
  - [Mistake 65：Forgetting to handle self-assignment](../ch09/m065-forgetting-to-handle-self-assignment.md)（持有動態資源時如何安全處理自我指定）
- **所以呢**：釐清了複製建構子與 `operator=` 分別面對「未初始化」與「已初始化」物件之後，下一篇 Mistake 55 會把焦點進一步收斂到動態資源與獨佔資源的複製決策——**淺層複製與深層複製的邊界究竟在哪裡？**
