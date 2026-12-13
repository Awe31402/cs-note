# Mistake 7：沒有用 `nullptr`（Failing to use nullptr）

> 原書：Ch2 §2.7（Part 1 Modern C++ ／ 第 2 章 Better modern C++: Classes and types）｜分類：可讀性（略增有效性）｜最低標準：C++11

C++11 以前，「這個指標現在沒指向任何東西」只能寫成 `0` 或 `NULL`。可是 `0` 本來是整數，`NULL` 在多數實作裡也是個整數。讀的人要停下來想「這個 0 是數字還是指標？」，編譯器在多載和樣板裡也可能把它當成整數。`nullptr` 是專門給指標用的「空」，不會跟整數搞混。

---

## 1. 基本概念

> "However, modern C++ provides nullptr, a literal value representing a null value, specifically for a pointer. Its most significant advantage is its clarity of intention; its purpose is easy to understand and grasp quickly." — Ch2 §2.7 Mistake 7 / Solution

| 寫法 | 型別 | 能指定給指標？ | 能指定給 `int`？ | 標準 |
| --- | --- | --- | --- | --- |
| `0` | `int` | 能（特例：字面值 0 可轉成空指標） | 能 | C++98 |
| `NULL` | 實作決定：GCC 是 `__null`（整數），也可能是 `0`、`0L` | 能 | 多半能（GCC 會警告） | C 傳下來的巨集 |
| `nullptr` | `std::nullptr_t` | 能 | **不能** | C++11 |

> "However, the literal zero is not a pointer, and it can cause momentary confusion. While many developers are familiar with this usage, it is harder to read than the frowned-upon NULL macro." — Ch2 §2.7 Mistake 7 / Analysis

---

## 2. 錯誤長什麼樣（全景）

![同一個「空」，三種寫法遇到多載 f(int) / f(char*) 時](figs/m007-null-overload.png)

原書主要講可讀性，但 `0`／`NULL` 真正會出事的地方是**多載**和**樣板** *(筆者補充，見 4.4 實測)*：
- `f(0)` 一定選 `f(int)`：如果你本意是傳空指標，就叫錯函式了，而且**沒有任何警告**。
- `f(NULL)` 在 GCC、Clang 都是編譯錯誤（ambiguous）。
- `f(nullptr)` 只能轉成指標，一定選 `f(char*)`。

**怎麼認出來**：
- 指標初始化或比較時寫 `0`：`Student* sammy = 0;`、`if (p == 0)`。
- 程式碼裡出現 `NULL`（原書 Mistake 28 專門講它）。
- 函式有「整數」和「指標」兩種多載，呼叫時傳 `0`。

### 2.1 相關語言規則地圖

```text
C      NULL 巨集                       ---- Mistake 28
C++98  字面值 0 可以轉成空指標         ---- Listing 2.13 的寫法
C++11  nullptr（型別 std::nullptr_t）  ---- 本篇主角
C++11  完美轉發（std::forward）        ---- 0 轉手後變成 int，nullptr 轉手後還是空指標（4.4）
```

---

## 3. 判斷與修正流程

入口：在程式碼裡看到 `0` 或 `NULL`

```text
看到 0 或 NULL ->
    它代表的是指標嗎？
        不是（真的是數字 0）-> 保留
        是 -> 換成 nullptr                                        ## 4.3
            這個值會傳給有多載的函式、或經過樣板轉手嗎？（重點關注）
                會 -> 一定要 nullptr，否則可能叫錯函式或編不過      ## 4.4
    delete 完指標還會繼續存在嗎？
        會 -> 立刻設成 nullptr，避免 use-after-free                ## 4.3
        更好 -> 改用 unique_ptr，根本不用自己 delete               ## Mistake 8
```

---

## 4. 詳細分析

### 4.1 Problem：到處都是 0（Listing 2.13）

> "Reading the literal zero can be confusing because that value is used in multiple contexts." — Ch2 §2.7 Mistake 7 / Problem

```cpp
// 原書 Listing 2.13（節錄 main，註解是筆者加的）
int main() {
    // 原書：Better than the NULL macro but not quite as obvious
    Student* sammy = 0;
    Student* ginny = 0;
    Student* gene = 0;
    // 這裡的 0 是 id（整數）……
    sammy = new Student("Samuel", 0, 3.75);
    ginny = new Student("Virginia", 1, 3.8);
    // ……這裡的 0 是 gpa（浮點數）
    gene = new Student("Eugene", 2, 0);
}
```

短短幾行裡，`0` 分別代表「空指標」「學號 0」「GPA 0」。原書的意思是：都寫 `0`，讀的人得看上下文才知道是哪一種。

> 📝 **筆者註記（原書範例的 bug）**：Listing 2.13 和 2.14 的 `Student` 建構子寫的是 `gpa(0)`，把成員 `gpa` **寫死成 0**，傳進來的參數只拿去做檢查。實測：
> ```text
> $ g++ -std=c++20 -Wall -Wextra -Wshadow m007-student.cpp -o y && ./y      # g++ 11.4
> m007-student.cpp:10:53: warning: declaration of ‘gpa’ shadows a member of ‘Student’ [-Wshadow]
> sammy->gpa = 0（傳進去的是 3.75）
> ```
> 應該寫成 `gpa(gpa)`。參數和成員同名（shadowing）讓這種錯更難看出來，見 Mistake 61。另外兩個 listing 都只 `new` 不 `delete`。

### 4.2 Analysis：編譯器沒問題，問題在人

> "The compiler is smart enough to take the integer literal value and do the right thing with the pointer." — Ch2 §2.7 Mistake 7 / Analysis

在 Listing 2.13 這種**單純指定給指標**的場合，`0` 完全正確，編譯器知道要把它轉成空指標。原書在這裡的論點是可讀性：`0` 不像指標，`NULL` 雖然看起來像指標，「但在多數實作裡它其實不是」。本機就是這樣：

```text
$ printf '#include <cstddef>\nNULL\n' | g++ -E -x c++ - | tail -1
__null          ← GCC 內建的整數型空指標常數，不是指標型別
```

### 4.3 Solution：用 `nullptr`（Listing 2.14）

> "Another distinct advantage of this literal is that the compiler cannot confuse it with a function parameter of type int." — Ch2 §2.7 Mistake 7 / Solution

```cpp
// 原書 Listing 2.14（節錄 main）
int main() {
    // nullptr：一看就知道是「還沒指向任何東西的指標」
    Student* sammy = nullptr;
    Student* ginny = nullptr;
    Student* gene = nullptr;
    sammy = new Student("Samuel", 0, 3.75);
    ...
}
```

原書的第二條 Recommendation 是：**`delete` 完立刻設成 `nullptr`**。之後不小心再用，會變成「對空指標取值」（通常立刻當機，容易找）；不設的話是「用已釋放的記憶體」（use-after-free，可能過很久才出怪事）。

> 📝 **筆者註記**：原書說 "A previous mistake demonstrated this confusion"（`0` 被當成 `int` 參數），但前面的 Mistake 1～6 都沒有這個例子；它的 See also 指向的是後面的 Mistake 28。筆者在 4.4 補上實測。

### 4.4 實測：多載和樣板轉手

*(筆者補充)*

```cpp
// notes/ch02/code/m007-nullptr.cpp（節錄）
void f(int)   { std::puts("  -> f(int)"); }
void f(char*) { std::puts("  -> f(char*)"); }

struct Widget { explicit Widget(int*) {} };

int main() {
    f(0);
    f(nullptr);
    // f(NULL);                                   ← -DUSE_NULL 才編這行
    // std::make_unique<Widget>(0);               ← -DFORWARD 才編這行
    auto w2 = std::make_unique<Widget>(nullptr);
}
```

```text
$ g++ -std=c++20 -Wall -Wextra m007-nullptr.cpp -o x && ./x      # g++ 11.4
f(0):
  -> f(int)              ← 想傳空指標，結果叫到 int 版本
f(nullptr):
  -> f(char*)
sizeof(nullptr)=8，型別是 std::nullptr_t

$ g++ -std=c++20 -DUSE_NULL m007-nullptr.cpp
error: call of overloaded ‘f(NULL)’ is ambiguous
note: candidate: ‘void f(int)’
note: candidate: ‘void f(char*)’

$ g++ -std=c++20 -DFORWARD m007-nullptr.cpp
m007-nullptr.cpp:22:39:   required from here
/usr/include/c++/11/bits/unique_ptr.h:962:30: error: invalid conversion from ‘int’ to ‘int*’ [-fpermissive]
```

最後一個最值得注意：直接寫 `Widget w(0);` 是可以的（字面值 0 能轉成指標），但經過 `make_unique` 轉手之後，`0` 只剩下「一個 `int`」，不再是「字面值 0」，就不能轉成 `int*` 了。`nullptr` 不管轉手幾次，型別都是 `std::nullptr_t`，永遠能轉成指標。clang++ 14 結果相同（它用的是 libstdc++ 12 的標頭，`-DFORWARD` 的訊息是 `no matching constructor for initialization of 'Widget'`）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 空指標（null pointer） | 不指向任何物件的指標 |
| `nullptr` | C++11 的空指標字面值，型別是 `std::nullptr_t` |
| `NULL` | 從 C 繼承的巨集，展開成實作定義的空指標常數 |
| 空指標常數（null pointer constant） | 可以轉成空指標的值：字面值 `0`、`NULL`、`nullptr` |
| 多載決議（overload resolution） | 編譯器在多個同名函式中挑出最適合的那個 |
| 完美轉發（perfect forwarding） | 樣板把參數原封不動交給另一個函式，例如 `make_unique` |
| use-after-free | 使用已經 `delete` 的記憶體，屬於未定義行為 |
| 遮蔽（shadowing） | 參數或區域變數跟成員同名，把成員蓋住 |

---

## 6. 重點整理

**原書 Recommendations**
- 指標宣告時如果還沒有物件可指，初始化成 `nullptr`。
- `delete` 完立刻把指標設成 `nullptr`，避免 use-after-free。

**筆者實務補充**
- `0` 遇到多載會叫到 `int` 版本、經過樣板轉手會變成整數；`NULL` 在 GCC／Clang 遇到多載直接編不過。`nullptr` 兩種情況都沒問題。
- 寫 `nullptr` 是把「我說的是指標」寫給人和編譯器看。俗話：零就是零，空就是空，不要一個字兼兩份差。

- **See also**：[Mistake 28](../ch05/m028-misunderstanding-null.md)（`NULL` 巨集）、[Mistake 8](m008-not-using-uniqueptrs-for-exclusive-ownership.md)、[Mistake 9](m009-not-using-sharedptrs-for-shared-ownership.md)（智慧指標，`nullptr` 的好去處）、[Mistake 76](../ch10/m076-allowing-resource-leaks-when-using-exceptions.md)、[Mistake 77](../ch10/m077-failing-to-use-the-raii-pattern.md)（資源洩漏與 RAII）、[Mistake 61](../ch09/m061-misunderstanding-variable-shadowing.md)（遮蔽）。
- **所以呢**：`delete` 完設 `nullptr` 只是補救；下一篇 [Mistake 8](m008-not-using-uniqueptrs-for-exclusive-ownership.md) 用 `unique_ptr` 讓你根本不用自己 `delete`。
