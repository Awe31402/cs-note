# Mistake 81：未以傳值拋出並以參考捕捉例外（Failing to throw by value and catch by reference）

> 原書：Ch10 §10.9（Part 3 Classic (premodern) C++ ／ 第 10 章 Exceptions and resources）｜分類：正確性（correctness）、有效性（effectiveness）、效能（performance）｜最低標準：C++98（Modern C++ 建議搭配 C++11 `noexcept` 與 `override`）

誤以為「拋指標比較省複製成本」而拋出區域物件指標，會在函式退出的瞬間讓 `catch` 拿到懸置指標（dangling pointer）直接引發當機；改拋堆積配置（`new`）指標又會陷入「誰該負責 `delete`」的所有權死結；而好不容易改為傳值拋出，若 `catch` 端卻以基底型別**傳值捕捉**（`catch (std::exception ex)`），不只會悄悄多複製一次，更會發生**物件切片（object slicing）**，把衍生例外的 `what()` 訊息切得一乾二淨。

---

## 1. 基本概念

- **例外物件（exception object）的獨立生命週期**：當執行 `throw expr;` 時，拋出點所在函式即將退出、區域變數馬上會被堆疊展開銷毀；因此 C++ 執行期會在獨立於函式堆疊的專用記憶體區中建構一份例外物件，並一路存活到對應的 `catch` 區塊結束（除非被重新拋出）。
- **物件切片（object slicing）**：若 `catch` 參數宣告為基底類別的值型別（`catch (std::exception ex)`），執行期會用基底類別的複製建構子去複製例外物件，衍生類別獨有的成員與虛擬表（`vtable`）資訊全部截斷遺失，導致 `ex.what()` 退回基底版本。
- **四種例外拋出與捕捉組合比較**：

| 拋出方式 | 捕捉方式 | 複製／移動次數 | 多型 `what()` | 記憶體與安全性問題 |
| --- | --- | --- | --- | --- |
| 拋出區域指標（`throw &de;`） | `catch (std::exception* ex)` | 僅複製指標（8 B） | 未定義 | **致命 UB**：`de` 已在堆疊展開時解構，`ex` 成為懸置指標（實測直接 SEGV） |
| 拋出堆積指標（`throw new D();`） | `catch (std::exception* ex)` | 僅複製指標（8 B） | 正常 | **所有權不明**：漏寫 `delete` 必洩漏；若需重拋（rethrow）更無法判斷由誰釋放 |
| 傳值拋出（`throw de;`） | 傳值捕捉（`catch (std::exception ex)`） | 2 次（含 1 次隱藏基底複製） | **失效（切片）** | **物件切片**：`ex.what()` 印出 `"std::exception"`，且多出額外複製成本 |
| 傳值拋出（`throw D();`） | 常數參考捕捉（`catch (const std::exception& ex)`） | 0–1 次（暫時物件可省略複製） | **完全保留** | **標準慣例**：零切片、零額外複製、離開 `catch` 自動釋放、`throw;` 完整保留動態型別 |

> "Exceptions can be thrown by pointer, value, or reference and caught by the same type. However, the benefits and costs of each approach vary." — Ch10 §10.9 Mistake 81

---

## 2. 錯誤長什麼樣（全景）

![四種例外拋出與捕捉方式的記憶體生命週期與物件切片比較](figs/m081-exception-slicing.png)

- **辨識特徵（code smell）**：
  - 出現 `throw &local_err;` 或 `throw new MyException(...);`（只要看到 `throw` 後面跟著指標就幾乎必錯）。
  - 出現 `catch (std::exception ex)`、`catch (MyBaseException ex)` 等少了 `&` 符號的傳值捕捉。
  - 中繼層重新拋出時誤寫成 `throw ex;`（會以靜態型別重新複製並切片！）而非空語句 `throw;`。
  - **編譯器警告**：開啟 `-Wall` 時，`g++ 11.4` 會對 `catch (std::exception ex)` 直接發出 `warning: catching polymorphic type 'class std::exception' by value [-Wcatch-value=]`。
  - **Sanitizer 訊息**：開啟 `-fsanitize=address,undefined` 時，拋區域指標會立刻抓出 `SEGV`／`heap-use-after-free`（存取已被 `~DerivedException()` 釋放的 `std::string` 緩衝區）；拋堆積指標未刪除時 LeakSanitizer（LSan）會回報 `Direct leak of 40 byte(s)` 與 `Indirect leak of 17 byte(s)`。
- **出事層級**：**執行期（runtime）**（懸置指標立刻當機、堆積指標悄悄洩漏、傳值捕捉則靜默吃掉原本的錯誤訊息）。

### 2.1 相關語言規則地圖

```text
C++98  throw by value / catch by const&   ---- [except.throw] / [except.handle] 黃金慣例（本篇核心）
C++98  空 rethrow 語句 throw;              ---- 原封不動重新拋出目前例外物件，避免 throw ex; 切片
C++11  move ctor / noexcept / override    ---- 區域例外物件可優先移動；std::exception::what() 改標 noexcept
C++17  guaranteed copy elision            ---- 直接寫 throw DerivedException(); 可於例外緩衝區原位建構
C++20  移除空 throw()                      ---- 衍生例外應以 noexcept 取代舊式 throw() 宣告
```

---

## 3. 判斷與修正流程

入口：在 code review 看到 `throw` 或 `catch` 語句。

```text
檢查拋出端（throw 站點）->
    拋出的是指標（throw &de; 或 throw new Derived();）嗎？
        是區域指標 -> 立即修正！函式退出即懸置指標（UB / 當機）                     ## 4.1 / 4.2
        是堆積指標 -> 立即修正！所有權不明、重拋時無法決定誰 delete（必洩漏）        ## 4.1 / 4.2
        皆應改為「傳值拋出」：直接 throw DerivedException(...);（免多餘複製）        ## 4.3 / 4.4
檢查捕捉端（catch 參數）->
    以值捕捉（catch (std::exception ex)）嗎？
        是 -> 立即改為 catch (const std::exception& ex)（消滅切片與二次複製）       ## 4.2 / 4.3
    需要修改例外物件嗎？
        不需要（絕大多數情境）-> 使用 const T&                                     ## 4.3 / 4.4
        需要附加資訊後重拋 -> 使用 T&，並以空語句 throw;（絕非 throw ex;）重拋       ## 4.4 / 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：實驗三種錯誤的拋出／捕捉法卻被假象誤導（Listing 10.17）

> "The code in listing 10.17 shows three such attempts. The first is throwing a pointer to a local object; the second is throwing a pointer to a heap-based object; and, for comparison, the third is throwing by value." — Ch10 §10.9 Mistake 81 / Problem

原書 `Listing 10.17` 虛構了一位想用實驗找出「最省資料搬移成本」寫法的開發者，他依序測試了拋出區域物件指標、拋出 `new` 配置的堆積指標，以及傳值拋出再以基底型別傳值捕捉：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 10.17，補上標頭檔；原書使用舊式 throw()，Modern C++ 應改 noexcept）
#include <exception>
#include <iostream>
#include <string>

struct DerivedException : public std::exception {
    std::string message;
    DerivedException() : message("DerivedException") {}
    ~DerivedException() throw() {}
    const char* what() const throw() { return message.c_str(); }
};

void throw_by_local_pointer() {
    DerivedException de;
    // ⚠ 錯誤 1：拋出即將銷毀的區域物件位址
    throw &de;
}

void throw_by_heap_pointer() {
    // ⚠ 錯誤 2：拋出堆積指標，沒有清楚的釋放責任歸屬
    DerivedException* de = new DerivedException();
    throw de;
}

void throw_by_value() {
    DerivedException de;
    throw de;
}

int main() {
    try {
        throw_by_local_pointer();
    } catch(std::exception* ex) {
        // ⚠ UB：存取已銷毀的物件
        std::cout << ex->what() << '\n';
    }
    try {
        throw_by_heap_pointer();
    } catch(std::exception* ex) {
        std::cout << ex->what() << '\n'; // 漏了 delete ex -> 記憶體洩漏
    }
    try {
        throw_by_value();
    } catch(std::exception ex) {
        // ⚠ 錯誤 3：傳值捕捉造成物件切片，只會印出基底類別的 what()
        std::cout << ex.what() << '\n';
    }
    return 0;
}
```

開發者只插樁統計了 `DerivedException` 的建構子與複製建構子，沒注意到輸出訊息與記憶體狀態，因而錯誤地以為幾種寫法差不多。

### 4.2 Analysis：三種寫法各自藏了什麼陷阱

> "The reason is that the copy of the thrown exception is used to initialize the catch parameter. The parameter is of type std::exception, so the thrown exception is sliced, and only the base class portion is copied. The overridden method is sliced off, and the base class version is executed." — Ch10 §10.9 Mistake 81 / Analysis

把原書實驗的三個案例逐一拆解，就能看清每一個陷阱：

1. **`throw_by_local_pointer()`——快但完全錯誤的懸置指標**：雖然跨函式只傳遞了一個指標大小，但 `throw &de;` 執行完後 `throw_by_local_pointer()` 立刻退出、`de` 被解構（連同內部 `std::string` 配置的字元陣列一併釋放）。`catch` 端呼叫 `ex->what()` 讀取的是失效記憶體，屬於嚴重 UB。
2. **`throw_by_heap_pointer()`——無解的所有權難題**：雖然物件活在堆積上不會立刻失效，卻把「誰該 `delete`？」這個大問題丟給所有 `catch` 區塊。如果中繼層捕捉完記錄 log 後決定重新拋出（rethrow），它不能 `delete`；如果沒有上層接手或忘了 `delete`，就立刻洩漏記憶體；如果兩層都誤以為自己該清理，又會變成雙重釋放（double free）。
3. **`throw_by_value()` 配 `catch (std::exception ex)`——一對孿生錯誤（物件切片＋隱藏的第二次複製）**：
   - **顯而易見的錯誤（物件切片）**：`catch` 參數型別是值型別 `std::exception`，於是執行期把完整例外物件切掉衍生部分，只留基底類別來初始化 `ex`；原本覆寫的 `DerivedException::what()` 徹底消失，實際印出的是 `"std::exception"`。
   - **難以察覺的錯誤（隱藏複製）**：由於捕捉參數是基底類別，第二次複製呼叫的是標準庫的 `std::exception` 複製建構子，而不是 `DerivedException` 的複製建構子——所以只監控衍生類別的計數器完全抓不到這筆額外複製！

### 4.3 Solution：傳值拋出、以 `const` 參考捕捉（Listing 10.18）

> "Further, since the reference is caught, it allows polymorphic behavior and the DerviedException’s version of what is called. The following code shows that a simple tweak is needed to minimize the cost of copying and preserve overridden method behavior. Add the ampersand, and score big!" — Ch10 §10.9 Mistake 81 / Solution

修正方式是 C++ 界最著名的例外慣例之一：**Throw by value, catch by (const) reference**。只要把 `catch` 參數加上 `&`（實務上不需修改時更應加上 `const`），就能一舉解決所有權、切片與額外複製三大問題：

```cpp
// 正確寫法（節錄自原書 Listing 10.18，並於現代 C++ 將 throw() 更新為 noexcept override）
struct DerivedException : public std::exception {
    std::string message;
    DerivedException() : message("DerivedException") {}
    ~DerivedException() noexcept override = default;
    const char* what() const noexcept override { return message.c_str(); }
};

void throw_by_value_catch_by_reference() {
    DerivedException de;
    // 傳值拋出：由 C++ 執行期託管例外物件生命週期，完全免除 delete 煩惱
    throw de;
}

int main() {
    try {
        throw_by_value_catch_by_reference();
    } catch (const std::exception& ex) {
        // 以 const 參考捕捉：零額外複製，且完整保留動態派發 -> 印出 "DerivedException"
        std::cout << ex.what() << '\n';
    }
    return 0;
}
```

執行期負責在進入 `catch` 前保管這份例外物件、在離開 `catch` 後自動呼叫其衍生解構子銷毀；而 `const std::exception& ex` 直接綁定到該例外物件，既不產生第二次複製，又能透過 `vptr` 正確多型派發到 `DerivedException::what()`。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch10/code/m081-throw-catch-bad.cpp`](code/m081-throw-catch-bad.cpp) 與 [`notes/ch10/code/m081-throw-catch-good.cpp`](code/m081-throw-catch-good.cpp)）。

**1. 錯誤版（無 sanitizer）：編譯器已警告 `-Wcatch-value=`，`catch (std::exception ex)` 遭切片印出 `std::exception`，區域指標模式直接當機**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch10/code/m081-throw-catch-bad.cpp -o /tmp/m081-bad
notes/ch10/code/m081-throw-catch-bad.cpp: In function ‘void test_catch_by_value()’:
notes/ch10/code/m081-throw-catch-bad.cpp:75:29: warning: catching polymorphic type ‘class std::exception’ by value [-Wcatch-value=]
   75 |     } catch (std::exception ex) {
      |                             ^~

$ /tmp/m081-bad
=== 2. 拋出堆積物件指標（所有權不明、洩漏）===
  what() = DerivedException
  [heap_ptr] ctor=1, copy=0, dtor=0
=== 3. 傳值拋出卻「傳值捕捉」（物件切片 + 多一次複製）===
  what() = std::exception
  [catch_by_value] ctor=1, copy=1, dtor=2

$ /tmp/m081-bad local
=== 1. 拋出區域物件指標（懸置指標 UB）===
Segmentation fault (core dumped)
```

**2. 錯誤版（開啟 ASan／UBSan）：LSan 抓出堆積指標洩漏 57 bytes，`local` 模式抓出 `heap-use-after-free`／`SEGV`**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch10/code/m081-throw-catch-bad.cpp -o /tmp/m081-bad-asan

$ /tmp/m081-bad-asan
=== 2. 拋出堆積物件指標（所有權不明、洩漏）===
  what() = DerivedException
  [heap_ptr] ctor=1, copy=0, dtor=0
=== 3. 傳值拋出卻「傳值捕捉」（物件切片 + 多一次複製）===
  what() = std::exception
  [catch_by_value] ctor=1, copy=1, dtor=2

=================================================================
==40497==ERROR: LeakSanitizer: detected memory leaks

Direct leak of 40 byte(s) in 1 object(s) allocated from:
    #0 0x7f699f2b61e7 in operator new(unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:99
    #1 0x55b426498971 in throw_by_heap_pointer() notes/ch10/code/m081-throw-catch-bad.cpp:37
...
Indirect leak of 17 byte(s) in 1 object(s) allocated from:
    #0 0x7f699f2b61e7 in operator new(unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:99
...
    #7 0x55b426499d78 in DerivedException::DerivedException() notes/ch10/code/m081-throw-catch-bad.cpp:14
SUMMARY: AddressSanitizer: 57 byte(s) leaked in 2 allocation(s).

$ ASAN_OPTIONS=detect_stack_use_after_return=1 /tmp/m081-bad-asan local
=== 1. 拋出區域物件指標（懸置指標 UB）===
=================================================================
==40204==ERROR: AddressSanitizer: heap-use-after-free on address 0x503000000040 ...
READ of size 2 at 0x503000000040 thread T0
...
freed by thread T0 here:
...
    #7 0x5651862ca62a in DerivedException::~DerivedException() notes/ch10/code/m081-throw-catch-bad.cpp:19
    #8 0x5651862c894b in throw_by_local_pointer() notes/ch10/code/m081-throw-catch-bad.cpp:33
SUMMARY: AddressSanitizer: heap-use-after-free ... in __interceptor_strlen
==40204==ABORTING
```

**3. 修正版（`throw` 傳值 + `catch (const std::exception&)` + ASan／UBSan）：0 警告、0 洩漏、直接拋出暫時物件更達成 `copy=0, move=0`**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch10/code/m081-throw-catch-good.cpp -o /tmp/m081-good && /tmp/m081-good
=== 1. 原書 Listing 10.18：傳值拋出 + const reference 捕捉 ===
  what() = DerivedException (named local)
  [named_local + const&] ctor=1, copy=0, move=1, dtor=2
=== 2. 直接拋出暫時物件 + const reference 捕捉 ===
  what() = DerivedException (temporary)
  [temporary + const&] ctor=1, copy=0, move=0, dtor=1
=== 3. 中繼層記錄後以 throw; 重新拋出（保留多型型別）===
  [middleware] logging: DerivedException (temporary)
  [main] what() = DerivedException (temporary)
  [rethrow + const&] ctor=1, copy=0, move=0, dtor=1
```

### 4.5 筆者補充：重拋切片陷阱、`throw DerivedException()` 與原書勘誤

*(筆者補充)* 以下四點在實務撰寫例外階層時格外重要：

1. **直接拋出匿名暫時物件比先宣告具名變數更省**：如上實測所示，`DerivedException de; throw de;` 仍觸發 1 次移動建構（若未提供 move ctor 則退化為複製）；而直接寫 **`throw DerivedException("...");`** 在 C++17 強制複製省略（guaranteed copy elision）下直接在執行期例外緩衝區原位建構，`copy=0, move=0`！
2. **中繼層重新拋出務必寫 `throw;`，絕不可寫 `throw ex;`** ：在 `catch (const std::exception& ex)` 裡若誤寫成 `throw ex;`，編譯器會以 `ex` 的**靜態型別**（`std::exception`）重新建立一份新的例外物件，馬上再次發生**物件切片**！正確寫法是空語句 `throw;`，會把原本完整的 `DerivedException` 繼續往外層傳遞。
3. **自訂例外類別應避免過於肥大與複製時再拋例外**：由於例外物件可能被複製，標準建議例外類別保持輕量（且若成員含 `std::string`，請注意複製 `std::string` 理論上可能拋出 `std::bad_alloc`；標準庫的 `std::runtime_error` 內部改用參考計數不可變字串以確保複製建構子為 `noexcept`，實務上直接繼承 `std::runtime_error`／`std::logic_error` 往往比自己從 `std::exception` 包 `std::string` 更安全）。
4. **原書小註記／勘誤**：
   - 原書 `Listing 10.17` 與 `Listing 10.18` 省略了 `<exception>`、`<iostream>`、`<string>` 標頭檔，且在剛講完 Mistake 80 之後，這兩份 listing 仍使用了 C++20 標準已移除的空例外規格 `throw()`（雖多數編譯器為相容舊碼預設仍容許，但 `clang++ -Wdeprecated` 會發出棄用警告；現代 C++ 應一律寫成 `noexcept override`）。
   - 原書 Solution 段將 `DerivedException` 誤拼為 `"DerviedException’s"`，Analysis 段有 `"Two obscure problem are happening"`（單複數小筆誤）；此外 Solution 段稱 `"This case is one of the few, if not only, place(s) where a reference for a temporary object is legal"` 略顯誇張——事實上 C++98 起 `const T&` 處處都能合法綁定暫時物件並延長其生命週期，而 `catch` 參數綁定的則是執行期管理的獨立例外物件（因此就連非 `const` 的 `std::exception&` 也能合法綁定）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 物件切片（object slicing） | 以基底類別的值型別承接或複製衍生類別物件，導致衍生欄位與虛擬表資訊被截斷遺失 |
| 例外物件（exception object） | `throw` 時由 C++ 執行期在獨立於函式堆疊的緩衝區建立、存活至處理完畢的物件 |
| 懸置指標（dangling pointer） | 指向已銷毀或已釋放記憶體位址的無效指標，解參考即屬未定義行為 |
| 重新拋出（rethrow, `throw;`） | 在 `catch` 區塊中使用無運算元的 `throw;` 繼續向外傳遞目前活躍的原始例外物件，不造成切片 |
| 強制複製省略（guaranteed copy elision） | C++17 起對純右值（prvalue）如 `throw DerivedException();` 保證直接在目標位置建構，零額外複製與移動 |

---

## 6. 重點整理

**原書 Recommendations**
- 一律以**傳值方式拋出例外**（throw by value），徹底消除拋出區域指標（懸置指標 UB）與堆積指標（所有權不明與洩漏）的所有問題。
- 一律以**參考方式捕捉例外**（實務上優先 `const T&`），避免第二次複製並完整保留多型行為（`what()` 動態派發）。
- 保持衍生例外類別精簡輕量，降低例外傳遞與複製的成本。
- 永遠不要回傳（或拋出）指向區域物件的指標或參考。

**筆者實務補充**
- 拋出時優先直接寫 `throw MyException("...");` 享受零複製建構；中繼層記錄完要轉拋時務必寫空語句 `throw;`（而非 `throw ex;`）；並開啟 `-Wall`（含 `-Wcatch-value=`）自動揪出漏寫 `&` 的傳值捕捉。

- **See also**：
  - [Mistake 57：Failing to use virtual destructors in polymorphic base classes](../ch08/m057-failing-to-use-virtual-destructors-in-polymorphic.md)（多型基底類別、動態派發與物件切片的關聯）
  - [Mistake 84：Returning pointers or references to local objects](../ch11/m084-returning-pointers-or-references-to-local-objects.md)（為何絕不可回傳區域物件的指標或參考）
  - [Mistake 86：Incorrect use of parameter types](../ch11/m086-incorrect-use-of-parameter-types.md)（指標、傳值與參考傳遞的語意與成本比較）
- **所以呢**：學會「傳值拋出、參考捕捉」後，第 10 章的例外處理與資源管理正式告一段落；接下來將進入第 11 章 [11.1 Design considerations](../ch11/11.1-design-considerations.md)，把視角轉向**函式介面與參數設計**的常見陷阱。
