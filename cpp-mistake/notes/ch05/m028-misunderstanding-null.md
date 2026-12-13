# Mistake 28：誤解 NULL（Misunderstanding NULL）

> 原書：Ch5 §5.3（Part 2 Transitional C++ ／ 第 5 章 C idioms）｜分類：可讀性，有時影響有效性、正確性｜最低標準：C++11（`nullptr`）

`NULL` 讀起來像「空指標」，但在 C++ 裡它只是一個巨集，展開成某種**整數 0**。到底是哪種整數，由實作決定。於是 `compute(NULL)` 在有 `compute(long)` 和 `compute(long*)` 兩個多載時，會選到 `long` 那個，換到 32 位元平台甚至編譯不過。C++11 的 `nullptr` 有自己的型別 `std::nullptr_t`，只能變成指標，不會變成整數，所以永遠選到指標版本。

---

## 1. 基本概念

> "The NULL macro reads as “a pointer that references no valid memory object.”" — Ch5 §5.3 Mistake 28 / Analysis

| 寫法 | 型別 | 能變成整數？ | 能變成指標？ |
| --- | --- | --- | --- |
| `0` | `int` | 能 | 能（空指標常數） |
| `NULL`（g++／clang，x86-64） | `__null`，表現得像 `long` | 能（g++ 會警告） | 能 |
| `NULL`（C 的定義 `((void*)0)`） | `void*` | 在 C++ 不能 | 在 C++ 只能給 `void*` |
| `nullptr` | `std::nullptr_t` | **不能** | 能，任何指標型別 |

- **空指標常數（null pointer constant）**：可以變成任何指標型別的空值。C++11 前只有「值為 0 的整數常數」，C++11 加了 `nullptr`。
- C++ 標準規定 `NULL` 是「實作定義的空指標常數」。C 可以定義成 `((void*)0)`，C++ 不行，因為 C++ 不允許 `void*` 自動轉成別的指標。

---

## 2. 錯誤長什麼樣（全景）

![compute(NULL) 在不同定義下的結果](figs/m028-null-defs.png)

同一行 `compute(NULL)`，在本機 x86-64 選到 `compute(long)`；加 `-m32` 編成 32 位元就變成「ambiguous」編譯錯誤；用原書引用的 `((void*)0)` 也編譯錯誤。只有 `nullptr` 每一列都對。

**怎麼認出來**：
- 把 `NULL` 拿來當數字：`long x = NULL;`、`char c = NULL;`（想表示 `'\0'`）。
- 函式有整數和指標兩種多載，呼叫時傳 `NULL` 或 `0`。
- 樣板或 `auto` 收 `NULL`：`auto p = NULL;` 推出來是整數，不是指標。
- 程式碼裡 `NULL`、`0`、`nullptr` 混著用。

### 2.1 相關語言規則地圖

```text
C         NULL 可以是 ((void*)0)；void* 能自動轉成任何指標
C++98     NULL 是整數常數 0（g++ 用 __null）；void* 不能自動轉
C++11     nullptr、std::nullptr_t；g++ 有 -Wzero-as-null-pointer-constant
C++14 起  空指標常數只剩「整數字面值 0」和 nullptr（CWG 903）
C23       C 也加了 nullptr
```

---

## 3. 判斷與修正流程

入口：程式碼裡出現 `NULL` 或拿 `0` 當指標

```text
看到 NULL／0 ->
    要的是數字 0？-> 寫 0（或 '\0'、0.0），不要寫 NULL              ## 4.3
    要的是空指標？
        C++11 以上 -> nullptr                                     ## 4.3
        C++98 舊程式 -> 0 或 NULL，傳給多載函式時要轉型 (long*)0
    有整數／指標兩種多載？（重點關注）
        傳 NULL 會選到整數版，換平台會變成 ambiguous             ## 4.4
        -> 改傳 nullptr；或拿掉容易混淆的多載
    想讓編譯器幫忙抓？-> g++ -Wzero-as-null-pointer-constant      ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：NULL 當數字、當指標各用一次（Listing 5.5）

> "Your system may have different sizes and a different definition of NULL." — Ch5 §5.3 Mistake 28 / Problem

```cpp
// 原書 Listing 5.5（註解是筆者加的）
long compute(long n) {  // increment the value
    return ++n;
}
long compute(long* p) {  // increment valid dereferenced pointer value
    if (p)
        return ++*p;
    return 0;
}
int main() {
    // 把 NULL 當數字 0 用
    long x = NULL;
    // 選 compute(long)，正確
    long n = compute(x);
    std::cout << n << '\n';
    // 想選 compute(long*)，結果也選到 compute(long)
    n = compute(NULL);
    std::cout << n << '\n';
    return 0;
}
```

### 4.2 Analysis：NULL 看起來像指標，其實不是

> "But that is part of the problem with this macro; it reads like a pointer and is used as a pointer, yet it is not a pointer." — Ch5 §5.3 Mistake 28 / Analysis

> 📝 **筆者註記**：
> - 原書引用的定義 `#define NULL ((void *)0)`（`unicode/utypes.h`）是 **C 的寫法**。在 C++ 裡，用這個定義 Listing 5.5 根本編譯不過：`long x = NULL` 是 `invalid conversion from ‘void*’ to ‘long int’`，`compute(NULL)` 是 `no matching function`（4.4）。原書實際跑的是編譯器內建的 `NULL`（g++／clang 的 `__null`），它在 x86-64 表現得像 `long`。
> - 原書說「some (perhaps most) compilers detect and warn」。本機實測 g++ 會警告（`-Wconversion-null`，預設就開）；**clang 14 連 `-Weverything` 都不警告**。

### 4.3 Solution：數字用 0，指標轉型；現代 C++ 用 `nullptr`（Listing 5.6）

> "First and foremost, do not use NULL as a slick zero value." — Ch5 §5.3 Mistake 28 / Solution

```cpp
// 原書 Listing 5.6（節錄 main，註解是筆者加的）
int main() {
    // 要數字就寫數字
    long m = 0;
    long n = compute(m);
    std::cout << n << '\n';
    // 轉成指標，才會選 compute(long*)
    n = compute((long*)NULL);
    std::cout << n << '\n';
    return 0;
}
```

> "The nullptr keyword is a pointer literal, so no games are being played or implicit conversions occurring:" — Ch5 §5.3 Mistake 28 / Solution

```cpp
// 原書片段
long* p = new long(42);
…
delete p;
p = nullptr;
```

> 📝 **筆者註記**：
> - 原書 Recommendations 第一條「Use the zero value to declare a pointer」是 C++11 以前的建議。C++11 以後應該寫 `nullptr`（原書 [Mistake 7](../ch02/m007-failing-to-use-nullptr.md) 也這樣說）。`(long*)NULL` 是 C 式轉型，[Mistake 31](m031-using-c-style-casts.md) 會說它的問題；直接寫 `compute(nullptr)` 就好。

### 4.4 實測

*(筆者補充)* `notes/ch05/code/m028-null.cpp`（`-DBOOK55`＝Listing 5.5 的兩個呼叫；`-DINT_OVL` 多一個 `compute(int)`；`-DNULL_INT`、`-DNULL_VOID` 把 `NULL` 換成 `0`、`((void*)0)`）：

```text
$ g++ -std=c++20 -Wall -Wextra -DBOOK55 -DINT_OVL m028-null.cpp -o x && ./x     # g++ 11.4，x86-64
warning: converting to non-pointer type ‘long int’ from NULL [-Wconversion-null]
warning: passing NULL to non-pointer argument 1 of ‘const char* compute(long int)’ [-Wconversion-null]
sizeof(NULL) = 8
NULL 是 long？ 1
NULL 是 int？  0
compute(x)    -> compute(long)
compute(NULL) -> compute(long)
compute(0L)   -> compute(long)
compute((long*)NULL) -> compute(long*)
compute(nullptr)     -> compute(long*)
decltype(nullptr) 是 std::nullptr_t？ 1

$ g++ -std=c++20 -m32 -DBOOK55 -DINT_OVL m028-null.cpp -o x && ./x             # 32 位元
sizeof(NULL) = 4
NULL 是 long？ 0
NULL 是 int？  1
compute(x)    -> compute(long)
compute(NULL) -> compute(int)
```

1. **換平台就換函式**：x86-64 的 `NULL` 像 `long`，有 `compute(int)` 也選 `compute(long)`；`-m32` 的 `NULL` 像 `int`，改選 `compute(int)`。
2. **原書 Listing 5.5 在 32 位元編譯不過**（沒有 `compute(int)`）：g++ `call of overloaded ‘compute(NULL)’ is ambiguous`，clang `call to 'compute' is ambiguous`。`int` 轉 `long` 和 `int` 轉 `long*` 一樣好，編譯器選不出來。
3. **`NULL` 定義成 `0`**（`-DNULL_INT`）：x86-64 也 ambiguous。定義成 `((void*)0)`（`-DNULL_VOID`）：`long x = NULL` 和 `compute(NULL)` 都是錯誤。
4. **`nullptr` 不會變成整數**：`long y = nullptr;` → `error: cannot convert ‘std::nullptr_t’ to ‘long int’ in initialization`。這正是我們要的。
5. **讓 g++ 抓出拿 `0` 當指標**：`long* p = 0;` 加 `-Wzero-as-null-pointer-constant` 會出 `warning: zero as null pointer constant`。但 `long* q = NULL;` 不會被這個選項抓到（`__null` 不算）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| `NULL` | `<cstddef>` 等標頭定義的巨集，C++ 裡是某種整數 0 |
| `__null` | g++／clang 內建的 `NULL`，大小跟指標一樣，能讓編譯器發警告 |
| `nullptr` | C++11 的空指標字面值，型別是 `std::nullptr_t` |
| 空指標常數（null pointer constant） | 可以變成任何指標型別空值的常數：`0` 或 `nullptr` |
| 多載決議（overload resolution） | 編譯器從同名函式裡挑最符合參數的那一個 |
| ambiguous | 有兩個以上一樣好的候選，編譯器拒絕選 |

---

## 6. 重點整理

**原書 Recommendations**
- 用 0 表示不指向任何東西的指標。
- 不要把 `NULL` 當數字 0 用。
- 不要把 `NULL` 當指標用，它不是指標。

**筆者實務補充**
- C++11 以後一律寫 `nullptr`，原書第一條（用 0）只適用舊程式。
- 整數和指標兩種多載很容易被 `NULL`／`0` 搞混；換平台（`-m32`）可能從「選錯」變成「編譯不過」。
- g++ 會警告 `NULL` 當整數，clang 不會；想全面清掉，用 `-Wzero-as-null-pointer-constant` 加 clang-tidy 的 `modernize-use-nullptr`。俗話：看起來像鴨子，不一定是鴨子。

- **See also**：[Mistake 7](../ch02/m007-failing-to-use-nullptr.md)（詳細討論 `nullptr`）、[Mistake 27](m027-depending-on-macros.md)（`NULL` 也是巨集）。
- **所以呢**：下一篇 [Mistake 29](m029-accessing-disk-files-using-file.md)：用 C 的 `FILE*` 讀檔，對比 `std::ifstream`。
