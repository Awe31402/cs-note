# Mistake 17：沒有用結構化繫結（Not using structured binding）

> 原書：Ch3 §3.8（Part 1 Modern C++ ／ 第 3 章 Better modern C++: General programming）｜分類：可讀性、有效性｜最低標準：C++17

上一篇用 `std::tuple` 省掉了寫 `struct`，但取值變成 `std::get<0>(s)`、`std::get<1>(s)`，又醜又容易寫錯索引。C++17 的結構化繫結 `auto [name, age, gpa] = s;` 一次把每一欄拆成有名字的變數。要記得：它是照**位置**綁定，不是照名字；欄位順序被改了，變數名字就對不上了，而且編譯器不會發現。

---

## 1. 基本概念

> "Structured binding decomposes a tuple or other object with public data members into individual values. Some languages call this destructuring." — Ch3 §3.8 Mistake 17 / Solution

| 寫法 | 拆出來的是 | 用途 |
| --- | --- | --- |
| `auto [a, b] = x;` | `x` 的一份**副本**的各欄 | 只讀、或之後要改副本 |
| `auto& [a, b] = x;` | `x` 本身的各欄（改了會影響 `x`） | 要修改原物件 |
| `const auto& [a, b] = x;` | `x` 本身的各欄，唯讀 | 走訪容器最常用 |
| `for (const auto& [k, v] : m)` | `map` 每個元素的 key、value | 走訪 `map` |

能拆的東西有三類（*筆者補充*）：

1. **陣列**：`int arr[2]` → `auto [a, b] = arr;`
2. **tuple-like 型別**：`std::tuple`、`std::pair`、`std::array`，以及自己特化了 `std::tuple_size` 的類別。
3. **所有非靜態成員都是 public 的類別**（例如 aggregate `struct`）。

---

## 2. 錯誤長什麼樣（全景）

![結構化繫結是照「位置」綁，不是照「名字」](figs/m017-bind-by-position.png)

上半：tuple 的第 0、1、2 欄依序綁到 `name`、`age`、`gpa`。下半：有人把 `age` 和 `gpa` 的順序對調，`age` 就綁到 3.85、`gpa` 綁到 23。變數的型別跟著欄位走，沒有任何轉換，編譯器一句話都沒說。

**怎麼認出來**（原書的問題）：
- 一行裡出現好幾個 `std::get<0>(x)`、`std::get<1>(x)`。
- `it->first`、`it->second`、`p.first.second` 這種讀不出意思的名字。

**怎麼認出來**（筆者補充的陷阱）：
- 走訪容器時寫 `for (auto [k, v] : m)`：每圈複製一份元素（Mistake 6）。
- 拆 tuple 的程式碼和 tuple 的定義離得很遠，欄位順序改了沒人發現。

### 2.1 相關語言規則地圖

```text
C++11  std::tie(a, b) = t;：拆到既有變數
C++17  結構化繫結 auto [a, b] = x;                ---- 本篇主角
C++20  lambda 可以捕捉結構化繫結的名字；可以加 static／thread_local
C++26  用 _ 當不想要的欄位名字（佔位符）
```

---

## 3. 判斷與修正流程

入口：程式碼裡有 `std::get<N>` 或 `.first`／`.second`

```text
看到 get<N> 或 first/second ->
    改成 auto [有意義的名字…] = x;                                    ## 4.3
    要修改原物件？-> auto& [ … ]                                      ## 4.4
    走訪容器？-> for (const auto& [k, v] : m)，不要 auto（會複製）     ## 4.4
    tuple／struct 的欄位順序可能被別人改？（重點關注）                ## 4.4
        是 -> 欄位型別一樣或相近時特別危險；
              會到處用的資料改成有名字的 struct，用 s.age 取值
    類別有 private 成員？-> 不能拆，編譯錯誤                           ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：`std::get` 很難讀（Listing 3.16）

> "This code is awkward to write and read, which causes some concern about its usefulness. It is valuable because of its simplicity, but it makes ugly code." — Ch3 §3.8 Mistake 17 / Problem

```cpp
// 原書 Listing 3.16（註解是筆者加的）
using Student = std::tuple<std::string, int, double>;
int main() {
    Student s("Susan", 23, 3.85);
    // 0、1、2 各是什麼？要回頭查 Student 的定義
    std::cout << "student " << std::get<0>(s) << ", " << std::get<1>(s) <<
        " years old, carries a " << std::get<2>(s) << '\n';
    return 0;
}
```

### 4.2 Analysis：腦中的名字和索引對不上

> "This approach works well, but the disconnect between a field’s “name,” a concept in the developer’s mind, and the index is jarring." — Ch3 §3.8 Mistake 17 / Analysis

### 4.3 Solution：`auto [name, age, gpa] = s;`（Listing 3.17）

> "It may require more keystrokes than using the get template function, but the benefit of having a named variable makes up for the few extra keystrokes, if any." — Ch3 §3.8 Mistake 17 / Solution

```cpp
// 原書 Listing 3.17（註解是筆者加的）
using Student = std::tuple<std::string, int, double>;
int main() {
    Student s("Susan", 23, 3.85);
    // 一次拆成三個有名字的變數（這裡是副本）
    auto [name, age, gpa] = s;
    std::cout << "student " << name << ", " << age <<
        " years old, carries a " << gpa << '\n';
    return 0;
}
```

```text
$ g++ -std=c++20 -Wall -Wextra m017-binding.cpp -o x && ./x      # g++ 11.4，零警告
student Susan, 23 years old, carries a 3.85
age 的型別是 int？true
```

用 `-std=c++14` 編，GCC 會提醒這是 C++17 的功能：`warning: structured bindings only available with ‘-std=c++17’`。

### 4.4 實測：位置陷阱、副本與參考、能拆什麼

> "If the rearrangement is such that the types are convertible, the code in listing 3.17 works (no compiler or runtime errors), but the values will be incorrect." — Ch3 §3.8 Mistake 17 / Solution

**位置陷阱**：把 `Student` 改成 `std::tuple<std::string, double, int>`（`age`、`gpa` 對調），拆的那一行完全不用改：

```text
$ g++ -std=c++20 -Wall -Wextra -DSWAPPED m017-binding.cpp -o x && ./x | head -2
student Susan, 3.85 years old, carries a 23
age 的型別是 int？false
```

> 📝 **筆者註記**：原書說「型別可以互相轉換時」才會靜靜地出錯。實際上結構化繫結**不做任何轉換**，每個名字的型別直接就是那一欄的型別（上面 `age` 變成了 `double`）。所以不管型別能不能轉換，拆的那一行都會編譯成功；只有後面拿 `age` 去做某件只有 `int` 能做的事時才可能出錯。

**副本與參考** *(筆者補充)*：

```cpp
// notes/ch03/code/m017-binding.cpp（節錄）
auto [name, age, gpa] = s;          // 副本
auto& [rname, rage, rgpa] = s;      // 參考
rage = 24;
```

```text
改 rage 後：age(副本)=23 get<1>(s)=24
```

**能拆什麼** *(筆者補充)*：原書說物件要有 public 成員才能拆。tuple、`pair`、`std::array`、陣列不是靠 public 成員，而是靠 tuple-like 協定，也都能拆：

```text
Point 3,4  int[2] 5,6  array 7,8
Ann=30 Bob=40                                  ← for (const auto& [who, how_old] : ages)

$ g++ -std=c++20 -DPRIVATE m017-binding.cpp    # class Hidden { int secret; public: int pub; };
error: cannot decompose inaccessible member ‘Hidden::secret’ of ‘Hidden’

$ g++ -std=c++20 -DCOUNT m017-binding.cpp      # auto [n1, n2] = s;（s 有三欄）
error: only 2 names provided for structured binding
```

名字的**個數**不對會被擋，名字的**順序**錯了不會。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 結構化繫結（structured binding） | `auto [a, b] = x;`，把物件的各欄拆成有名字的變數，C++17 |
| 解構（destructuring） | 其他語言對同一概念的叫法（JavaScript、Python 的拆包） |
| tuple-like 協定 | 特化 `std::tuple_size`、`std::tuple_element` 並提供 `get<N>`，讓類別能被拆 |
| `std::tie` | C++11 的舊做法：拆到已經宣告好的變數 |
| 副本（copy）／參考（reference） | `auto [ … ]` 拆的是副本，`auto& [ … ]` 拆的是原物件 |

---

## 6. 重點整理

**原書 Recommendations**
- 用結構化繫結拆 POD 和簡單的結構或類別。
- 物件要有 public 資料成員才能用結構化繫結。

**筆者實務補充**
- 結構化繫結照**位置**綁、不做型別轉換：欄位順序被改了，拆的那一行照樣編譯成功，值就錯了。
- `auto [ … ]` 是副本；要改原物件用 `auto&`，走訪容器用 `const auto&`。
- tuple、`pair`、`std::array`、陣列也都能拆。俗話：名字是你取的，順序是別人定的，對不上就拿錯。

- **See also**：[Mistake 85](../ch11/m085-using-output-parameters.md)（用 `pair`／tuple 取代輸出參數）、[Mistake 16](m016-failing-to-use-tuples.md)（tuple）、[Mistake 6](../ch02/m006-overusing-index-based-loops.md)（range-for 的複製）。
- **所以呢**：第 3 章到這裡結束。下一章 [Mistake 18](../ch04/m018-not-using-variadic-templates.md) 開始第 4 章，先談可變參數樣板（variadic templates）。
