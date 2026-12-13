# Mistake 20：沒有用新的格式化功能（Not using new formatting functionality）

> 原書：Ch4 §4.3（Part 1 Modern C++ ／ 第 4 章 Better modern C++: Additional topics）｜分類：有效性、可讀性（有時影響正確性）｜最低標準：C++20（`std::print` 要 C++23）

要印「Dinah is a student aged 26 carrying a gpa of 3.30」，C 的 `printf` 寫法好讀，但格式和參數對不上就是未定義行為；C++ 的 `stringstream` 型別安全，但遇到「補零、對齊」就變得很囉嗦。C++20 的 `std::format` 結合兩者：`std::format("{} is aged {}", name, age)`，用 `{}` 當佔位符，型別由編譯器處理。不過原書示範的 `{:0^4}` 其實是錯的：GPA 4.0 會印成 `0400`。

> 📝 **本機環境**：g++ 11.4 的 libstdc++ 沒有 `<format>`（GCC 13 才有）。本篇 `std::format` 範例用 clang 14＋libc++ 14 編譯：libc++ 14 的 `<format>` 預設是關掉的，`scripts/cxx_format.sh` 把它打開並補上缺的符號，只給筆記實測用。

---

## 1. 基本概念

> "Modern C++ offers a slick solution that combines all of the ease of specification of a printf family function with the type safety of a string stream." — Ch4 §4.3 Mistake 20 / Solution

| 做法 | 好讀 | 型別安全 | 格式控制 | 標準 |
| --- | --- | --- | --- | --- |
| `printf`／`sprintf` | 好 | 否（`-Wformat` 會幫忙抓） | 好 | C |
| `std::stringstream` + `<iomanip>` | 差 | 是 | 囉嗦 | C++98 |
| `std::format` | 好 | 是 | 好 | C++20 |
| `std::print`／`std::println` | 好 | 是 | 好 | C++23 |

`std::format` 的格式規格（format spec）寫在 `{}` 裡冒號後面：`{[索引]:[填充][對齊][寬度][.精度][型別]}`。

| 規格 | 意思 | 例子 → 結果 |
| --- | --- | --- |
| `{}` | 預設格式 | `3.3` → `3.3` |
| `{:.2f}` | 定點、小數點後 2 位 | `4.0` → `4.00` |
| `{:>8}` | 靠右、寬度 8 | `"Dinah"` → `   Dinah` |
| `{:*<8}` | 靠左、寬度 8、用 `*` 填滿 | `"Dinah"` → `Dinah***` |
| `{:0^4}` | **置中**、寬度 4、用 `0` 填滿 | `4.0` → `0400` |
| `{1}`、`{0}` | 依位置取參數 | 可以重複、可以換順序 |

---

## 2. 錯誤長什麼樣（全景）

![學校要的 GPA 格式，三種寫法實測](figs/m020-gpa-format.png)

學校要求 GPA 一律印成「一位整數、小數點、兩位小數」（4 → `4.00`，3.5 → `3.50`）。原書的 `stringstream` 寫法（Listing 4.6）和 `std::format` 寫法（Listing 4.7）都只在 GPA 本來就有一兩位小數時剛好成立；整數 GPA 4.0 會印成 `4000` 和 `0400`。正確的格式是「小數點後 2 位」：`{:.2f}`。

**怎麼認出來**：
- `sprintf(buffer, …)` 配一個固定大小的 `char buffer[256]`。
- `printf("%s", s.c_str())`：為了 `%s` 還要把 `std::string` 轉成 `char*`。
- 一長串 `<< std::setw(…) << std::setfill(…) <<` 只為了對齊或補零。

### 2.1 相關語言規則地圖

```text
C      printf / sprintf / snprintf（Mistake 36）
C++98  iostream、stringstream、<iomanip>（setw、setfill、setprecision、fixed）
C++20  std::format、std::format_to、std::vformat；格式字串在編譯期檢查   ---- 本篇主角
C++23  std::print / std::println；格式化 range、tuple
```

---

## 3. 判斷與修正流程

入口：要把幾個值組成一段文字

```text
組字串／輸出 ->
    編譯器有 <format> 嗎？（GCC 13+、clang 17+ 的 libc++、MSVC 19.29+）
        有 -> std::format("…{}…", args…)；C++23 直接 std::println        ## 4.3
            要固定小數位數？（重點關注）                                 ## 4.4
                -> {:.2f}，不是 {:0^4}（^ 是置中，不是小數點）
        沒有 -> {fmt} 函式庫（std::format 的前身，API 幾乎一樣），
              或 stringstream + std::fixed + std::setprecision(2)        ## 4.4
    還在用 sprintf？
        -> 至少換成 snprintf（不會寫爆 buffer），並保持 -Wall 開著      ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：`sprintf` 好讀但危險（Listing 4.5）

> "The compiler did no checking to ensure that the types matched the specifiers nor that the number of variables was equal to the number of specifiers." — Ch4 §4.3 Mistake 20 / Problem

```cpp
// 原書 Listing 4.5（節錄，註解是筆者加的）
Student dinah("Dinah", 26, 3.3);
// 固定大小的 buffer：字串太長就寫爆
char buffer[256];
// %s 要 char*，所以要 .c_str()
sprintf(buffer, "%s is a student aged %d carrying a gpa of %.2f",
    dinah.name.c_str(), dinah.age, dinah.gpa);
std::cout << buffer << '\n';
```

> 📝 **筆者註記**：「compiler did no checking」在標準層面是對的（`printf` 只是一個接 `...` 的函式），但現代編譯器會**額外**檢查格式字串：g++ 的 `-Wformat` 就算不加 `-Wall` 也會警告（4.4）。前提是格式字串是**字面值**；從變數或檔案讀進來的格式字串就沒有人檢查了。

### 4.2 Analysis：`stringstream` 安全但囉嗦（Listing 4.6）

> "Its most significant benefit is that there is no way to get undefined behavior from incorrectly specifying variables; the underlying character stream will properly format whatever data type is used." — Ch4 §4.3 Mistake 20 / Analysis

原書為了把 GPA 補成兩位小數，寫了這段：

```cpp
// 原書 Listing 4.6（節錄，註解是筆者加的）
std::stringstream str;
// 先把 gpa 轉成字串，量長度
str << dinah.gpa;
std::string gpa_str(str.str());
str.str("");
// 再補 (4 - 長度) 個 '0'
str << dinah.name << " is a student aged " << dinah.age << " carrying a gpa of "
    << gpa_str << std::setw(4 - gpa_str.size()) << std::setfill('0') << "";
```

> 📝 **筆者註記**：這段只在 GPA 有一位或兩位小數時正確：`4.0` 轉成字串是 `"4"`（沒有小數點），補 3 個 `0` 變成 `"4000"`（4.4 實測）。`stringstream` 其實有直接的寫法：`<< std::fixed << std::setprecision(2) << dinah.gpa`，就會得到 `4.00`。

### 4.3 Solution：`std::format`（Listing 4.7）

> "Better, however, is the fact that the compiler figures out the data type and does the conversion to a string automatically and with type safety." — Ch4 §4.3 Mistake 20 / Solution

```cpp
// 原書 Listing 4.7（節錄，註解是筆者加的）
Student dinah("Dinah", 26, 3.3);
// {} 是佔位符；{:0^4} 原書想表達「寬度 4、用 0 補」
std::cout << std::format("{} is a student aged {} carrying a gpa of {:0^4}",
    dinah.name, dinah.age, dinah.gpa) << '\n';
```

> 📝 **筆者註記（原書勘誤）**：`{:0^4}` 的 `^` 是**置中對齊**，意思是「寬度 4、內容置中、兩邊用 `0` 填滿」。`3.3`（3 個字元）右邊補一個 `0` 剛好變成 `3.30`；但 `4.0` 的預設格式是 `"4"`，置中補成 `0400`。原書說「a GPA of 4 will be output as 4.00」是錯的，正確寫法是 `{:.2f}`。

> 📝 **筆者註記**：原書的 Note 說 Clang 已經實作 `std::format`。這要看**標準函式庫**，不是編譯器：clang 用 libstdc++ 時跟 GCC 一樣（GCC 13 起）；用 libc++ 時要 libc++ 17 才正式提供（本機 libc++ 14 是預設關閉的實驗版）。

### 4.4 實測

*(筆者補充)*

**`printf` 的檢查**（g++ 11.4）：

```cpp
// notes/ch04/code/m020-printf-mismatch.cpp
// age 和 gpa 對調
std::printf("%s is aged %d, gpa %.2f\n", name.c_str(), gpa, age);
```

```text
$ g++ -std=c++20 -Wall -Wextra m020-printf-mismatch.cpp -o x && ./x
warning: format ‘%d’ expects argument of type ‘int’, but argument 3 has type ‘double’ [-Wformat=]
warning: format ‘%f’ expects argument of type ‘double’, but argument 4 has type ‘int’ [-Wformat=]
Dinah is aged 26, gpa 3.30
```

輸出**看起來是對的**，這才可怕：x86-64 的呼叫慣例把 `double` 放在 xmm 暫存器、`int` 放在一般暫存器，`printf` 剛好各自從對的地方拿。換一個平台（或多加幾個參數）結果就不一樣了，這是未定義行為。傳 `std::string` 給 `%s`（`-DPASS_STRING`）同樣有警告，執行時印出亂碼。

**原書兩種補零寫法 vs `{:.2f}`**：

```text
$ g++ -std=c++20 m020-listing-4-6.cpp -o x && ./x      # 原書 Listing 4.6 的做法
3.3 -> "3.30"
3.85 -> "3.85"
3.5 -> "3.50"
4 -> "4000"
2 -> "2000"

$ scripts/cxx_format.sh -Wall -Wextra m020-format.cpp -o x && ./x      # clang 14 + libc++ 14
sprintf : Dinah is a student aged 26 carrying a gpa of 3.30
sstream : Dinah is a student aged 26 carrying a gpa of 3.30
GPA   {:0^4}  {:.2f}
3.3     3.30   3.30
3.85    3.85   3.85
3.5     3.50   3.50
4       0400   4.00
2       0200   2.00
[26] [Dinah] [   Dinah] [Dinah***]
```

**格式和型別對不上**：`std::format("{:d}", name)`（字串配整數格式）在 C++20 規定**編譯期**就要報錯（格式字串是 `consteval` 檢查）；libc++ 14 的實驗版還沒做到，執行時丟例外：

```text
libc++abi: terminating with uncaught exception of type std::__1::format_error: The format-spec type has a type not supported for a string argument
```

不管哪一種，都不會像 `printf` 那樣默默印出錯的東西。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 格式字串（format string） | 含有佔位符的字串，`"{} is aged {}"` |
| 格式規格（format spec） | `{}` 裡冒號後面的部分，控制填充、對齊、寬度、精度、型別 |
| `std::format` | C++20，依格式字串產生 `std::string`，型別安全 |
| `std::print`／`std::println` | C++23，直接輸出，不用 `std::cout <<` |
| `-Wformat` | g++／clang 檢查 printf 類函式的格式字串和參數型別 |
| `std::fixed`＋`std::setprecision` | iostream 固定小數位數的寫法 |
| {fmt} | `std::format` 的前身開源函式庫，舊編譯器可用 |

---

## 6. 重點整理

**原書 Recommendations**
- 用 `std::format` 取得 printf 式的好讀，又沒有它暗藏的問題。
- `stringstream` 比 printf 型別安全，但細緻的格式控制比較麻煩。
- 有些編譯器還沒實作 `std::format`，先確認你的有沒有。
- C++23 的 `std::print`、`std::println` 讓輸出更簡單，寫法跟 Java、Python 類似。

**筆者實務補充**
- 固定小數位數用 `{:.2f}`；原書的 `{:0^4}` 是「置中、用 0 補」，GPA 4.0 會印成 `0400`。
- 有沒有 `std::format` 看的是標準函式庫版本（libstdc++ 13、libc++ 17），不是編譯器品牌；沒有就用 {fmt}。
- 還在用 printf 類函式時，`-Wall` 的 `-Wformat` 會幫你抓大部分對不上的參數。俗話：佔位符要跟客人對上號，不然坐錯位子還不知道。

- **See also**：[Mistake 36](../ch06/m036-input-and-output-using-scanf-and-printf.md)（scanf／printf 的問題）、[Mistake 18](m018-not-using-variadic-templates.md)（`std::format` 本身就是可變參數樣板）。
- **所以呢**：下一篇 [Mistake 21](m021-not-using-ranges-with-containers.md) 用 ranges 把「轉換、過濾、加總」接成一條管線。
