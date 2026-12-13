# Mistake 76：使用例外時放任資源洩漏（Allowing resource leaks when using exceptions）

> 原書：Ch10 §10.4（Part 3 Classic (premodern) C++ ／ 第 10 章 Exceptions and resources）｜分類：正確性（correctness）｜最低標準：C++98（現代智慧指標解法為 C++11／`std::make_unique` 為 C++14）

在建構子（constructor）裡先配置了動態記憶體或系統資源，接著才做可能失敗的檢查並拋出例外（exception），看起來只要解構子（destructor）寫了 `delete[]` 就沒事；但 C++ 規定**只有建構完成的物件才會執行解構子**，建構中途拋出例外會直接跳過該物件的解構子，讓先前配置的資源悄無聲息地永久洩漏。

---

## 1. 基本概念

- **堆疊展開（stack unwinding）**：當例外被拋出並尋找對應的 `catch` 區塊時，C++ 執行期系統會依建構的反序，自動銷毀目前作用域與沿途堆疊框架中所有「已經建構完成」的區域自動物件。
- **部分建構物件（partially constructed object）**：若某個類別的建構子在執行中途拋出例外，這個物件從未成功誕生，因此**該類別自身的解構子絕不會被呼叫**；不過，該物件中已經建構完成的成員子物件（member subobject）與基底子物件（base subobject），仍會依照標準規則自動解構。
- **建構子拋例外時，四種資源成員的命運比較** *(筆者補充：依據 C++ 標準 `[except.ctor]`)*：

| 成員資源型別 | 建構子拋例外時會自動釋放嗎？ | 原因 | 風險／建議 |
| --- | --- | --- | --- |
| 裸指標（raw pointer，如 `char* text = new char[64]`） | **不會** | 內建指標型別沒有解構子，且外層類別解構子不執行 | **直接記憶體洩漏**；除非拋例外前手動 `delete[]` |
| 系統控制代碼（如 `FILE*`、OS socket fd） | **不會** | 純數值／C 指標型別無解構子 | 檔案描述符或連線耗盡；應包成 RAII 物件 |
| 標準庫值型別／容器（如 `std::string`、`std::vector`） | **會** | 已完整建構的成員子物件會由堆疊展開自動解構 | 最安全，符合 Rule of Zero |
| RAII 智慧指標（如 `std::unique_ptr<char[]>`） | **會** | 智慧指標成員本身已建構完成，自動呼叫 `~unique_ptr()` | 現代 C++ 管理動態資源首選 |

> "The problem is with resource leaks when throwing exceptions from constructors that have allocated dynamic resources, leaving the system in an impaired state. Correctness is more than simply correct computations within a program; it also must consider the effects on the system as a whole." — Ch10 §10.4 Mistake 76 / 導言

---

## 2. 錯誤長什麼樣（全景）

![建構子拋出例外時的堆疊展開與記憶體洩漏](figs/m076-stack-unwinding.png)

- **辨識特徵（code smell）**：
  - 類別持有裸指標成員（例如 `char* text`），並在建構子主體內先執行 `new`／`new[]`／`fopen` 等配置動作，之後才呼叫可能拋出例外的操作（開檔、驗證參數、配置第二筆資源）。
  - 開發者誤以為「解構子已經寫好 `delete[] text;` 了，所以不會漏」。
  - 編譯器警告：`g++ -Wall -Wextra` **不會**對這類邏輯洩漏發出任何警告。
  - Sanitizer 訊息：開啟 `-fsanitize=address,undefined`（含 LeakSanitizer, LSan）執行時，程式結束會直接報出 `ERROR: LeakSanitizer: detected memory leaks` 與 `Direct leak of 64 byte(s) in 1 object(s)`，並精準指回建構子裡的 `operator new[]`。
- **出事層級**：**執行期（runtime）**（靜默資源洩漏；正常路徑完全看不出問題，只有在錯誤路徑觸發例外時才逐步拖垮系統記憶體或控制代碼配額）。

### 2.1 相關語言規則地圖

```text
C++98  [except.ctor] 堆疊展開規則       ---- 建構未完成的物件不呼叫自身解構子，但會解構已建構的子物件（本篇核心）
C++98  RAII 資源管理模式                ---- 將單一資源封裝進專責類別，交由成員子物件自動解構（銜接 Mistake 77）
C++11  std::unique_ptr<T[]>            ---- 標準庫內建陣列 RAII 包裝，免手寫 delete[] 與解構子（銜接 Mistake 8）
C++14  std::make_unique<T[]>(n)        ---- 安全且簡潔地配置動態陣列並交給 unique_ptr 管理
```

---

## 3. 判斷與修正流程

入口：在 code review 看到某個類別的建構子配置了動態資源，且該建構子（或它呼叫的函式）可能拋出例外。

```text
檢查類別是否用裸指標／原始控制代碼管理資源？
    是（例如 char* text = new char[64]）->
        建構子在配置該資源後，還有可能拋出例外嗎？
            有 -> 該物件建構中斷時 ~Class() 不會執行 -> 必定洩漏        ## 4.1 / 4.2
                能否改用標準庫值型別（std::string / std::vector）或智慧指標？
                    可以（現代 C++ 優先）-> 改用 std::unique_ptr / std::string  ## 4.3 / 4.4
                    不行（受限舊標準或特殊底層 API）->
                        選項 1：抽成獨立 RAII 成員類別（最推薦）        ## 4.3 / Mistake 77
                        選項 2：拋出例外前先手動 delete[] 所有已配資源  ## 4.3
            沒有 -> 仍須檢查是否符合 Rule of 3/5 且確認沒有隱藏例外點  ## 4.5
    不是（已全部交給 std::string / unique_ptr / RAII 成員管理）->
        已建構完成的成員會在堆疊展開時自動釋放，無需手動清理            ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：建構子配置記憶體後開檔失敗拋出例外（Listing 10.5）

> "The destructor code for OneLiner correctly handles deallocating the dynamically accessed resource under normal circumstances; however, error conditions thoroughly mess this up. The head object is destroyed when the exception causes the try block to terminate. The foot object should be cleaned up in the same manner, it would appear, but appearances are deceiving here." — Ch10 §10.4 Mistake 76 / Problem

原書 `Listing 10.5` 模擬一個 `Page` 類別，在建構子裡建立兩個 `OneLiner` 物件分別讀取 `header.txt` 與 `footer.txt`。`OneLiner` 建構子會先 `new char[64]` 配置緩衝區，再開檔讀取；如果開檔失敗就拋出例外：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 10.5，補上標頭檔以便編譯）
class OneLiner {
private:
    std::string filename;
    char* text;
public:
    OneLiner(const std::string& filename) : filename(filename), text(0) {
        // 先配置動態記憶體
        text = new char[64];
        std::cout << filename << " allocated\n";
        std::ifstream file(filename.c_str());
        if (file.fail())
            // ⚠ 直接拋出例外：此時物件建構未完成，~OneLiner() 不會被呼叫！
            throw std::string("file " + filename + " inaccessible");
        // read data into text
    }
    ~OneLiner() {
        std::cout << filename << " ~deallocated\n";
        delete [] text;
    }
    char* getText() const { return text; }
};

class Page {
private:
    std::string title;
    char* header;
    char* footer;
public:
    Page(const std::string& title, const std::string& headerfile, const std::string& footerfile)
        : title(title), header(0), footer(0) {
        try {
            // head 成功建構，離開 try 區塊時會正常執行 ~OneLiner()
            OneLiner head(headerfile);
            header = head.getText();
            // ⚠ foot 建構中途開檔失敗拋出例外，64 bytes 動態記憶體洩漏
            OneLiner foot(footerfile);
            footer = foot.getText();
        } catch (const std::string& ex) {
            std::cout << ex << '\n';
        }
    }
};
```

當 `header.txt` 存在但 `footer.txt` 不存在時，輸出只會出現一次 `~deallocated`（屬於 `head`），而 `foot` 的那塊 `char[64]` 從頭到尾都沒有被釋放。

### 4.2 Analysis：為什麼 C++ 刻意不呼叫部分建構物件的解構子

> "The head object is destroyed, releasing dynamic memory. The foot object was never entirely constructed; therefore, it is not cleaned up. Calling a destructor on a partially constructed object would introduce a world of woe, since it would be unclear how to destroy the partial object correctly. Therefore, the destructor does not clean up this object. The foot object leaks the dynamically allocated memory." — Ch10 §10.4 Mistake 76 / Analysis

這不是 C++ 的疏漏，而是刻意且必要的語言設計：
1. **狀態不完整無法安全解構**：解構子的前提是「類別不變式（class invariant）已經成立、所有成員都處於有效狀態」。如果建構子才執行到一半就中斷，解構子根本無從得知哪些指標已經配置、哪些還只是垃圾值，貿然執行解構子只會引發更嚴重的未定義行為（undefined behavior, UB）。
2. **`head` 與 `foot` 的關鍵差異**：`head` 順利走完建構子大括號，屬於**完整建構物件**，因此在 `foot` 拋出例外觸發堆疊展開時，編譯器一定會呼叫 `head.~OneLiner()` 釋放記憶體；反觀 `foot` 在建構子內就 `throw`，編譯器只會幫它清理「已建構完成的成員子物件」（例如 `std::string filename`），卻絕不會呼叫 `foot.~OneLiner()`，於是裸指標 `char* text` 指向的 64 bytes 就成為孤兒記憶體。

### 4.3 Solution：拋出例外前手動釋放，或改用 RAII 與智慧指標（Listing 10.6）

> "The solution is simple: before throwing the exception from the constructor, manually release all allocated dynamic resources—simple! It is simple when you read it, but this approach potentially introduces duplicated clean-up code, strange or convoluted clean-up logic, and possibly the chance of missing some resources, depending on the complexity of the construction." — Ch10 §10.4 Mistake 76 / Solution

> "Modern C++ provides smart pointers to address this more succinctly. The std::unique_ptr and std::shared_ptr implement the RAII pattern, obviating the need for you to do the heavy lifting." — Ch10 §10.4 Mistake 76 / Solution

原書 `Listing 10.6` 先示範在 Classic C++ 裡最直接的止血方式——在建構子 `throw` 之前先手動 `delete[] text;`：

```cpp
// 原書 Listing 10.6 的手動清理做法（僅在無法使用 RAII 時作為備案）
OneLiner(const std::string& filename) : filename(filename), text(0) {
    text = new char[64];
    std::cout << filename << " allocated\n";
    std::ifstream file(filename.c_str());
    if (file.fail()) {
        // 在拋出例外前手動歸還剛剛配置的動態資源
        std::cout << filename << " deallocated dynamic memory\n";
        delete [] text;
        throw std::string("file " + filename + " inaccessible");
    }
    // read data into text
}
```

但原書也明確指出，這只是「不得已才用的苦工」：真正根源是 `OneLiner` 同時攬下「配置／釋放記憶體」與「開檔／讀檔」兩項職責。只要把 `char* text` 改為 `std::unique_ptr<char[]>`（或直接用 `std::string`），資源管理就交給**獨立的 RAII 成員物件**負責——即使 `OneLiner` 建構子在開檔時拋出例外，`text` 成員本身早已完整建構，堆疊展開會自動呼叫 `~unique_ptr()` 歸還記憶體，完全不需要在每個 `throw` 前手寫 `delete[]`。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch10/code/m076-leak-on-throw.cpp`](code/m076-leak-on-throw.cpp) 與 [`notes/ch10/code/m076-manual-cleanup-and-raii.cpp`](code/m076-manual-cleanup-and-raii.cpp)）。

**1. 錯誤版（無 sanitizer）：0 警告、表面正常跑完，但只看到一次 `~deallocated`**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch10/code/m076-leak-on-throw.cpp -o /tmp/m076-bad && /tmp/m076-bad
/tmp/m076_header.txt allocated
/tmp/m076_footer_missing.txt allocated
/tmp/m076_header.txt ~deallocated
file /tmp/m076_footer_missing.txt inaccessible
```

**2. 錯誤版（開啟 ASan／LSan）：立刻抓出建構子拋例外洩漏的 64 bytes**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch10/code/m076-leak-on-throw.cpp -o /tmp/m076-bad-asan && /tmp/m076-bad-asan
/tmp/m076_header.txt allocated
/tmp/m076_footer_missing.txt allocated
/tmp/m076_header.txt ~deallocated
file /tmp/m076_footer_missing.txt inaccessible

=================================================================
==40225==ERROR: LeakSanitizer: detected memory leaks

Direct leak of 64 byte(s) in 1 object(s) allocated from:
    #0 0x7f2ad2eb6357 in operator new[](unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:102
    #1 0x55d996c184bf in OneLiner::OneLiner(std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> > const&) notes/ch10/code/m076-leak-on-throw.cpp:15
    #2 0x55d996c1932b in Page::Page(std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> > const&, std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> > const&, std::__cxx11::basic_string<char, std::char_traits<char>, std::allocator<char> > const&) notes/ch10/code/m076-leak-on-throw.cpp:46
    #3 0x55d996c17c49 in main notes/ch10/code/m076-leak-on-throw.cpp:65
    #4 0x7f2ad1e29d8f in __libc_start_call_main ../sysdeps/nptl/libc_start_call_main.h:58

SUMMARY: AddressSanitizer: 64 byte(s) leaked in 1 allocation(s).
```

**3. 修正版（手動清理與 Modern C++ RAII + ASan／LSan）：0 警告、0 洩漏**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch10/code/m076-manual-cleanup-and-raii.cpp -o /tmp/m076-fix && /tmp/m076-fix
=== 1. 原書 Listing 10.6：拋例外前手動 delete[] ===
/tmp/m076_header.txt allocated
/tmp/m076_footer_missing.txt allocated
/tmp/m076_footer_missing.txt deallocated dynamic memory
/tmp/m076_header.txt ~deallocated
file /tmp/m076_footer_missing.txt inaccessible

=== 2. Modern C++ RAII：unique_ptr 自動釋放且無懸置指標 ===
/tmp/m076_header.txt allocated (unique_ptr)
/tmp/m076_footer_missing.txt allocated (unique_ptr)
file /tmp/m076_footer_missing.txt inaccessible
saved header: Chapter 10 Header
```

### 4.5 筆者補充：原書範例隱藏的懸置指標陷阱與勘誤

*(筆者補充)* 仔細檢視原書 `Listing 10.5` 與 `Listing 10.6`，除了本節主角（建構子拋例外洩漏記憶體）外，還有幾個實務上不可忽視的細節：

1. **`Page::header` 與 `Page::footer` 成為懸置指標（dangling pointer）**：在 `Listing 10.5` 與 `Listing 10.6` 中，`OneLiner head(headerfile);` 是 `try` 區塊內的區域變數，`header = head.getText();` 只是抄下了 `head.text` 的裸位址。一旦離開 `try` 區塊，`head.~OneLiner()` 就會立刻 `delete[] text;`，導致 `Page::header` 指向已釋放的記憶體！後續任何存取 `Page::header` 的程式都會觸發 Use-After-Free（UB）。本篇 `m076-manual-cleanup-and-raii.cpp` 的 Modern C++ 版本直接讓 `Page` 持有 `std::string`，徹底消除此陷阱。
2. **例外型別建議繼承自 `std::exception`**：原書範例以 `throw std::string(...)` 拋出字串；實務上應拋出標準例外類別（如 `std::runtime_error`），方便呼叫端統一以 `catch (const std::exception&)` 接住並取得 `.what()`（另見 Mistake 81）。
3. **原書小註記／勘誤**：
   - `Listing 10.5` 與 `Listing 10.6` 省略了 `#include <iostream>`、`#include <fstream>`、`#include <string>`，且須預先讓 `header.txt` 存在、`footer.txt` 不存在才能重現書中輸出。
   - `Analysis` 段落寫道 `"When the main function runs the try block, it successfully creates the head object."`，實際上 `try` 區塊位於 `Page` 建構子內，而非 `main()` 函式內。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 堆疊展開（stack unwinding） | 拋出例外後、進入 `catch` 前，依建構反序自動銷毀作用域內所有已完整建構物件的過程 |
| 部分建構物件（partially constructed object） | 建構子尚未執行完畢就因例外中斷的物件；其自身解構子不會被呼叫，但已建構的子物件會解構 |
| 資源洩漏（resource leak） | 動態記憶體、檔案控制代碼、鎖等資源取得後失去參照或未釋放，導致系統可用資源逐步耗盡 |
| RAII（Resource Acquisition Is Initialization） | 將資源生命週期綁定到物件生命週期，建構取得、解構自動釋放的 C++ 核心設計模式 |
| 懸置指標（dangling pointer） | 指向已被釋放記憶體位址的指標，再次解參考會造成 Use-After-Free 未定義行為 |

---

## 6. 重點整理

**原書 Recommendations**
- 若必須在建構子裡直接管理動態資源，務必在經由例外離開建構子前，妥善刪除所有已配置的動態資源。
- 確認解構子能完整釋放類別持有的所有動態資源。
- 牢記**只有完全建構成功的物件才會呼叫解構子**。
- 盡最大努力改用 **RAII** 模式來管理資源，而非在建構子裡手寫繁瑣的手動清理。

**筆者實務補充**
- 在 CI／測試流程啟用 `-fsanitize=address,undefined`（含 LeakSanitizer），並針對「建構子中途失敗拋出例外」的路徑撰寫單元測試，才能抓出只在異常分支發生的隱性洩漏。

- **See also**：
  - [Mistake 8：Not using unique_ptrs for exclusive ownership](../ch02/m008-not-using-uniqueptrs-for-exclusive-ownership.md)（標準庫實作獨佔指標資源的 RAII 方案）
  - [Mistake 9：Not using shared_ptrs for shared ownership](../ch02/m009-not-using-sharedptrs-for-shared-ownership.md)（標準庫實作共享指標資源的 RAII 方案）
  - [Mistake 77：Failing to use the RAII pattern](m077-failing-to-use-the-raii-pattern.md)（更優雅且通用的動態資源管理架構）
- **所以呢**：在建構子每個 `throw` 前手動 `delete[]` 終究治標不治本；下一篇 Mistake 77 要直接拆解 C++ 資源管理的基石——**如何正確實作 RAII 模式，避免洩漏也避免雙重釋放（double free）？**
