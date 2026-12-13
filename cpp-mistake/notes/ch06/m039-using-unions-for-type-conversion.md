# Mistake 39：利用 `union` 做型別轉換（Using unions for type conversion）

> 原書：Ch6 §6.4（Part 2 Transitional C++ ／ 第 6 章 Better premodern C++）｜分類：正確性（correctness）／可讀性（readability）｜最低標準：C++98（現代替代：`std::variant` 為 C++17、`std::bit_cast` 為 C++20）

在 C 語言裡常見「寫入 `union` 的成員 A、再讀出成員 B」來把整數或浮點數拆成位元組（type punning），但把這套習慣搬到 C++ 不只會硬編碼架構假設（例如假設 `int` 永遠是 4 bytes），在 C++ 標準下**讀取 `union` 的非啟動成員更直接屬於未定義行為（UB）**。

---

## 1. 基本概念

- **聯合體（`union`）與啟動成員（active member）**：`union` 讓多個不同型別的成員共享同一塊記憶體空間，任何時刻最多只有**一個**成員處於啟動狀態（最後被寫入的那個）。在 C++ 標準 `[class.union]` 下，寫入某成員後改讀另一個非啟動成員屬於未定義行為（僅少數標準佈局共同前綴成員例外）。
- **型別雙關（type punning）**：繞過編譯器型別檢查，直接把同一段位元模式（bit pattern）當作另一種型別解讀的技巧。
- **物件位元組表示（object representation）**：C++ 標準 `[basic.lval]` 特別允許透過 `char*`、`unsigned char*` 或 `std::byte*` 檢視任何物件的底層位元組，這也是二進位串流 `read`/`write` 合法使用 `reinterpret_cast<const char*>(&obj)` 的根據。
- **四種位元重解釋／多型別共存方案比較** *(筆者補充)*：

| 方案 | 最低標準 | 是否 UB | 適用場景 | 關鍵優點 |
| --- | --- | --- | --- | --- |
| `union` type punning（本篇錯誤） | C99 允許／**C++ UB** | **C++ 屬 UB** | 不應在 C++ 用於型別轉換 | 無；依賴編譯器擴充且常硬編碼大小 |
| `reinterpret_cast<const char*>(&x)` + `sizeof(x)` | C++98 | 合法（僅限檢視位元組） | 二進位串流 `ofstream::write` / `ifstream::read` | 編譯期自動算 `sizeof`，無硬編碼大小 |
| `std::memcpy` | C++98 | 合法（零 UB） | 將某型別位元複製到等大 `trivially copyable` 型別 | 無嚴格別名違規，最佳化後零開銷 |
| `std::bit_cast<To>(from)` | C++20 | 合法（編譯期檢查） | 浮點數 ↔ 整數位元重解釋、`constexpr` 轉換 | 編譯期強制檢查大小相同與可複製性 |
| `std::variant<T1, T2, ...>` | C++17 | 合法（型別安全） | 同一位置「擇一存放」不同型別（非轉型） | 自動追蹤 active member，讀錯即拋例外 |

> "The type-checking system in the compiler is meant to prevent mismatching one type for another. While humans might see little difference between some types, the compiler knows better and prevents many conversions, unless the programmer insists on converting and tells the compiler to back off." — Ch6 §6.4 Mistake 39 / Problem

---

## 2. 錯誤長什麼樣（全景）

![Mistake 39：union 記憶體重疊（Type Punning）vs 安全替代方案](figs/m039-union-overlap.png)

- **辨識特徵（code smell）**：
  - 宣告一個 `union` 把 `int`/`float` 和 `char[4]`（或硬編碼的常數大小陣列）疊在一起，寫入其中一個欄位後立刻讀取另一個欄位。
  - 硬編碼像 `static const int bytes_per_int = 4;` 這類綁死特定平台字長（word size）的常數。
  - 編譯器警告：因為 GCC 把 `union` type punning 當作相容擴充，`-Wall -Wextra` 甚至 ASan/UBSan 在本機都**不會報錯**——這正是它最容易潛伏、直到換編譯器、改最佳化等級或移植平台才爆雷的原因。
- **出事層級**：**執行期未定義行為（runtime UB）** 與 **移植性／維護期（portability）**（硬編碼型別大小與位元組序假設）。

### 2.1 相關語言規則地圖

```text
C++98  [class.union]                      ---- 讀取 union 非啟動成員屬未定義行為（本篇核心）
C++98  [basic.lval] char* 檢視規則         ---- reinterpret_cast<const char*>(&n) + sizeof(n) 用於二進位 I/O
C++98  std::memcpy                        ---- 標準合規、無嚴格別名違規的位元複製
C++17  std::variant                       ---- 型別安全的 tagged union（取代「同位置存多型別」）
C++20  std::bit_cast                      ---- 編譯期驗證大小與 trivially copyable 的零開銷位元轉換
```

---

## 3. 判斷與修正流程

入口：在 code review 看到 `union` 被拿來寫入成員 A、讀取成員 B。

```text
看到透過 union 讀取非啟動成員 ->
    目的為何？
        要把物件原封不動寫入／讀出二進位串流（binary I/O）？
            -> 改用 reinterpret_cast<const char*>(&obj) 搭配 sizeof(obj)          ## 4.3 / 4.4
               （跨平台傳輸時另須注意位元組序 endianness 與固定寬度整數 int32_t）  ## 4.5
        要把數值的位元組表示重解釋為另一等大型別（如 float <-> uint32_t）？
            C++20 起 -> 用 std::bit_cast<To>(from)（支援 constexpr 且編譯期驗證）   ## 4.4 / 4.5
            C++98–17 -> 用 std::memcpy + static_assert(sizeof(To) == sizeof(From)) ## 4.4 / 4.5
        只是想在同一個欄位「擇一存放」多種型別之一？
            -> C++17 起改用 std::variant（讀錯型別立刻拋 bad_variant_access）       ## 4.4 / 4.5
        其實根本不需要底層轉型？
            -> 回到型別系統本身，用類別封裝，別硬繞過編譯器檢查                     ## 4.3
```

---

## 4. 詳細分析

### 4.1 Problem：用 `union` 與硬編碼 `4` 把 `int` 拆成 `char[4]`（Listing 6.7）

> "The union mixer simplifies the conversion between a small character array and an integer. An integer is written to the union instance; its value is read in the write function call. On my system, this works well." — Ch6 §6.4 Mistake 39 / Problem

⚠ 錯誤示範（節錄自原書 `Listing 6.7`，補上 `#include <fstream>`）：

```cpp
// notes/ch06/code/m039-union-punning.cpp（節錄）
// ⚠ 硬編碼假設 int 永遠是 4 bytes
static const int bytes_per_int = 4;

union mixer {
    char ch[bytes_per_int];
    int n;
};

int main() {
    mixer converter;
    converter.n = 42; // 啟動成員是 n
    std::ofstream out("data.txt", std::ios::binary);
    // ⚠ 讀取非啟動成員 ch（C++ UB），且寫死長度 4
    out.write(converter.ch, bytes_per_int);
    return 0;
}
```

程式在 x86-64 Linux + GCC 上看似跑得很順利，檔案裡確實寫進了 4 個位元組；但這種「在我機器上能跑」的假象遮蓋了兩大隱患。

### 4.2 Analysis：硬編碼不可攜，且違背 C++ `union` 語意

> "This works on systems with four-byte integers, but does it work everywhere? Does it work when the compiler version is changed? Perhaps; the answers are yes and yes, but do not expect it to work on someone else’s system. There is no guarantee that an integer will take four bytes." — Ch6 §6.4 Mistake 39 / Analysis

這段寫法有雙重問題：
1. **平台假設寫死**：C++ 標準只規定 `sizeof(int) >= 2`（至少 16 bits），並未保證 `int` 一定是 4 bytes；一旦搬到不同架構（如 16 位元嵌入式 MCU 或 ILP64 環境），硬編碼的 `bytes_per_int = 4` 就會截斷資料或越界讀取。
2. **C++ 標準下的未定義行為** *(筆者補充)*：C99 起允許透過 `union` 做 type punning，但 **C++ 從未採納這條規則**。在 C++ 裡讀取非啟動成員 `converter.ch` 屬於 UB，GCC 僅因支援 C 相容擴充而放行，不代表所有編譯器或高階別名最佳化下都安全。

### 4.3 Solution：讓編譯器算 `sizeof`，把轉型限縮在二進位邊界（Listing 6.8）

> "The reinterpret_cast with the compiler-supplied size of the integer shown in listing 6.8 is a better approach. There is no hardcoded size that the programmer must determine and verify; the compiler figures it out for the specific architecture at compilation time." — Ch6 §6.4 Mistake 39 / Solution

原書 `Listing 6.8` 移除了整個 `union` 與硬編碼常數，改由編譯器透過 `sizeof(n)` 決定大小，並用 `reinterpret_cast<const char*>(&n)` 把指標轉成 `ofstream::write` 所需的 `const char*`：

```cpp
#include <fstream>

int main() {
    int n = 42;
    std::ofstream out("data.txt", std::ios::binary);
    // 由編譯器計算 sizeof(n)，且 C++ [basic.lval] 允許以 char* 檢視物件底層位元組
    out.write(reinterpret_cast<const char*>(&n), sizeof(n));
    return 0;
}
```

原書同時提醒：最好的做法是盡量設計成**不需要**底層型別轉換；若因二進位檔、跨語言或底層 API 邊界非轉不可，務必把轉換隔離成單一職責的小函式並詳註所有架構假設。

### 4.4 實測（本機編譯執行）

以下以本機 `g++ 11.4.0` 實測錯誤版（[`m039-union-punning.cpp`](code/m039-union-punning.cpp)）與四種安全替代方案（[`m039-safe-conversions.cpp`](code/m039-safe-conversions.cpp)）：

**1. `union` 錯誤版：GCC 擴充靜默放行，印出 x86-64 little-endian 位元組**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch06/code/m039-union-punning.cpp -o /tmp/m039-bad && /tmp/m039-bad
sizeof(int) = 4, bytes_per_int = 4
透過 union.ch 讀出的位元組（hex）：0x2a 0x00 0x00 0x00
從二進位檔讀回的 int：42
```

**2. 安全替代方案集合（`reinterpret_cast`、`std::memcpy`、C++20 `std::bit_cast`、C++17 `std::variant`）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch06/code/m039-safe-conversions.cpp -o /tmp/m039-good && /tmp/m039-good
=== 1. 原書 Listing 6.8：reinterpret_cast + sizeof（二進位串流 I/O）===
寫入並讀回的 int：42（大小：4 bytes）

=== 2. C++98–17 標準合規位元重解釋：std::memcpy ===
float 3.14159 的 IEEE-754 位元：0x40490fda

=== 3. C++20 推薦方案：constexpr std::bit_cast ===
bit_cast<uint32_t>(3.1415926f) = 0x40490fda
bit_cast<array<byte, sizeof(int)>>(42) = 0x2a 0x00 0x00 0x00

=== 4. C++17 若只是要「同位置存不同型別」：std::variant ===
目前存放 int：42
讀錯型別被即時攔截：std::get: wrong index for variant
```

### 4.5 筆者補充：跨機器二進位序列化還要注意什麼

*(筆者補充)* 就算改用了 `Listing 6.8` 的 `reinterpret_cast<const char*>(&n)` 與 `sizeof(n)`，只保證「同一台機器寫、同一台機器讀」沒問題。如果二進位檔要跨機器或跨網路傳輸，還必須額外處理兩件事：
1. **固定寬度整數型別**：改用 `<cstdint>` 的 `std::int32_t`／`std::uint32_t`，而非寬度依平台而異的 `int`。
2. **位元組序（endianness）**：x86-64 是 little-endian（`42` 存成 `2a 00 00 00`），網路協定通常用 big-endian；跨架構交換資料應統一序列化位元組序（C++20 可用 `std::endian::native` 檢查）。
3. **原書小註記**：`Listing 6.7` 與 `Listing 6.8` 省略了 `#include <fstream>`；文末 Recommendations 第 3 條將 `"conversion code"` 誤拼為 `"conversation code"`。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 聯合體（`union`） | 讓多個成員共用同一塊記憶體的複合型別，任一時刻最多僅一個成員為啟動狀態 |
| 啟動成員（active member） | `union` 中最後被寫入、目前生命週期有效的那個成員 |
| 型別雙關（type punning） | 直接把同一段記憶體位元組當作另一型別解讀的作法 |
| `std::bit_cast` | C++20 引入的編譯期安全位元重解釋工具，要求來源與目標等大且皆為 `trivially copyable` |
| `std::variant` | C++17 引入的型別安全聯合體（tagged union），會記錄目前存放的型別並在誤讀時拋例外 |

---

## 6. 重點整理

**原書 Recommendations**
- 盡可能避免任何使用者自訂、依賴實作細節的底層型別轉換。
- 非轉不可時，絕不要硬編碼型別大小等假設，善用 `sizeof` 等機制讓編譯器在編譯期替你決定。
- 清楚註記並集中隔離每一處型別轉換程式碼與其架構假設，方便日後換編譯器或移植平台時逐一核查。

**筆者實務補充**
- 在 C++ 裡不要用 `union` 做 type punning：二進位 I/O 用 `reinterpret_cast<const char*>`＋`sizeof`、位元重解釋用 C++20 `std::bit_cast`（舊標準用 `std::memcpy`）、多型別擇一存放用 C++17 `std::variant`。

- **See also**：
  - [Mistake 31：Using C-style casts](../ch05/m031-using-c-style-casts.md)（C++ 四種顯式轉型與 `reinterpret_cast` 的限制）
- **所以呢**：繞過型別系統的另一個重災區是 C 風格的可變參數清單 `...`（varargs）——下一篇 [Mistake 40](m040-using-varargs-for-variable-parameter-lists.md) 要看為什麼 `va_arg` 一寫錯型別就會靜默讀出垃圾值甚至崩潰。
