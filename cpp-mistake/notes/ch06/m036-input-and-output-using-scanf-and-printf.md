# Mistake 36：使用 `scanf` 與 `printf` 做輸入輸出（Input and output using scanf and printf）

> 原書：Ch6 §6.1（Part 2 Transitional C++ ／ 第 6 章 Better premodern C++）｜分類：有效性（effectiveness）／可讀性（readability）｜最低標準：C++98（現代替代 `std::format` 為 C++20）

C 語言的 `scanf`／`printf` 家族完全依賴人工撰寫的格式規格字串（format specifier）來猜測參數型別，編譯期與執行期都不做真正的型別檢查。只要記錯一個字元、漏算一個 `'\0'` 結尾位元組，或不小心把參數順序寫錯，輕則靜默讀出錯誤數值（例如把 `"042"` 當成八進位 `34`），重則直接緩衝區溢位或記憶體區段錯誤（`SIGSEGV`）當機。

---

## 1. 基本概念

- **格式規格字串（format specifier）**：`scanf`／`printf` 用 `%lf`、`%i`、`%d`、`%s` 等單一或雙字元代碼指示底層如何解讀可變引數（varargs）中的位元組。`scanf` 與 `printf` 的規格還不對稱（例如 `double` 在 `scanf` 要寫 `%lf`，在 `printf` 卻寫 `%f`）。
- **C++ 串流運算子（stream extraction `>>` / insertion `<<`）**：以函式多載（function overloading）為基礎，由編譯器根據變數的實際靜態型別自動挑選對應的輸入／輸出轉換函式，完全不需要格式規格字元。
- **現代 C++20 `std::format`（與 C++23 `std::print`）**：結合「格式字串的可讀性」與「編譯期型別檢查」，可直接接收 `std::string` 而無須 `.c_str()`，並支援位置索引 `{0}`。
- **四種 C/C++ I/O 方式比較** *(筆者補充)*：

| 方案 | 最低標準 | 型別安全 | 緩衝區安全 | 常見陷阱 |
| --- | --- | --- | --- | --- |
| `scanf` / `printf` | C89 / C++98 | 無（靠 `-Wformat` 靜態提示） | `%s` 極易溢位 | `%i` 偷轉八進位、`%lf` vs `%f` 不對稱、型別不符即 UB |
| `iostream` (`>>` / `<<`) | C++98 | 編譯期型別安全 | 搭配 `std::string` 自動成長 | 格式化（精度／進位）寫法較冗長，會留下持久狀態旗標 |
| `std::format` | C++20 | 編譯期檢查格式與型別 | 回傳 `std::string`，不溢位 | 注意對齊語法：`{:.2f}` 才是兩位小數（詳見 [Mistake 20](../ch04/m020-not-using-new-formatting-functionality.md)） |
| `std::print` | C++23 | 編譯期檢查格式與型別 | 直接輸出無溢位 | GCC 14 / Clang 18 起支援（本機工具鏈尚未支援） |

> "The scanf and printf functions use a format specifier to determine the data type. This specifier is usually a single character that symbolically represents the data type. If the wrong specifier is used, it results in undefined behavior." — Ch6 §6.1 Mistake 36 / Problem

---

## 2. 錯誤長什麼樣（全景）

![Mistake 36：scanf / printf 格式字串的四重陷阱 vs C++ Stream / std::format](figs/m036-scanf-printf-pitfalls.png)

- **辨識特徵（code smell）**：
  - 出現一長串像正規表示式般難讀的格式字串（如 `"%lf%*c%i%s%d"`），且後面跟著一整排位址或變數清單。
  - 使用固定大小的 `char buffer[N]` 搭配未限寬度的 `%s`，忘記替結尾空字元 `'\0'` 多留 1 byte。
  - 編譯器警告：開啟 `-Wall` 時，`g++` 的 `-Wformat` 會抓出 `format '%s' expects argument of type 'char*', but argument 4 has type 'int'`。
  - Sanitizer 訊息：開啟 `-fsanitize=address,undefined` 執行時，ASan 立刻在 `sscanf` 寫入 `"boxes\0"`（6 bytes）到 `char buffer[5]` 時報出 `ERROR: AddressSanitizer: stack-buffer-overflow`；無 ASan 時則於 `printf` 將 `int` 當作 `char*` 解參考而 `SIGSEGV` 當機。
- **出事層級**：**執行期（runtime）**（靜默進位誤判、堆疊緩衝區溢位、未定義行為崩潰）與 **維護期（maintainability）**（格式字串與參數清單分離，難以對照閱讀）。

### 2.1 相關語言規則地圖

```text
C++98  <iostream> / <sstream> (>> / <<)   ---- 型別安全串流 I/O，自動依變數型別派發（本篇主力）
C++98  std::setbase(8) / std::oct         ---- 明確指定八進位解析，避免 %i 靜默誤判
C++11  istream::operator>> 失敗歸零規則   ---- 擷取數值失敗時保證寫入 0 並設定 failbit
C++20  std::format                        ---- 兼顧格式字串可讀性與編譯期型別檢查（見 Mistake 20）
```

---

## 3. 判斷與修正流程

入口：在 code review 看到 `scanf`、`sscanf`、`fscanf`、`printf`、`sprintf` 或複雜格式字串。

```text
看到 scanf / printf 家族函式 ->
    做文字解析（字串／檔案／標準輸入轉型別）？
        是 -> 改用 std::istringstream / std::ifstream / std::cin 搭配 >> 與 std::string
            需要逐欄檢錯？-> 每個 >> 後檢查 stream.fail()（或 if (!(str >> x))）      ## 4.3
            資料真是八進位／十六進位？-> 明確加上 std::setbase(8) / std::hex           ## 4.3
    做格式化輸出？
        專案已啟用 C++20（或 {fmt}）？
            是 -> 優先使用 std::format（固定小數用 {:.2f}，見 Mistake 20）             ## 4.4 / 4.5
            否 -> 改用 std::cout / std::ostringstream 搭配 << 運算子                   ## 4.3
    因舊 C API 暫時無法替換？->
        開啟 -Wall -Wformat=2 -Werror=format，%s 必加寬度上限（如 %4s）                ## 4.1 / 4.2
```

---

## 4. 詳細分析

### 4.1 Problem：一串複雜格式字串暗藏四個 bug（Listing 6.1）

> "Reading the format specifier is only possible if the developer knows its possibilities. Listing 6.1 uses a complex format specifier for the sscanf (string scan) function. The specifier is sometimes more complicated to read than a regular expression, making the reader stop and mentally parse the sections." — Ch6 §6.1 Mistake 36 / Problem

⚠ 錯誤示範（節錄自原書 `Listing 6.1`，補上 `#include <cstdio>` 與 `#include <iostream>`）：

```cpp
// notes/ch06/code/m036-scanf-printf-bad.cpp（節錄）
const char* str = "3.14159 042 boxes .3";
double pi = 0.0;
int cats = 0;
int mice = 99; // 原書未初始化；因 ".3" 解析失敗，sscanf 不會寫入 mice
char buffer[5];

// ⚠ %i 把 "042" 讀成八進位 34；%s 寫入 "boxes\0" (6B) 爆掉 buffer[5]；%d 遇 ".3" 失敗
int count = std::sscanf(str, "%lf%*c%i%s%d", &pi, &cats, buffer, &mice);
if (count != 4)
    std::cout << "error reading value " << count + 1 << '\n';

// ⚠ 第三個 %s 期望 char*，卻誤傳 int mice（漏傳 buffer）-> 未定義行為（SIGSEGV）
std::printf("%f being eaten by %d cats in %s along with %d mice\n",
            pi, cats, mice, mice);
```

短短幾行程式就踩了四個經典地雷：八進位誤判、5 位元組陣列裝 6 位元組字串造成溢位、整數解析 `.3` 失敗，以及 `printf` 傳錯參數型別直接崩潰。

### 4.2 Analysis：規格不對稱、無型別安全且錯誤難追

> "These function families are not type-safe, which makes them risky to use. It is too easy to mismatch the intended format specifiers and actual data types. Given these limited error detection abilities, meaningful recovery code is complex." — Ch6 §6.1 Mistake 36 / Analysis

原書點出 `scanf`／`printf` 家族四個結構性缺陷：
1. **規格字元反直覺且不對稱**：`%d` 是十進位整數（decimal）不是 `double`；`scanf` 讀 `double` 要寫 `%lf`，但 `printf` 印 `double` 卻寫 `%f`。
2. **`%i` 會偷看前導字元切進位**：`"042"` 前面多了一個 `0`，`%i` 就默默當成八進位算出 `34` 而非 `42`（`0x` 則變十六進位）；若沒特別比對數值，這種 bug 極難察覺。
3. **`%s` 自動補 `'\0'` 造成堆疊溢位**：`"boxes"` 有 5 個字母，但 C 字串還需要第 6 個位元組放結尾空字元 `'\0'`，宣告 `char buffer[5]` 直接往鄰近堆疊覆寫 1 byte。
4. **參數與格式分離，型別錯配即 UB**：`printf` 把格式字串放前面、變數全擠在最後，一不留神多打一次 `mice` 取代 `buffer`，執行期就把整數當記憶體位址解參考而 `SIGSEGV`。

### 4.3 Solution：改用 C++ 串流運算子（Listing 6.2）

> "Any time character data is moved into or out of a program, a stream should be used. Streams provide the very helpful insertion and extraction operators (<< and >>, respectively). These operators determine how to convert text to the proper data type (assuming the input data is consistent with the data type) and relieve the developer of needing a data type specifier." — Ch6 §6.1 Mistake 36 / Solution

改用 `std::istringstream`、`std::string` 與 `std::cout` 後，型別轉換完全交給編譯器依變數型別決定（節錄自原書 `Listing 6.2`，完整範例見 [`notes/ch06/code/m036-stream-good.cpp`](code/m036-stream-good.cpp)）：

```cpp
std::istringstream str("3.14159 042 boxes .3");
double pi = 0.0;
int cats = 0;
int mice = 0;
std::string buffer;

// 逐欄擷取並檢錯：042 依十進位讀成 42，std::string 不會溢位，".3" 會設 failbit
str >> pi;     if (str.fail()) std::cout << "error reading value 1\n";
str >> cats;   if (str.fail()) std::cout << "error reading value 2\n";
str >> buffer; if (str.fail()) std::cout << "error reading value 3\n";
str >> mice;   if (str.fail()) std::cout << "error reading value 4\n";

// 即使同樣筆誤把 buffer 寫成 mice，<< 仍安全按 int 輸出，絕不當機
std::cout << pi << " being eaten by " << cats << " cats in " << mice
          << " along with " << mice << " mice\n";
```

若資料真的就是八進位，則由開發者明確加上 `str >> std::setbase(8) >> cats;`（須 `#include <iomanip>`）表明意圖，不再靠隱晦的前導零猜測。

### 4.4 實測（本機編譯執行）

以下以本機 `g++ 11.4.0` 實測錯誤版（[`m036-scanf-printf-bad.cpp`](code/m036-scanf-printf-bad.cpp)）與串流版（[`m036-stream-good.cpp`](code/m036-stream-good.cpp)），另以 `scripts/cxx_format.sh`（`clang++ 14`＋`libc++ 14` 實驗性 `<format>`）實測 C++20 `std::format`（[`m036-format-cpp20.cpp`](code/m036-format-cpp20.cpp)）。

**1. 錯誤版（無 sanitizer）：`-Wformat` 警告、`cats=34` 誤判、`SIGSEGV`（exit 139）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch06/code/m036-scanf-printf-bad.cpp -o /tmp/m036-bad && /tmp/m036-bad
notes/ch06/code/m036-scanf-printf-bad.cpp:26:48: warning: format ‘%s’ expects argument of type ‘char*’, but argument 4 has type ‘int’ [-Wformat=]
   26 |     std::printf("%f being eaten by %d cats in %s along with %d mice\n",
      |                                               ~^
      |                                                char*
error reading value 4
[debug] pi=3.14159, cats=34, mice=99
Segmentation fault (core dumped)   # exit 139
```

**2. 錯誤版（開啟 ASan）：還沒走到 `printf` 就先抓出 `buffer[5]` 堆疊溢位**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch06/code/m036-scanf-printf-bad.cpp -o /tmp/m036-bad-asan && /tmp/m036-bad-asan
==49813==ERROR: AddressSanitizer: stack-buffer-overflow on address 0x7ffcacfc5b15
WRITE of size 6 at 0x7ffcacfc5b15 thread T0
    #3 in main notes/ch06/code/m036-scanf-printf-bad.cpp:18
  This frame has 4 object(s):
    [96, 101) 'buffer' (line 15) <== Memory access at offset 101 overflows this variable
```

**3. 修正版（C++ 串流＋ASan／UBSan）：0 警告、0 溢位、安全執行**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch06/code/m036-stream-good.cpp -o /tmp/m036-stream && /tmp/m036-stream
=== 1. 原書 Listing 6.2（保留 mice 寫兩次的筆誤，觀察型別安全） ===
error reading value 4
3.14159 being eaten by 42 cats in 0 along with 0 mice

=== 2. 修正輸出欄位，並示範明確指定八進位讀取 ===
3.14159 being eaten by 34 cats (octal 042) in boxes along with 3 mice
```

**4. Modern C++20 `std::format`（透過 `scripts/cxx_format.sh`，`clang++ 14 + libc++ 14`）**

```text
$ scripts/cxx_format.sh -Wall -Wextra -O0 -g notes/ch06/code/m036-format-cpp20.cpp -o /tmp/m036-fmt && /tmp/m036-fmt
3.14159 being eaten by 42 cats in boxes along with 3 mice
cats=42, mice=3, total=45
正確小數 {:.2f} -> 4.00；誤用 {:0^4} -> 0400
```

### 4.5 筆者補充：C++20 `std::format` 與串流失敗歸零規則

*(筆者補充)* 實務上有兩點值得補充：
1. **格式化輸出在 C++20 起優先用 `std::format`（C++23 可用 `std::print`）**：原書寫於經典轉現代的過渡角度，因此本章推薦 `iostream`；但若需要控制欄位寬度與小數位數，`std::format` 比 `std::setw`／`std::setprecision` 更簡潔且沒有持久狀態污染問題。使用時注意固定兩位小數要寫 `{:.2f}`，而非原書 Mistake 20 誤寫的 `{:0^4}`（後者會將 `4.0` 置中補零印成 `0400`，見 [Mistake 20](../ch04/m020-not-using-new-formatting-functionality.md)）。
2. **C++11 起 `operator>>` 解析失敗的保證**：在原書 `Listing 6.2` 裡，`int mice;` 原本未初始化；從 C++11 起，當 `str >> mice` 讀到 `".3"` 失敗時，標準保證會把 `mice` 設為 `0` 並立起 `failbit`（在 C++98 則維持原本未初始化的垃圾值），但好習慣仍是宣告時一律初始化（見 [Mistake 5](../ch02/m005-not-using-in-class-initializers.md)、[Mistake 60](../ch08/m060-failing-to-initialize-all-instance-variables.md)）。
3. **原書小註記**：`Listing 6.1` 省略 `#include <cstdio>`／`<iostream>`，`Listing 6.2` 省略 `#include <iostream>`／`<sstream>`／`<string>`，且單行 `std::setbase(8)` 範例須補 `#include <iomanip>`。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 格式規格字串（format specifier） | `scanf`／`printf` 中以 `%` 開頭的代碼（如 `%lf`、`%i`、`%s`），由人工告訴函式如何解讀參數型別 |
| 擷取／插入運算子（extraction `>>` / insertion `<<`） | C++ 串流的輸入與輸出運算子，透過函式多載依變數型別自動選擇正確轉換 |
| 堆疊緩衝區溢位（stack buffer overflow） | 寫入超過區域陣列長度的資料（如 `%s` 含 `'\0'` 寫超過 `char[5]`），破壞鄰近堆疊記憶體 |
| 串流失敗旗標（`failbit` / `fail()`） | 串流無法將文字轉成目標型別時立起的狀態旗標，可用來精準偵測哪一個欄位格式有誤 |
| `std::format` | C++20 引入的型別安全格式化函式庫，在編譯期檢查格式佔位符與參數型別 |

---

## 6. 重點整理

**原書 Recommendations**
- 凡是可行的場合，都以型別安全的 C++ 串流擷取（`>>`）與插入（`<<`）運算子取代 `scanf` 與 `printf` 呼叫。
- 避免撰寫複雜的輸入輸出格式字串——它們不只很難一次寫對，更會大幅降低程式碼的可讀性與維護性。

**筆者實務補充**
- C++20 起做複雜格式化輸出時，可改用 `std::format`（C++23 用 `std::print`），同時保有格式字串的簡潔與編譯期型別安全；測試階段務必開啟 `-Wall -Wformat` 與 ASan 攔截舊程式碼的 `scanf`/`printf` 溢位。

- **See also**：
  - [Mistake 20：Not using new formatting functionality](../ch04/m020-not-using-new-formatting-functionality.md)（C++20 `std::format` 的正確語法與 `{:0^4}` 勘誤）
  - [Mistake 40：Using varargs for variable parameter lists](m040-using-varargs-for-variable-parameter-lists.md)（為何 `printf`/`scanf` 底層的 C varargs 缺乏型別安全）
- **所以呢**：換成 C++ 串流解決了型別安全問題，但串流還有一個常被忽略的效能地雷——下一篇 [Mistake 37](m037-overusing-endl.md) 要看的是，為什麼到處寫 `std::endl` 會把寫檔速度拖慢將近 30 倍。
