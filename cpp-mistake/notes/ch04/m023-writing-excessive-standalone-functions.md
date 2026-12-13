# Mistake 23：寫太多獨立的小函式（Writing excessive standalone functions）

> 原書：Ch4 §4.6（Part 1 Modern C++ ／ 第 4 章 Better modern C++: Additional topics）｜分類：可讀性、有效性（有一小段學習曲線）｜最低標準：C++11（泛型 lambda 要 C++14，ranges 投影要 C++20）

排序學生要依名字、年齡、GPA 三種順序，於是寫了 `by_name`、`by_age`、`by_gpa` 三個函式，各只在一個地方用一次，定義卻埋在幾千行程式碼的某處。讀到 `std::sort(s.begin(), s.end(), by_age)` 時，得跳去找 `by_age` 才知道是「小到大」還是「大到小」。lambda 讓這種一次性的小函式**直接寫在用到的地方**。C++20 的 ranges 還能更短：`std::ranges::sort(s, {}, &Student::getGpa)`，連比較函式都不用寫。

---

## 1. 基本概念

> "A functor is a structure (or class) that implements operator()." — Ch4 §4.6 Mistake 23 / Analysis

| 名詞 | 寫法 | 說明 |
| --- | --- | --- |
| 函式物件（functor／function object） | `struct Maximum { T operator()(…); };` | 有 `operator()` 的物件，可以像函式一樣呼叫 |
| lambda 運算式 | `[捕捉](參數) { 本體 }` | 編譯器自動產生一個 functor 類別（closure type）並建立一個物件 |
| 捕捉（capture） | `[threshold]`、`[&count]`、`[=]`、`[&]` | 把外面的變數放進 lambda 物件裡（複製或參考） |
| 泛型 lambda（C++14） | `[](auto a, auto b) { … }` | 參數用 `auto`，等於一個樣板 `operator()` |
| 投影（projection，C++20） | `std::ranges::sort(v, {}, &S::getAge)` | 比較前先把元素「投影」成某個欄位 |

---

## 2. 錯誤長什麼樣（全景）

![把「怎麼比」交給 std::sort 的四種寫法](figs/m023-comparators.png)

四種寫法做的事一樣，差在「比較規則寫在哪裡」。獨立函式離呼叫點最遠；lambda 就在呼叫點；ranges 投影連比較都省了，只說「用哪個欄位比」。最後一列是筆者的實測：傳 lambda 給 `std::sort` 比傳函式快約 20%，因為每個 lambda 都有獨一無二的型別，編譯器能把比較直接 inline；函式傳進去會變成函式指標。

**怎麼認出來**：
- 一堆 `bool by_xxx(const T&, const T&)` 或 `is_xxx(const T&)`，每個只被一個 `sort`／`find_if`／`count_if` 用到。
- 為了一個演算法寫了一個 `struct XxxComparator { bool operator()(…) const; };`。

### 2.1 相關語言規則地圖

```text
C++98  函式指標、functor（std::less、std::greater）
C++11  lambda、std::function                                  ---- 本篇主角
C++14  泛型 lambda [](auto a, auto b)、捕捉時初始化 [x = std::move(y)]
C++17  constexpr lambda
C++20  ranges 演算法＋投影、樣板 lambda []<typename T>(T x)、std::ranges::less／greater
```

---

## 3. 判斷與修正流程

入口：一個小函式只用來傳給演算法

```text
小函式只傳給演算法 ->
    只用一次？
        是 -> 改成 lambda，寫在呼叫點                                  ## 4.3
    比較只是「依某個欄位排序」？（重點關注）
        是 -> C++20 std::ranges::sort(v, {}, &T::欄位或 getter)          ## 4.4
              大到小：std::ranges::sort(v, std::ranges::greater{}, &T::欄位)
    同一個 lambda 要用好幾次？
        是 -> auto f = [](…){…}; 存成變數再傳（原書 Listing 4.15 的 GPA）
    在找最大、最小、加總？
        是 -> 不用自己寫：std::ranges::max、max_element、accumulate     ## 4.4
    getter 回傳 std::string 副本？-> 比較時每次都複製，改回傳 const&    ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：三個只用一次的函式（Listing 4.13）

> "These new functions must be placed somewhere, so they are defined in a file among many other codes, and elsewhere, these functions are invoked to perform their behavior." — Ch4 §4.6 Mistake 23 / Problem

```cpp
// 原書 Listing 4.13（節錄，註解是筆者加的）
class Student {
    // ...
    // 回傳 std::string 副本：每次比較都複製兩個字串
    std::string getName() const { return name; }
    int getAge() const { return age; }
    double getGpa() const { return gpa; }
};
// assume lots of code
// 三個只用一次的函式，埋在程式碼某處
bool by_name(const Student& s1, const Student& s2)
   { return s1.getName() < s2.getName(); }
bool by_age(const Student& s1, const Student& s2)
   { return s1.getAge() < s2.getAge(); }
bool by_gpa(const Student& s1, const Student& s2)
   { return s1.getGpa() < s2.getGpa(); }
// assume even more code
int main() {
    // ...
    // 看不到 by_name 怎麼比，要跳去找定義
    std::sort(s.begin(), s.end(), by_name);
    output_by_student_name(s);
    // ...
}
```

### 4.2 Analysis：定義和呼叫離太遠；functor 太重

> "Because the definition and call sites are far removed from each other, the developer must remember its implementation details to understand the site’s expected behavior fully." — Ch4 §4.6 Mistake 23 / Analysis

原書用 Listing 4.14 比較 functor 和 lambda：

```cpp
// 原書 Listing 4.14（註解是筆者加的）
template <typename T>
struct Maximum {
    T operator()(const std::vector<T>& vals) {
        // ⚠ 空 vector 時 vals[0] 是未定義行為
        T max = vals[0];
        for (const auto& v : vals)
            if (v > max)
                max = v;
        return max;
    }
};
int main() {
    // ⚠ 2 -1 少了逗號：變成一個元素 1
    std::vector<int> v {3, 9, 6, 2 -1, 0, 8};
    Maximum<int> f;
    std::cout << f(v) << '\n';
    // team lead 的版本：accumulate + 泛型 lambda
    auto max = std::accumulate(v.begin(), v.end(), v[0],
        [](auto a, auto b){return std::max(a, b); });
    std::cout << max << '\n';
    return 0;
}
```

> 📝 **筆者註記（原書勘誤）**：`{3, 9, 6, 2 -1, 0, 8}` 跟 Mistake 21 一樣少了逗號，`2 -1` 變成一個元素 `1`，`v` 只有 6 個元素（4.4 實測）。這裡不影響最大值 9，但顯然不是原意。另外，原書自己在 Recommendations 也提到：找最大值根本不用自己寫，`std::max_element` 或 C++20 的 `std::ranges::max(v)` 一行就好。

### 4.3 Solution：lambda 寫在呼叫點（Listing 4.15）

> "The team lead demonstrates one of the strengths of lambdas, which is its ability to define a behavior exactly where it is needed." — Ch4 §4.6 Mistake 23 / Solution

```cpp
// 原書 Listing 4.15（節錄，註解是筆者加的）
// 比較規則就寫在 sort 旁邊
std::sort(s.begin(), s.end(),
    [](const Student& s1, const Student& s2){
        return s1.getName() < s2.getName(); });
output_by_student_name(s);
// ...
// 要重複用：先存成變數
auto f = [](const Student& s1, const Student& s2) {
    return s1.getGpa() < s2.getGpa(); };
// ranges 版：直接傳容器
std::ranges::sort(s, f);
```

原書的取捨也很合理：只用一次就寫在呼叫點；用好幾次就存成變數，雖然失去「就地定義」的好處。

### 4.4 實測：投影、字串副本、速度

*(筆者補充)* `notes/ch04/code/m023-lambda.cpp`：

```cpp
// ranges + 投影：不用寫比較函式，只說「用哪個欄位比」
std::ranges::sort(s, {}, &Student::getGpa);
// 大到小、用回傳 const& 的 getter
std::ranges::sort(s, std::ranges::greater{}, &Student::nameRef);
```

```text
$ g++ -std=c++20 -Wall -Wextra m023-lambda.cpp -o x && ./x      # g++ 11.4，零警告
by_name 函式  ：Annette James Susan Wilson
  getName() 複製字串 8 次
lambda 年齡大到小：Wilson Annette James Susan
ranges 投影 GPA：James Annette Wilson Susan
投影 名字 Z→A ：Wilson Susan James Annette
原書 v 有 6 個元素（第 4 個是 1）
functor 最大值=9  accumulate+lambda=9  max_element=9  ranges::max=9
sizeof(有捕捉一個 int 的 lambda)=4  sizeof(沒捕捉)=1  count_if(>5)=3
```

1. **投影**：`std::ranges::sort(s, {}, &Student::getGpa)` 的 `{}` 是預設比較（`std::ranges::less`），第三個參數告訴它「拿每個元素的 `getGpa()` 來比」。原書 Listing 4.15 用了 `ranges::sort`，卻沒用投影，還是寫了完整的比較 lambda。
2. **getter 回傳副本**：排 4 個學生，`getName()` 就複製了 8 次字串（每次比較 2 次）。元素多、字串長時代價不小；getter 改回傳 `const std::string&`。
3. **lambda 就是物件**：沒捕捉的 lambda 是 1 byte 的空物件；捕捉一個 `int` 就是 4 bytes，捕捉的值存在物件裡。
4. **速度**（`m023-sort-bench.cpp`，`-O2`、5,000,000 個 `int`）：

```text
函式名=360ms lambda=273ms 執行期函式指標=354ms
函式名=347ms lambda=274ms 執行期函式指標=352ms
```

傳函式名進 `std::sort` 時，樣板參數是 `bool(*)(int, int)`，比較是透過指標呼叫；lambda 的型別獨一無二，`std::sort` 為它產生專屬版本，比較直接 inline。所以 lambda 不只好讀，通常也比較快。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 函式物件（functor） | 定義了 `operator()` 的類別的物件 |
| lambda | 就地定義的匿名函式物件 |
| closure type | 編譯器為每個 lambda 產生的獨一無二的類別 |
| 捕捉（capture） | lambda 把外部變數存進自己（`[x]` 複製、`[&x]` 參考） |
| 泛型 lambda | 參數用 `auto` 的 lambda，C++14 |
| 投影（projection） | ranges 演算法的參數：比較或判斷前先把元素轉成某個值 |
| inline | 編譯器把函式本體直接放進呼叫處，省掉呼叫成本 |

---

## 6. 重點整理

**原書 Recommendations**
- 簡單、不常呼叫的函式用 lambda：寫在用到的地方，讀的人不用記一堆名字。現有程式碼裡的簡單函式也可以考慮換成 lambda。
- 標準函式庫有很多現成的函式可以取代自己寫的（例如 `std::max_element`、`std::less`、`std::sort`）。
- 考慮用 ranges API：只要傳容器和函式，不用寫 begin／end。

**筆者實務補充**
- 「依某個欄位排序」用 ranges 投影：`std::ranges::sort(v, {}, &T::getX)`，連 lambda 都不用寫。
- 傳 lambda 給 `std::sort` 比傳函式快約 20%（實測），因為能 inline。
- 原書 Listing 4.14 的 `2 -1` 又少了逗號；比較用的 getter 回傳 `const&`，不然每次比較都複製字串。俗話：說明寫在東西旁邊，不要貼在另一個房間的牆上。

- **See also**：[Mistake 13](../ch03/m013-writing-common-algorithms.md)（標準演算法）、[Mistake 21](m021-not-using-ranges-with-containers.md)（ranges 管線）。原書本節沒有列 See also。
- **所以呢**：下一篇 [Mistake 24](m024-using-awkward-constants.md) 談常數：`#define`、`const`、`constexpr` 該怎麼選。
