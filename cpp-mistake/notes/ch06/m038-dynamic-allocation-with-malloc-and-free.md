# Mistake 38：使用 `malloc` 與 `free` 做動態記憶體配置（Dynamic allocation with malloc and free）

> 原書：Ch6 §6.3（Part 2 Transitional C++ ／ 第 6 章 Better premodern C++）｜分類：正確性（correctness）／有效性（effectiveness）｜最低標準：C++98（現代替代 `std::unique_ptr`／`std::make_unique` 為 C++11／C++14）

C 語言的 `malloc` 與 `free` 只負責搬運「一塊沒有型別的原始位元組」，完全不懂什麼是 C++ 物件：它們**不會計算型別大小、不會呼叫建構子，也不會呼叫解構子**。在 C++ 裡繼續用 `malloc`／`free`，輕則算錯位元組數導致堆積緩衝區溢位（heap buffer overflow）或漏放資源，重則對未建構的 `std::string` 或虛擬物件操作而直接當機，一旦跟 `new`/`delete` 混用更是標準明定的未定義行為（UB）。

---

## 1. 基本概念

- **原始記憶體配置（raw allocation）vs 物件生命週期（object lifetime）**：`std::malloc(size)` 只向配置器要 `size` bytes 的未初始化記憶體並回傳 `void*`；`new T(...)` 則是兩步合一——先配置正確大小與對齊的記憶體，再立刻呼叫 `T` 的建構子建立物件生命週期與類別不變式（class invariant）。對應地，`delete p` 先呼叫解構子清理內部資源，再歸還記憶體；`std::free(p)` 則完全跳過解構子。
- **配置與釋放必須嚴格成對**：C++ 裡共有三組獨立的動態配置配對——`malloc`/`free`、`new`/`delete`、`new[]`/`delete[]`——任何跨組混用（例如 `new[]` 配 `free` 或 `malloc` 配 `delete`）都是未定義行為。
- **四種動態記憶體管理方式比較** *(筆者補充)*：

| 方案 | 最低標準 | 呼叫建構子／解構子 | 型別安全 | 自動防洩漏（RAII） |
| --- | --- | --- | --- | --- |
| `malloc` / `free`（本篇錯誤） | C89 / C++98 | **皆不呼叫** | 無（須手算 `sizeof`＋強制轉型） | 無（極易忘記 `free`） |
| `new` / `delete`（原書修正） | C++98 | 自動呼叫 | 編譯期檢查型別 | 否（須手動成對 `delete`） |
| `std::unique_ptr` / `make_unique` | C++11 / C++14 | 自動呼叫 | 編譯期檢查型別 | **是（離開作用域自動釋放）** |
| `std::vector` / `std::string` | C++98 | 自動呼叫 | 編譯期檢查型別 | **是（取代幾乎所有 `new[]`）** |

> "C provides the malloc and free pair of memory allocation and deallocation operators. As with C++ dynamic resource allocation using new and delete, whatever is obtained with malloc should be freed with free." — Ch6 §6.3 Mistake 38 / Problem

---

## 2. 錯誤長什麼樣（全景）

![Mistake 38：malloc / free（原始位元組）vs new / delete 與 unique_ptr（完整物件生命週期）](figs/m038-malloc-vs-new.png)

- **辨識特徵（code smell）**：
  - 在 C++ 程式碼中出現 `(T*)malloc(sizeof(...))`、`calloc`、`realloc` 或 `free(...)`，特別是配置含有成員建構子、解構子或 `std::string`／`std::vector`／虛擬函式的 `struct`/`class`。
  - 類別建構子用 `new[]` 配置，解構子卻呼叫 `free()`（或反之）。
  - 編譯器警告：GCC 11 在同一函式內偵測到 `malloc` 配 `delete` 時會給 `[-Wmismatched-new-delete]`，但對 `malloc(sizeof(int))` 轉成 `double*` 或跳過建構子幾乎**靜默放行**。
  - Sanitizer 訊息：開啟 `-fsanitize=address,undefined` 後，ASan 會立即抓出 `heap-buffer-overflow`（寫入 8 bytes 到 4-byte 區域）、`SEGV`（對未建構的 `std::string` 賦值）與 `alloc-dealloc-mismatch (operator new [] vs free)`／`(malloc vs operator delete)`。
- **出事層級**：**執行期（runtime）**（堆積溢位、未初始化物件崩潰、靜默資源洩漏、配置器損毀 UB）。

### 2.1 相關語言規則地圖

```text
C++98  new / delete 與 new[] / delete[]   ---- 型別安全且自動呼叫建構子與解構子（本篇核心）
C++98  RAII 資源管理模式                   ---- 以物件生命週期綁定資源釋放（見 Mistake 77）
C++11  std::unique_ptr<T>                 ---- 取代裸 new/delete，徹底消滅忘記 delete（見 Mistake 8）
C++14  std::make_unique<T>(...)           ---- 連顯式 new 都免寫，同時確保例外安全
```

---

## 3. 判斷與修正流程

入口：在 C++ 程式碼中看到 `malloc`、`calloc`、`realloc` 或 `free`。

```text
看到 malloc / free ->
    是否為了呼叫某個強制要求用 free() 釋放的 C 函式庫 API？
        是 -> 用 std::unique_ptr<T, decltype(&std::free)> 包裝（自訂 deleter）  ## 4.5
              且絕不可用它配置非 trivial 的 C++ 類別物件                        ## 4.2
        否（一般 C++ 動態配置）->
            需要動態字串或動態陣列？
                是 -> 改用 std::string / std::vector（連 new[] 都免寫）          ## 4.4 / 4.5
            需要動態單一物件（如多型物件）？
                C++14 起 -> std::make_unique<T>(...)（RAII，0 洩漏）             ## 4.4 / 4.5
                僅限 C++98 -> 改用成對 new / delete（陣列用 new[] / delete[]）   ## 4.3
```

---

## 4. 詳細分析

### 4.1 Problem：一段短短的 `malloc` 範例同時藏了五個 bug（Listing 6.5）

> "Listing 6.5 shows two common problems that occur with malloc code:" — Ch6 §6.3 Mistake 38 / Problem（原書接著列出兩點：大小算錯、取得的記憶體沒有初始化）

⚠ 錯誤示範（節錄自原書 `Listing 6.5`）：

```cpp
struct Buffer {
    char* str;
    Buffer(int size) : str(new char[size+1]) { str[0] = '\0'; }
    // ⚠ Bug 5：建構子用 new[]，解構子卻混用 free() -> 未定義行為
    ~Buffer() { free(str); }
};

int main() {
    // ⚠ Bug 1：幫 double* 只配置了 sizeof(int)（4B 而非 8B），編譯器完全不報錯
    double* val = (double*)malloc(sizeof(int));
    std::cout << val << '\n';
    // ⚠ Bug 2：malloc 不呼叫 Buffer 建構子，buf->str 是未初始化垃圾指標
    Buffer* buf = (Buffer*)malloc(sizeof(Buffer));
    std::cout << buf->str << ", size " << strlen(buf->str) << '\n';
    // ⚠ Bug 4：free 不呼叫 ~Buffer()；Bug 3：val 完全忘了釋放而洩漏
    free(buf);
    return 0;
}
```

這 14 行程式碼把 `malloc`／`free` 在 C++ 裡會踩到的所有地雷一次演完。

### 4.2 Analysis：五大缺陷逐一拆解

> "When malloc is called, no constructor is executed, and initialization never occurs." — Ch6 §6.3 Mistake 38 / Analysis

原書逐一點名 `Listing 6.5` 的五個 bug：
1. **手算位元組出錯（型別不安全）**：想配 `double` 卻寫成 `sizeof(int)`（通常只有一半大小），強制轉型 `(double*)` 直接把編譯器靜音，一寫入 `*val` 就發生堆積溢位。
2. **完全跳過建構子**：`malloc(sizeof(Buffer))` 只給未初始化的原始記憶體，`buf->str` 裡裝的是垃圾位址，接著 `strlen(buf->str)` 直接踩中 UB／崩潰。若成員是 `std::string` 或有虛擬函式（`vptr` 未建立），更是一碰就當機。
3. **忘記釋放導致洩漏**：`val` 到 `main` 結束前都沒呼叫 `free(val)`。
4. **完全跳過解構子**：即使物件真的有建構，呼叫 `free(buf)` 也不會執行 `~Buffer()`，內部持有的資源照樣永遠洩漏。
5. **跨家族混用（`new[]` 配 `free`）**：不同配置機制背後可能使用不同堆積或帶有陣列 cookie，混用屬未定義行為。

### 4.3 Solution：改用成對的 `new`／`delete` 與 RAII（Listing 6.6）

> "As shown in listing 6.6, the first problem is handled by new to ensure that whatever entity is obtained is the proper type for the receiving variable—no type-safety bugs can slip through. The second problem is handled by ensuring a constructor is called for every allocation." — Ch6 §6.3 Mistake 38 / Solution

原書 `Listing 6.6` 將配置改為成對的 `new`／`delete` 與 `new[]`／`delete[]`（完整且補上 `delete val;` 的可執行版本見 [`notes/ch06/code/m038-new-raii-good.cpp`](code/m038-new-raii-good.cpp)）：

```cpp
struct Buffer {
    char* str;
    explicit Buffer(int size) : str(new char[size + 1]) { str[0] = '\0'; }
    // 嚴格對應 new[] -> delete[]
    ~Buffer() { delete[] str; }
};

int main() {
    // double* val = new int;  // 編譯期直接報錯，不可能配錯型別
    double* val = new double(3.14);
    Buffer* buf = new Buffer(25); // 自動呼叫 Buffer(25) 建構子
    std::cout << buf->str << ", size " << std::strlen(buf->str) << '\n';
    delete buf; // 自動呼叫 ~Buffer() -> delete[] str
    delete val; // ⚠ 原書 Listing 6.6 漏掉這行，實務須補上或直接改用 unique_ptr
    return 0;
}
```

### 4.4 實測（本機編譯執行）

以下以本機 `g++ 11.4.0` 搭配 `-fsanitize=address,undefined` 實測五種錯誤模式（[`m038-malloc-bugs.cpp`](code/m038-malloc-bugs.cpp)）與修正版（[`m038-new-raii-good.cpp`](code/m038-new-raii-good.cpp)）：

**1. 錯誤版編譯與五種錯誤模式實測**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch06/code/m038-malloc-bugs.cpp -o /tmp/m038-bad
notes/ch06/code/m038-malloc-bugs.cpp:80:16: warning: ‘void operator delete(void*, std::size_t)’ called on pointer returned from a mismatched allocation function [-Wmismatched-new-delete]

$ /tmp/m038-bad skip-ctor
[malloc/free] ctors=0, dtors=0
[after free]  ctors=0, dtors=0
[new]         ctors=1, dtors=0, id=42
[after delete]ctors=1, dtors=1

$ /tmp/m038-bad size-overflow
==49940==ERROR: AddressSanitizer: heap-buffer-overflow on address 0x502000000010
WRITE of size 8 at 0x502000000010 thread T0
0x502000000014 is located 0 bytes to the right of 4-byte region [0x502000000010,0x502000000014)

$ /tmp/m038-bad string-crash
==49942==ERROR: AddressSanitizer: SEGV on unknown address ...
    #6 in std::__cxx11::basic_string<...>::assign(char const*)

$ /tmp/m038-bad new-free-mismatch
==49944==ERROR: AddressSanitizer: alloc-dealloc-mismatch (operator new [] vs free) on 0x503000000070

$ /tmp/m038-bad malloc-delete-mismatch
==49946==ERROR: AddressSanitizer: alloc-dealloc-mismatch (malloc vs operator delete) on 0x502000000010
```

**2. 修正版（成對 `new`/`delete`＋Modern C++ `std::unique_ptr`／`std::string`，ASan／LSan 0 洩漏）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch06/code/m038-new-raii-good.cpp -o /tmp/m038-good && /tmp/m038-good
=== 1. 修正原書 Listing 6.6（成對 new/delete，補上 delete val） ===
*val=3.14
buf="", size 0

=== 2. Modern C++：std::unique_ptr + std::string（RAII 自動釋放） ===
*val=3.14, buf size=0, text size=0
```

### 4.5 筆者補充：現代 C++ 連裸 `new`/`delete` 都應交給智慧指標與容器

*(筆者補充)*
1. **Modern C++ 優先用 `std::unique_ptr`／`std::string`／`std::vector`**：原書 `Listing 6.6` 自己就示範了「用裸 `new` 還是很容易忘記寫 `delete val;`」的活教材！把 `double*` 換成 `std::make_unique<double>(3.14)`、把 `char*` 換成 `std::string`，就能在編譯期與執行期雙重消滅洩漏與 Big 3 負擔。
2. **與 C API 互操作不得不配 `free()` 時**：若某個 C 函式回傳由 `malloc` 配置的緩衝區（如 `strdup`），可用自訂刪除器的智慧指標 `std::unique_ptr<char, decltype(&std::free)> p(raw, &std::free);` 確保異常與早退路徑都不會漏掉 `free()`。
3. **原書小註記／勘誤**：
   - `Listing 6.6` 標題誤植為 `"Using new and free in a disciplined manner"`（應為 `new and delete`）。
   - `Listing 6.6` 的 `main()` 配置了 `double* val = new double;` 卻依然**忘了呼叫 `delete val;`**（自己重蹈 Analysis 剛指出的第三個 bug：記憶體洩漏），且兩個 listing 均省略 `#include <cstdlib>`／`<cstring>`／`<iostream>`。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| `std::malloc` / `std::free` | C 標準函式庫的原始位元組配置與釋放函式，不呼叫建構子與解構子 |
| `new` / `delete` | C++ 動態物件配置與釋放運算子，型別安全且自動執行建構與解構 |
| `alloc-dealloc-mismatch` | ASan 偵測到的跨家族配置釋放混用錯誤（如 `new[]` 配 `free` 或 `malloc` 配 `delete`） |
| 堆積緩衝區溢位（heap buffer overflow） | 寫入超過動態配置區域長度的記憶體，破壞堆積中繼資料或相鄰物件 |
| RAII（Resource Acquisition Is Initialization） | 將資源的取得與釋放綁定在物件建構子與解構子的管理模式 |

---

## 6. 重點整理

**原書 Recommendations**
- 將所有 `malloc` 呼叫改為 `new`，將所有 `free` 呼叫改為 `delete`。
- 牢記每一個 `new` 都必須對應一個 `delete`，每一個 `new[]` 都必須對應一個 `delete[]`，絕不跨組混用。

**筆者實務補充**
- 在 Modern C++ 中更進一步：用 `std::vector`／`std::string` 取代 `new[]`/`delete[]`，用 `std::make_unique` 取代裸 `new`/`delete`——只要不寫裸指標所有權，就不會像原書 `Listing 6.6` 一樣剛提醒完自己還是漏了 `delete val;`。

- **See also**：
  - [Mistake 77：Failing to use the RAII pattern](../ch10/m077-failing-to-use-the-raii-pattern.md)（RAII 模式詳解）
  - [Mistake 78：Using raw pointers to resources](../ch10/m078-using-raw-pointers-to-resources.md)（裸指標造成資源洩漏與智慧指標替代）
  - [Mistake 79：Mixing new and delete forms](../ch10/m079-mixing-new-and-delete-forms.md)（混用 `new`/`delete[]` 與 `new[]`/`delete` 的陣列 cookie 崩潰機制）
- **所以呢**：擺脫 `malloc`/`free` 後，另一個同樣繞過 C++ 型別系統的 C 語言老習慣是用 `union` 硬轉型——下一篇 [Mistake 39](m039-using-unions-for-type-conversion.md) 要看為什麼在 C++ 讀取 `union` 的非啟動成員屬於未定義行為。
