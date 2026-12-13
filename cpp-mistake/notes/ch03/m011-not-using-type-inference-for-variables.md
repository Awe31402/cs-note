# Mistake 11：變數沒有用型別推導（Not using type inference for variables）

> 原書：Ch3 §3.2（Part 1 Modern C++ ／ 第 3 章 Better modern C++: General programming）｜分類：有效性（多半也增進可讀性）｜最低標準：C++11

`std::vector<int>::iterator it = std::find(…)` 這種宣告，要寫的人同時記得容器、元素、迭代器三種型別，而這些都跟要解的問題無關。編譯器其實早就知道右邊的型別了，`auto` 讓它直接填進來。但 `auto` 也有兩個常見陷阱：它會**丟掉參考**（變成複製），以及推導出**無號**型別後倒數迴圈停不下來。

---

## 1. 基本概念

> "Since the compiler ultimately knows whether a data type is correct, it can use that knowledge to determine the ideal type and insert it into the code." — Ch3 §3.2 Mistake 11 / Solution

`auto` 推導的規則跟樣板參數推導一樣：**頂層的 `const` 和參考會被丟掉**。要保留就自己加上去 *(筆者補充，見 4.4 實測)*：

| 宣告 | 右邊是 `const std::string&` 時推導成 | 會複製嗎？ |
| --- | --- | --- |
| `auto x = …` | `std::string` | **會** |
| `auto& x = …` | `const std::string&` | 不會 |
| `const auto& x = …` | `const std::string&` | 不會（右邊是暫時物件也能接） |
| `auto&& x = …` | `const std::string&`（右邊是右值時變 `std::string&&`） | 不會 |

| 宣告 | 推導成 | 說明 |
| --- | --- | --- |
| `auto i = 0;` | `int` | 字面值 `0` 就是 `int` |
| `auto n = v.size();` | `std::size_t`（無號） | 減到 0 再減會繞回最大值 |
| `auto it = v.begin();` | `std::vector<int>::iterator` | 本篇想省掉的長型別 |

---

## 2. 錯誤長什麼樣（全景）

![size_t 減到 0 之後不會變 -1](figs/m011-unsigned-wrap.png)

原書在本篇同時講了「該用 `auto`」和「`auto` 的陷阱」。圖是陷阱中最危險的一個（原書 Listing 3.5）：`values.size() - 1` 是 `size_t`，`auto` 忠實地推導成無號型別；`i >= 0` 對無號整數永遠成立，`i` 從 0 再減 1 就變成 2⁶⁴−1，迴圈停不下來，最後越界當機。

**怎麼認出來**：

| 特徵 | 例子 | 問題 |
| --- | --- | --- |
| 一長串的迭代器、巢狀樣板型別 | `std::map<std::string, std::vector<int>>::const_iterator it = …` | 該用 `auto` |
| `auto` 接一個回傳參考的 getter | `auto name = student->getName();` | 每次都複製一份 |
| `auto` 接 `size()`，再拿來倒數或相減 | `for (auto i = v.size() - 1; i >= 0; --i)` | 無號繞回 |
| range-for 用 `auto` 走訪類別元素 | `for (auto student : students)` | 每圈複製（Mistake 6） |

### 2.1 相關語言規則地圖

```text
C++11  auto 變數、decltype          ---- 本篇主角
C++14  函式回傳型別可用 auto、decltype(auto)、泛型 lambda 參數 auto
C++17  結構化繫結 auto [a, b]       ---- Mistake 17
C++17  auto x{1} 推導成 int（C++11/14 是 initializer_list）
C++20  縮寫函式樣板 void f(auto x)、std::ssize()（有號的 size）
```

---

## 3. 判斷與修正流程

入口：寫一個變數宣告

```text
宣告變數 ->
    型別很長、或寫出來對理解問題沒幫助？
        是 -> 用 auto                                                ## 4.3
        否，型別本身就是重點（例如要確定是 int64_t）-> 寫出型別       ## 4.3
    右邊回傳的是參考、或物件很大？（重點關注）
        是 -> auto& / const auto&，不然會複製                         ## 4.4
    右邊是 size() 之類的無號值，之後要倒數或相減？
        是 -> 不要 i >= 0；改成 for (auto i = n; i > 0; --i) 用 i-1，
              或用 rbegin()/rend()、std::ssize()（C++20）              ## 4.4
    開了 -Wextra 嗎？-> 它會抓 i >= 0 永遠成立（-Wtype-limits）       ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：手寫型別（Listing 3.3）

> "Old habits die hard. The code in the following listing shows a very typical approach to an indexed loop and a selection statement that tests the results of a search." — Ch3 §3.2 Mistake 11 / Problem

```cpp
// 原書 Listing 3.3（節錄，註解是筆者加的）
// int：看起來很自然，但索引不會是負數
for (int i = 0; i < 10; ++i)
    values.push_back(i*2);
int key = 4;
// 型別是對的，但要知道容器、元素、迭代器三種型別才寫得出來
std::vector<int>::iterator it =
    std::find(values.begin(), values.end())
```

> 📝 **筆者註記（原書勘誤）**：Listing 3.3 的 `std::find` 少了第三個參數 `key`，行尾也少了分號，原樣編不過。對照 Listing 3.1，應為 `std::find(values.begin(), values.end(), key);`。

### 4.2 Analysis：型別資訊是負擔，不是解答

> "The variable used to test the result of the find algorithm requires us to understand both the container, its element, and its iterator types—three pieces of knowledge to keep track of. Worse, these facts have nothing to do with the problem being solved; they are overhead." — Ch3 §3.2 Mistake 11 / Analysis

原書也指出另一個「技術上錯」的地方：索引用 `int`，但索引不會是負的，嚴格來說應該用 `size_t`。

### 4.3 Solution：用 `auto`（Listing 3.4）

> "Using the auto keyword capitalizes on the compiler’s ability to deduce the correct data type and, better, lets it add that information to the code." — Ch3 §3.2 Mistake 11 / Solution

```cpp
// 原書 Listing 3.4（節錄，註解是筆者加的）
// 原書註解說「編譯器總會選對型別」，但 auto i = 0 推導出來是 int（見下方註記）
for (auto i = 0; i < 10; ++i)
    values.push_back(i*2);
int key = 4;
// 迭代器型別交給編譯器
if (auto it = std::find(values.begin(),
        values.end(), key); it != values.end())
    std::cout << key << " was found\n";
```

迭代器那一行是 `auto` 的典型好用處：型別又長又跟問題無關。

> 📝 **筆者註記**：Listing 3.4 的 ❶ 說 "The compiler always chooses the correct data type for the loop control variable"，但原書正文自己也承認 `auto i = 0` 會推導成 `int`（4.4 實測確認）。`auto` 推導的是**右邊運算式的型別**，不是「這個變數最適合的型別」。

原書最後一條 Recommendation 說得好：真的需要知道確切型別時，就把它寫出來。

### 4.4 實測：`auto` 的兩個陷阱

> "Remember that size_t, the deduced type for the loop control variable, is unsigned. Is there any unsigned value that is not equal to or greater than zero? No." — Ch3 §3.2 Mistake 11 / Solution

**陷阱一：倒數迴圈**（原書 Listing 3.5，`notes/ch03/code/m011-listing-3-5.cpp`）：

```cpp
// ⚠ 錯誤示範
for (auto i = values.size() - 1; i >= 0; --i)
    std::cout << values[i] << '\n';
```

```text
$ g++ -std=c++20 -Wall -Wextra m011-listing-3-5.cpp -o l35 && ./l35 > out.txt     # g++ 11.4
m011-listing-3-5.cpp:4:37: warning: comparison of unsigned expression in ‘>= 0’ is always true [-Wtype-limits]
Segmentation fault (core dumped)          ← exit 139；out.txt 有 18367 行，只有前 10 行是真的元素
```

好消息是 `-Wextra` 會直接警告。原書建議改用 `int`；筆者建議保留無號型別，改成「從 `size()` 倒數到 1，索引用 `i - 1`」，或用反向迭代器：

```cpp
// notes/ch03/code/m011-auto.cpp（節錄）
for (auto i = values.size(); i > 0; --i)
    std::cout << values[i - 1] << ' ';
```

```text
18 16 14 12 10 8 6 4 2 0
```

> 📝 **筆者註記**：原書說這個問題 "No standard will change this, due to the stability and backward compatibility of the application binary interface (ABI)"。無號整數的繞回是語言規則，跟 ABI 無關；C++20 另外提供了回傳有號值的 `std::ssize()`，可以避開這個陷阱。

> "The name variable is a copy of the student’s name, but a reference would be better." — Ch3 §3.2 Mistake 11 / Solution

**陷阱二：`auto` 丟掉參考**：

```cpp
// notes/ch03/code/m011-auto.cpp（節錄）
struct Student {
    std::string name;
    const std::string& getName() const { return name; }
};
Student s{"Samuel"};
// std::string：複製一份
auto name1 = s.getName();
// const std::string&：不複製，是 s.name 的別名
auto& name2 = s.getName();
s.name = "Sam";
```

```text
$ g++ -std=c++20 -Wall -Wextra m011-auto.cpp -o x && ./x      # g++ 11.4
auto i0 = 0 是 int？true
auto sz = size() 是 size_t？true
name1=Samuel（副本，沒跟著變） name2=Sam（參考，跟著變）
decltype(name1) 是 std::string？true
decltype(name2) 是 const std::string&？true
```

`auto name1` 確實是一份副本（`s.name` 改了它沒變）。另外注意：`auto&` 只有在 getter **回傳參考**時才能用；如果 `getName()` 是回傳值（`std::string getName()`），`auto& a = s.getName();` 會編譯錯誤 `cannot bind non-const lvalue reference … to an rvalue`，這時要寫 `const auto&` 或乾脆接副本。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 型別推導（type inference / deduction） | 編譯器從初始值決定變數型別 |
| `auto` | 讓編譯器推導變數型別的關鍵字（C++11 起的意思） |
| `decltype(x)` | 取得 `x` 的宣告型別，常用來檢查 `auto` 推導出什麼 |
| `size_t` | 標準函式庫表示大小的無號整數型別 |
| 無號繞回（unsigned wraparound） | 無號整數 0 減 1 變成最大值，這是有定義的行為 |
| `-Wtype-limits` | `-Wextra` 內含的警告，抓「因型別範圍而永遠成立的比較」 |
| `std::ssize()` | C++20，回傳有號的容器大小 |

---

## 6. 重點整理

**原書 Recommendations**
- 大部分變數宣告都可以用 `auto`。
- 樣板程式碼特別受益於 `auto`。
- 型別比指標大時，`auto` 搭配參考使用，避免複製。
- 開發者很少需要知道確切型別；真的需要時，就把型別寫出來。

**筆者實務補充**
- `auto` 推導的是右邊運算式的型別：`auto i = 0` 是 `int`，`auto n = v.size()` 是無號的 `size_t`。
- 無號值倒數不要寫 `i >= 0`；開 `-Wextra` 會被 `-Wtype-limits` 抓到。俗話：`auto` 是照抄，不是幫你想。

- **See also**：[Mistake 10](m010-failing-to-use-if-with-initialization.md)（把測試用的變數限制在 `if` 裡）、[Mistake 6](../ch02/m006-overusing-index-based-loops.md)（range-for 的複製）、[Mistake 17](m017-not-using-structured-binding.md)（`auto [a, b]`）。
- **所以呢**：`auto` 讓型別少寫；下一篇 [Mistake 12](m012-using-typedef.md) 處理真的需要幫型別取名字的時候：用 `using` 取代 `typedef`。
