# Mistake 31：使用 C 式轉型（Using C-style casts）

> 原書：Ch5 §5.6（Part 2 Transitional C++ ／ 第 5 章 C idioms）｜分類：正確性、可讀性，稍微影響有效性｜最低標準：C++98（四種 C++ 轉型）；`std::bit_cast` 要 C++20

C 式轉型 `(T)x` 什麼都能轉：拿掉 `const`、把 `int` 當位元組看、把字元陣列當成 `double`、把基底類別指標硬轉成衍生類別。編譯器一聲不吭，錯了就是執行期的未定義行為。C++ 把轉型拆成四種：`const_cast`、`reinterpret_cast`、`static_cast`、`dynamic_cast`，每種只管一件事。名字又長又醜是故意的：讓人寫之前多想一下，也讓人用 `grep` 找得到。

---

## 1. 基本概念

> "C++-style casts are intentionally long and feel clumsy, but they document intent well and make the developer think twice about using one." — Ch5 §5.6 Mistake 31 / Solution

| C++ 轉型 | 做什麼 | 編譯期檢查 | 例子 |
| --- | --- | --- | --- |
| `static_cast<T>` | 相容型別之間的轉換 | 有，不相容就錯誤 | `static_cast<int>(3.99)` → 3 |
| `const_cast<T>` | 加上或拿掉 `const`／`volatile` | 只准改 cv 修飾 | 把 `const char*` 交給舊的 C 函式 |
| `reinterpret_cast<T>` | 把位元「當成」另一種型別 | 幾乎沒有 | `reinterpret_cast<char*>(&n)` |
| `dynamic_cast<T>` | 多型類別的往下轉型 | 執行期檢查 | 失敗時指標得到 `nullptr`，參考則丟 `std::bad_cast` |

- C 式轉型 `(T)x` 會依序試：`const_cast` → `static_cast` → `static_cast`＋`const_cast` → `reinterpret_cast` → `reinterpret_cast`＋`const_cast`，**第一個能成功的就用**。所以你看不出它到底做了哪一種。
- 函式式寫法 `T(x)`（例如 `int(d)`）跟 `(T)x` 是同一回事。

---

## 2. 錯誤長什麼樣（全景）

![四個 C 式轉型和對應的 C++ 轉型](figs/m031-four-casts.png)

Listing 5.12 的四個轉型都能編譯，也都印出了東西。但第一列改了 `const` 物件，第三列把字串的位元組當成 `double`（印出 `6.51887e+265`），第四列對一個 `B` 物件呼叫 `D` 的函式。換成 C++ 轉型後，第三列直接編譯錯誤，第四列在執行期得到 `nullptr`。

**怎麼認出來**：
- `(char*)`、`(int)`、`(Derived*)` 這種括號轉型。
- 轉型後拿掉了 `const`：`(char*)some_const_ptr`。
- 指標在不相關的型別之間轉：`(double*)buffer`、`(Foo*)&bar`。
- 基底類別指標轉成衍生類別，後面沒有檢查。

### 2.1 相關語言規則地圖

```text
C／C++98  (T)x、T(x)；static_cast／const_cast／reinterpret_cast／dynamic_cast
C++11     explicit 轉換運算子；std::static_pointer_cast、dynamic_pointer_cast（給 shared_ptr）
C++17     std::launder
C++20     std::bit_cast（不碰 UB 地看位元）；std::in_range、std::cmp_less（安全比較整數）
C++23     std::start_lifetime_as（還沒普及）
```

---

## 3. 判斷與修正流程

入口：想寫一個轉型

```text
想轉型 ->
    能不能改設計，不要轉？（多型、模板、正確的型別）-> 優先
    數值轉換（double → int、enum → int）-> static_cast              ## 4.3
    拿掉 const？
        交給不會改它的舊 C 函式 -> const_cast
        真的要寫入？（重點關注）-> 原本就是 const 的物件，寫入就是 UB  ## 4.4
    想看位元組／位元？
        看位元組 -> reinterpret_cast<const char*> 或 std::byte
        看浮點數的位元 -> std::bit_cast（C++20）或 memcpy            ## 4.4
        注意位元組順序（endianness）                                ## 4.4
    往下轉型？-> dynamic_cast，一定檢查結果；最好改成虛擬函式      ## 4.3
    找出所有 C 式轉型 -> g++ -Wold-style-cast -Wcast-qual           ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：四種 C 式轉型（Listing 5.12）

> "The C-style cast can complete all four behaviors without causing compilation problems." — Ch5 §5.6 Mistake 31 / Problem

```cpp
// 原書 Listing 5.12（註解是筆者加的）
struct B {
    virtual int compute() { return 0; }
};
struct D : public B {
    int n;
    D() : n(42) {}
    int compute() { return n; }
};
int main() {
    const char msg[] = "Hello, world";
    // 1. 拿掉 const，然後寫入
    char* p = (char*)msg;
    *(p+1) = 'a';
    std::cout << msg << '\n';
    int n = 0x2A2A2A2A;
    // 2. 把 int 當成一串位元組
    char* c = (char*)(&n);
    for (int i = 0; i < sizeof(int); ++i)
        std::cout << *(c+i);
    std::cout << '\n';
    // 3. 字元陣列當 double：沒有意義，但編譯得過
    std::cout << *((double*)msg) << '\n';
    B* b = new B();
    // 4. B 不一定是 D
    D* d = (D*)b;
    std::cout << d->compute() << '\n';
    return 0;
}
```

### 4.2 Analysis：編譯成功不代表有意義

> "However, a successful compilation is different from a meaningful compilation." — Ch5 §5.6 Mistake 31 / Problem

> "The third mistake is an abomination, where semantics is completely violated—the two types are incompatible and nontranslatable, yet this code compiles, resulting in undefined behavior." — Ch5 §5.6 Mistake 31 / Analysis

> 📝 **筆者註記**：第四個轉型，原書說「The virtual function in the derived class is not called correctly」。實際上 `d->compute()` 是透過物件裡的虛擬函式表（vtable）呼叫的，而物件是 `B`，所以呼叫到 `B::compute()`，印 0（4.4）。真正危險的是直接讀 `d->n`：`B` 物件裡根本沒有 `n`，ASan 會報 `heap-buffer-overflow`。

### 4.3 Solution：換成 C++ 轉型（Listing 5.13）

> "The static_cast transforms one compatible data type into another." — Ch5 §5.6 Mistake 31 / Solution

```cpp
// 原書 Listing 5.13（節錄 main，註解是筆者加的）
int main() {
    const char msg[] = "Hello, world";
    // 意圖寫清楚了，但寫入 const 物件仍然是 UB
    char* p = const_cast<char*>(msg);
    *(p+1) = 'a';
    std::cout << msg << '\n';
    int n = 0x2A2A2A2A;
    char* c = reinterpret_cast<char*>(&n);
    for (int i = 0; i < sizeof(int); ++i)
        std::cout << *(c+i);
    std::cout << '\n';
    // 打開這行會編譯錯誤：型別不相容
    // std::cout << static_cast<double*>(msg) << '\n';
    // 合理的數值轉換
    std::cout << static_cast<double>(n) << '\n';
    B* b = new B();
    // 執行期檢查：b 不是 D，得到 nullptr
    D* d = dynamic_cast<D*>(b);
    if (d)
        std::cout << d->compute() << '\n';
    else
        std::cout << "incompatible downcast\n";
    return 0;
}
```

> 📝 **筆者註記**：
> - Listing 5.13 的 `const_cast` 只是把意圖寫清楚，**沒有讓程式變正確**。`msg` 本來就宣告成 `const`，透過 `const_cast` 寫入它仍然是未定義行為。本機看起來能動，只是因為 `msg` 是區域變數、放在可寫的 stack 上；換成全域的 `const` 陣列（放在唯讀的 `.rodata`）就直接 segfault（4.4）。`const_cast` 只該用在「物件本來不是 `const`，只是被當成 `const` 傳進來」的情況。
> - 原書說 `dynamic_cast`「The result of the cast is checked at run time, making it possible to compile cleanly yet crash while running」。比較精確的說法是：指標版本失敗時回傳 `nullptr`，不檢查就用才會當掉；參考版本失敗時丟 `std::bad_cast`。

### 4.4 實測

*(筆者補充)* `notes/ch05/code/m031-listing-5-12.cpp`、`m031-listing-5-13.cpp`（原書程式，只加 `#include`）：

```text
$ g++ -std=c++20 -Wall -Wextra m031-listing-5-12.cpp -o x && ./x       # g++ 11.4；clang 14、-O2 結果都一樣
warning: comparison of integer expressions of different signedness: ‘int’ and ‘long unsigned int’ [-Wsign-compare]
Hallo, world
****
6.51887e+265
0
$ g++ -std=c++20 -Wall -Wextra m031-listing-5-13.cpp -o x && ./x
Hallo, world
****
7.07406e+08
incompatible downcast
$ g++ -std=c++20 -DSTATIC_PTR m031-listing-5-13.cpp
error: invalid ‘static_cast’ from type ‘const char [13]’ to type ‘double*’
```

1. **`-Wall -Wextra` 對 C 式轉型一句都沒說**（只抓到 `int i < sizeof(int)` 的有號／無號比較）。要另外開：

```text
$ g++ -std=c++20 -Wcast-qual -Wold-style-cast -Wcast-align=strict m031-listing-5-12.cpp
15: warning: use of old-style cast to ‘char*’ [-Wold-style-cast]
15: warning: cast from type ‘const char*’ to type ‘char*’ casts away qualifiers [-Wcast-qual]
25: warning: cast from ‘const char*’ to ‘double*’ increases required alignment of target type [-Wcast-align]
28: warning: use of old-style cast to ‘struct D*’ [-Wold-style-cast]
```

2. 其他陷阱在 `m031-casts.cpp`：

```text
$ g++ -std=c++20 -Wall -Wextra m031-casts.cpp -o x && ./x             # 零警告
0x41424344 的位元組：DCBA
static_cast<int>(3.99) = 3
1.0f 的位元 = 0x3f800000
```

   - **位元組順序**：原書用 `0x2A2A2A2A`，四個位元組都一樣，看不出順序。換成 `0x41424344`，x86-64（little-endian）印 `DCBA`。這就是原書說「not all architectures represent data in the same way」的意思。
   - **看浮點數的位元**：用 `memcpy` 或 C++20 的 `std::bit_cast<unsigned>(1.0f)`（g++ 11 可用，結果一樣是 `0x3f800000`），不要用 `*(unsigned*)&f`。
3. **改全域 `const`**（`-DGLOBAL_CONST`）：`g_msg` 在 `.rodata` 區段，`const_cast` 之後寫入 → `Segmentation fault`（exit 139）。
4. **錯誤的往下轉型**（`-DREAD_N`，`D* d = (D*)b;` 再讀 `d->n`）：一般執行印 `d->n = 0`（剛好讀到 0）。`-fsanitize=undefined` 報 `runtime error: downcast of address … which does not point to an object of type 'D'`；`-fsanitize=address` 報 `heap-buffer-overflow`、`READ of size 4`。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| C 式轉型（C-style cast） | `(T)x` 或 `T(x)`，會自動挑一種 C++ 轉型來做 |
| 往下轉型（downcast） | 基底類別指標／參考轉成衍生類別 |
| 虛擬函式表（vtable） | 多型物件裡記錄「該呼叫哪個虛擬函式」的表 |
| 位元組順序（endianness） | 多位元組數字在記憶體裡的排列；x86-64 是 little-endian（低位元組在前） |
| `std::bit_cast` | C++20，把一個物件的位元原樣變成另一種同大小的型別，不是 UB |
| `.rodata` | 執行檔的唯讀資料區段，寫入會 segfault |

---

## 6. 重點整理

**原書 Recommendations**
- 能不轉型就不轉型。
- C++ 程式碼跟 C 函式介接時，用 `const_cast`。
- 檢查 `dynamic_cast` 的結果，確定指標相容。
- 用 `reinterpret_cast` 前要想清楚：不同架構的資料表示不同，很容易掉進未定義行為。

**筆者實務補充**
- `const_cast` 只改「型別上的 const」；物件本身是 `const` 的話，寫入就是 UB，全域的會直接 segfault。
- `-Wall -Wextra` 不會抓 C 式轉型，要加 `-Wold-style-cast -Wcast-qual`。
- 想看位元用 `std::bit_cast` 或 `memcpy`；`0x2A2A2A2A` 這種數字會藏住位元組順序的問題。俗話：轉型就像撕掉標籤，撕之前先確定裡面裝的是什麼。

- **See also**：[Mistake 28](m028-misunderstanding-null.md)（`(long*)NULL` 也是 C 式轉型）、[Mistake 39](../ch06/m039-using-unions-for-type-conversion.md)（用 `union` 轉型別）。原書本節沒有列 See also。
- **所以呢**：下一篇 [Mistake 32](m032-converting-text-with-atoi.md)：用 `atoi` 把文字轉成數字，出錯時它不會告訴你。
