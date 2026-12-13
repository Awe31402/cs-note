# Mistake 35：偏好陣列而不用 vector（Preferring arrays to vectors）

> 原書：Ch5 §5.10（Part 2 Transitional C++ ／ 第 5 章 C idioms）｜分類：有效性、可讀性，可能影響正確性｜最低標準：C++98（`std::vector`）；`std::array` 要 C++11；`std::erase_if` 要 C++20

C 只有一種內建容器：陣列。用它裝物件有四個麻煩。第一，每個元素一開始就要建好，所以類別一定要有預設建構子，哪怕「沒有名字、沒有年齡的人」根本沒意義。第二，大小要先猜，猜小了就越界。第三，`new[]` 出來的要自己 `delete[]`。第四，刪掉一個元素時得自己發明「這格無效」的記號。`std::vector` 只裝你放進去的東西、自己長大、自己釋放，刪除也有現成函式。大小固定時用 `std::array`。

---

## 1. 基本概念

> "Replacing an array with a vector is almost always the correct choice." — Ch5 §5.10 Mistake 35 / Solution

| 需求 | 選擇 | 說明 |
| --- | --- | --- |
| 大小編譯期就知道、不會變 | `std::array<T, N>` | 跟 C 陣列一樣快，但知道自己的大小、可以複製、`at()` 會檢查 |
| 大小執行期才知道、會變 | `std::vector<T>` | 連續記憶體，自己長大 |
| 大概知道要放幾個 | `v.reserve(n)` | 先配好記憶體，`size()` 還是 0 |
| 要 n 個「預設值」元素 | `v.resize(n)` 或 `std::vector<T> v(n)` | 這兩個才需要預設建構子 |
| 加元素 | `push_back`、`emplace_back` | 見 [Mistake 15](../ch03/m015-failing-to-use-emplacement.md) |
| 刪元素 | `erase`、`std::erase_if`（C++20） | 不用自己做「無效」標記 |

- **backing array**：`vector` 內部那塊真正放元素的陣列。滿了就配一塊更大的（libstdc++ 是兩倍），把元素搬過去，舊的釋放。
- 搬家之後，**指向舊元素的指標、參考、迭代器全部失效**。

---

## 2. 錯誤長什麼樣（全景）

![陣列和 vector 的比較](figs/m035-array-vs-vector.png)

紅色三列是 Listing 5.22 實際踩到的：為了陣列硬加的預設建構子、`people[1]` 的 `age` 是垃圾值、`new Person[count]` 沒有 `delete[]`。最後一列是 `vector` 自己的坑：擴充後舊指標會失效。

**怎麼認出來**：
- `T arr[N]`、`new T[n]`，尤其 `T` 是類別。
- 類別裡有一個只是為了陣列存在的預設建構子，成員給的是假值（`""`、`0`、`-1`）。
- `#define MAX_ITEMS 100` 加上一個 `int count` 記用了幾格。
- 元素上有 `valid`、`deleted` 旗標，或用特殊值（`age == -1`）表示「這格是空的」。

### 2.1 相關語言規則地圖

```text
C／C++98  T a[N]、new T[n]／delete[]；std::vector（push_back、reserve、erase）
C++11     std::array、emplace_back、shrink_to_fit、data()、初始化列表 {…}
C++17     std::size(arr)；class template argument deduction：std::vector v{1, 2, 3}
C++20     std::erase／std::erase_if、std::span（「一段連續元素」的視窗）、constexpr vector
C++23     std::ranges::to
```

---

## 3. 判斷與修正流程

入口：要一組同型別的東西

```text
一組東西 ->
    大小固定、編譯期就知道？-> std::array<T, N>                  ## 4.4
    其他 -> std::vector<T>                                        ## 4.3
        知道大概幾個？-> reserve(n)（不是 resize）                 ## 4.4
        T 沒有合理的預設值？-> 不要加假的預設建構子；用 push／emplace
            resize(n) 會要求預設建構子（重點關注）               ## 4.4
        存了元素的指標／參考／迭代器？
            之後還會 push？-> 會失效，改存索引，或先 reserve     ## 4.4
        要刪元素？-> erase／std::erase_if，不要做旗標
    要傳給函式「看」？-> const std::vector<T>& 或 std::span<const T>
```

---

## 4. 詳細分析

### 4.1 Problem：陣列逼出假的預設建構子（Listing 5.22）

> "A default constructor must exist if the entity is user written and stored in an array." — Ch5 §5.10 Mistake 35 / Problem

```cpp
// 原書 Listing 5.22（註解是筆者加的）
struct Person {
    std::string name;
    int age;
    Person(const std::string& n, int a) : name(n), age(a) {}
    // 只為了陣列存在；而且 age 沒有初始化（見筆者註記）
    Person() : name("", 0) {}
};
int main() {
    // 三個元素都先用預設建構子建好
    Person people[3];
    Person suzy("Susan", 25);
    people[0] = suzy;
    Person anna("Annette", 32);
    people[2] = anna;
    // people[1] 是一個「沒有人」的 Person
    std::cout << people[1].name << '\n';
    int count = 5;  // assume this is computed
    // 又是預設建構子；而且沒有 delete[]
    Person* others = new Person[count];
    return 0;
}
```

### 4.2 Analysis：沒有意義的元素，還是合法的元素

> "If four of the five elements were initialized meaningfully, the missing one would still be a “legitimate” Person element; however, it would contain illegitimate information, since no person is represented by its data." — Ch5 §5.10 Mistake 35 / Analysis

> 📝 **筆者註記**：
> - Listing 5.22 的預設建構子 `Person() : name("", 0) {}` 寫錯了。它不是「`name` 給空字串、`age` 給 0」，而是用 `std::string(const char*, size_t)` 這個建構子建出一個長度 0 的 `name`，**`age` 完全沒有初始化**。原意應該是 `Person() : name(""), age(0) {}`。本機印 `people[1].age` 每次都是不同的垃圾值（813533184、834834056、161651424），而 g++ 和 clang 用 `-Wall -Wextra` 都沒有警告（4.4）。這正好示範了原書的論點：硬加的預設建構子很容易做出「看起來合法、其實是垃圾」的物件。
> - `others` 從頭到尾沒有 `delete[]`。ASan 報 `Direct leak of 208 byte(s)`：5 個 `Person`（每個 40 bytes）加上 `new[]` 記錄元素個數的 8 bytes。

### 4.3 Solution：用 `std::vector`（Listing 5.23）

> "Estimating the number of elements needed and calling the reserve function is better." — Ch5 §5.10 Mistake 35 / Solution

```cpp
// 原書 Listing 5.23（註解是筆者加的）
struct Person {
    std::string name;
    int age;
    Person(const std::string& n, int a) : name(n), age(a) {}
    // 不需要預設建構子了
};
int main() {
    std::vector<Person> people;
    Person suzy("Susan", 25);
    people.push_back(suzy);
    Person anna("Annette", 32);
    people.push_back(anna);
    // 等於 people.back().name
    std::cout << people[people.size()-1].name << '\n';
    int count = 5;  // assume this is computed
    std::vector<Person> others;
    // 先配好 5 個的空間，size() 還是 0
    others.reserve(count);
    return 0;
}
```

> 📝 **筆者註記**：`people[people.size()-1]` 可以寫成 `people.back()`。`Person suzy(…); people.push_back(suzy);` 會多複製一次，可以直接 `people.emplace_back("Susan", 25);`。

### 4.4 實測

*(筆者補充)* `notes/ch05/code/m035-listing-5-22.cpp`（原書程式，另外加一行印 `people[1].age`）：

```text
$ g++ -std=c++20 -Wall -Wextra m035-listing-5-22.cpp -o x && ./x      # g++ 11.4
warning: unused variable ‘others’ [-Wunused-variable]
                                   # people[1].name 是空字串
people[1].age = 813533184          # clang：834834056；g++ -O2：161651424
$ g++ -std=c++20 -g -fsanitize=address m035-listing-5-22.cpp -o x && ./x
Direct leak of 208 byte(s) in 1 object(s) allocated from:
SUMMARY: AddressSanitizer: 208 byte(s) leaked in 1 allocation(s).
```

`m035-vector.cpp`：

```text
$ g++ -std=c++20 -Wall -Wextra m035-vector.cpp -o x && ./x            # 零警告
back().name = Annette, size = 2
erase_if 之後 size = 1
capacity：1 2 4 8 16 32 64 128
push_back 100 萬次，沒 reserve 換了 21 次記憶體；reserve 之後換了 0 次
std::array size = 3
a.at(3) → out_of_range
reserve(5)：size = 0, capacity = 5
```

1. **capacity 每次加倍**：libstdc++ 是 1、2、4、8…。100 萬個元素沒有 `reserve` 要配 21 次記憶體（含第一次，2²⁰ ≥ 100 萬），每次都搬全部元素；先 `reserve(1'000'000)`，`push_back` 過程中一次都不用搬。
2. **`resize` 要預設建構子**（`-DRESIZE`，對沒有預設建構子的 `Person` 呼叫 `others.resize(5)`）：`error: no matching function for call to ‘Person::Person()’`。`reserve` 不會。
3. **擴充後舊指標失效**（`-DDANGLE`，`int* p = &w[0]; w.push_back(4); *p`）：ASan 報 `heap-use-after-free`、`READ of size 4`。原書說的「the allocated memory has been shifted under its feet」，`vector` 一樣會發生，只是由 `vector` 負責搬，你要負責不留舊指標。
4. **`std::array`**：大小是型別的一部分，`a.size()` 永遠對；`a.at(3)` 越界會丟 `std::out_of_range`，C 陣列不會。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 預設建構子（default constructor） | 不用參數就能呼叫的建構子 |
| `std::vector` | 連續記憶體、大小可變的容器 |
| `std::array` | C++11，大小固定的陣列包裝，大小寫在型別裡 |
| `reserve`／`resize` | `reserve` 只配記憶體、不建元素；`resize` 真的建出 n 個元素 |
| capacity | `vector` 目前配好的格數，`size()` ≤ `capacity()` |
| 失效（invalidation） | 容器搬家後，舊的指標／參考／迭代器不能再用 |

---

## 6. 重點整理

**原書 Recommendations**
- 大部分情況用 `vector` 取代陣列。
- 仔細了解 `vector` 的空間和時間特性；多數情況下它表現很好、不會出問題。
- `vector` 有很多成員函式，研究一下它們能做什麼。

**筆者實務補充**
- 原書的 `Person() : name("", 0) {}` 讓 `age` 沒初始化，編譯器也沒警告：這正是「為陣列硬加預設建構子」的下場。
- 大小固定用 `std::array`；知道大概數量就 `reserve`，不要 `resize`（後者要預設建構子、而且真的建出元素）。
- `vector` 擴充會讓舊指標失效：先 `reserve`，或改存索引。俗話：裝東西用會自己長大的袋子，別用一個猜尺寸的盒子。

- **See also**：[Mistake 49](../ch07/m049-overusing-default-constructors.md)（濫用預設建構子，尤其是為了陣列）、[Mistake 15](../ch03/m015-failing-to-use-emplacement.md)（`emplace_back`）、[Mistake 38](../ch06/m038-dynamic-allocation-with-malloc-and-free.md)（`malloc`／`free`）。
- **所以呢**：第 5 章到這裡結束。下一章 [Mistake 36](../ch06/m036-input-and-output-using-scanf-and-printf.md) 開始第 6 章：在 C++ 裡繼續用 C 的 `scanf`／`printf`。
