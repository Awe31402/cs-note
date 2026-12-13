# Mistake 4：自己寫簡單的特殊成員、或把不要的藏進 private（Writing simple or hiding unwanted supplied class members）

> 原書：Ch2 §2.4（Part 1 Modern C++ ／ 第 2 章 Better modern C++: Classes and types）｜分類：有效性、可讀性｜最低標準：C++11

編譯器會幫類別自動產生建構子、解構子、複製和賦值。舊寫法有兩個壞習慣：一是**自己手寫**編譯器本來就會寫的版本（`Container() {}`），二是想禁止某個操作時，**把它宣告在 private、不給實作**。前者多寫多錯，後者讀的人要懂這個暗號才看得懂。C++11 的 `= default` 和 `= delete` 把意圖直接寫在程式碼上。

---

## 1. 基本概念

> "What the developer does not supply, the compiler will automatically generate. Usually, this is helpful, and the provided versions do what is necessary; developers must write their versions when the automatically supplied methods are incorrect or insufficient." — Ch2 §2.4 Mistake 4 / Problem

| 寫法 | 意思 | 標準 |
| --- | --- | --- |
| 什麼都不寫 | 讓編譯器依規則決定要不要自動產生 | C++98 |
| `Container() {}` | 自己寫一個空的版本（舊習慣） | C++98 |
| `private:` 宣告、不實作 | 舊式禁止法：外面用是存取錯誤，類別自己用要到**連結時**才爆 | C++98 |
| `Container() = default;` | 明確要求編譯器產生預設行為的版本 | C++11 |
| `operator=(const Container&) = delete;` | 明確禁止，任何人用到都是編譯錯誤 | C++11 |

> "The =delete keyword states that the member is intentionally omitted; therefore, it cannot be used. The =default keyword states that the compiler should generate a member that behaves in a default manner as it understands the semantics." — Ch2 §2.4 Mistake 4 / Solution

---

## 2. 錯誤長什麼樣（全景）

![你宣告了左邊這個，編譯器會不會幫你產生上面那些](figs/m004-special-members.png)

這張表是本篇的地圖 *(筆者補充，依 C++11 起的標準規則整理)*。重點在**藍框那一列**：原書的 `Container` 自己寫了複製建構子，結果——
- 預設建構子**不產生**，所以 Listing 2.7 才得手寫 `Container() {}`；
- 移動建構子、移動賦值**也不產生**，這個 `Container` 從此只能被複製、不能被移動（原書沒提，見 4.4 實測）。

**怎麼認出來**：

| 特徵 | 例子 | 改成 |
| --- | --- | --- |
| 空的建構子／解構子 | `Container() {}`、`~Foo() {}` | `= default`，或乾脆不寫 |
| 成員逐一照抄的複製建構子 | `Container(const Container& o) : values(o.values) {}` | `= default` |
| private 裡只有宣告、沒有實作的成員 | `private: Foo& operator=(const Foo&);` | `public: … = delete;` |
| 繼承一個 `boost::noncopyable` 之類的基底 | `class Foo : noncopyable` | 自己寫兩行 `= delete` |

### 2.1 相關語言規則地圖

```text
C++98  隱式產生的 4 個特殊成員（預設建構／解構／複製建構／複製賦值）
C++98  private 不實作 = 禁止                 ---- 舊招（Mistake 62 講的就是它）
C++11  = default / = delete                 ---- 本篇主角
C++11  移動建構／移動賦值加入「自動產生」行列，但規則較嚴（見上圖）
C++11  「宣告了解構子或複製操作還自動產生複製」被標為 deprecated
```

---

## 3. 判斷與修正流程

入口：類別裡出現了建構子、解構子、複製或賦值運算子的宣告

```text
看到一個特殊成員函式 ->
    它的內容跟編譯器自動產生的一樣嗎？（空的、逐一照抄成員）
        一樣 -> 改成 = default，或整個刪掉                          ## 4.3
        不一樣 -> 留著（這時多半要一起想 big 5，見 Mistake 47）
    它在 private 裡、而且沒有實作？（重點關注）                      ## 4.1、4.2
        是 -> 改成 public 的 = delete                               ## 4.3
    寫了它之後，移動還在嗎？（查上面那張表）                         ## 4.4
        不在 -> 需要移動的話，把移動建構／移動賦值 = default 回來
```

---

## 4. 詳細分析

### 4.1 Problem：手寫預設建構子，把賦值藏起來（Listing 2.7）

> "Further, if certain members should not be provided, a simple approach is to make them private with no implementation." — Ch2 §2.4 Mistake 4 / Problem

原書的情境：`Container` 允許複製建構，但不准賦值。⚠ 原書 Listing 2.7：

```cpp
class Container {
private:
    std::vector<int> values;
    // 藏起來：外面的人不能賦值
    Container& operator=(const Container& o);
public:
    // 因為下面寫了複製建構子，編譯器不再自動產生預設建構子，只好手寫
    Container() {}
    // ⚠ 原書漏了冒號，應為 Container(const Container& o) : values(o.values) {}
    Container(const Container& o) values(o.values) {}
    void add(int n) { values.push_back(n); }
};
```

> 📝 **筆者註記（原書勘誤）**：Listing 2.7 的複製建構子少了成員初始化列的冒號，原樣編譯會失敗：
> ```text
> $ g++ -std=c++20 m004-listing-2-7.cpp      # g++ 11.4
> m004-listing-2-7.cpp:9:33: error: expected ‘;’ at end of member declaration
> ```

### 4.2 Analysis：能動，但要懂暗號才看得懂

> "Constructors and assignment operators are typically public members, so hiding them in the private section feels awkward. Further, this approach does not communicate well what is intended for the default constructor or the assignment operator—one must be familiar with the pattern to understand it." — Ch2 §2.4 Mistake 4 / Analysis

「private 不實作」除了難懂，還有一個實際的缺點 *(筆者補充)*：它只擋得住**外面**的人。類別自己的成員函式可以存取 private，所以如果類別內部不小心用到了，編譯會過，要到**連結**時才報錯，而且錯誤訊息很難看懂：

```cpp
// notes/ch02/code/m004-errors.cpp（節錄）
class OldStyle {
    OldStyle& operator=(const OldStyle&);   // 只宣告，不實作
public:
    // 類別自己可以存取 private，所以這行編譯得過
    void self_assign(const OldStyle& o) { *this = o; }
};
```

```text
$ g++ -std=c++20 m004-errors.cpp      # g++ 11.4：類別內部用到
m004-errors.cpp:(.text._ZN8OldStyle11self_assignERKS_[…]+0x23): undefined reference to `OldStyle::operator=(OldStyle const&)'
collect2: error: ld returned 1 exit status

$ g++ -std=c++20 -DOUTSIDE m004-errors.cpp      # 在 main 裡賦值
error: ‘OldStyle& OldStyle::operator=(const OldStyle&)’ is private within this context
error: use of deleted function ‘NewStyle& NewStyle::operator=(const NewStyle&)’
```

`= delete` 的版本不管誰用、在哪裡用，都是**編譯期**錯誤，而且訊息直接說 "use of deleted function"。

### 4.3 Solution：`= default` 和 `= delete`（Listing 2.8）

> "The value of this usage is that the class can change its implementation without affecting any client code, assuming the changes are clear to the compiler. The best reason is that the developer communicates the intent of these members." — Ch2 §2.4 Mistake 4 / Solution

```cpp
// 原書 Listing 2.8（註解是筆者加的）
class Container {
private:
    std::vector<int> values;
public:
    // 讓編譯器寫：以後加了新成員也不用回來改
    Container() = default;
    Container(const Container& o) : values(o.values) {}
    // 明確禁止：放在 public，一眼看得到
    Container& operator=(const Container& o) = delete;
    void add(int n) { values.push_back(n); }
};
```

原書保留了手寫的複製建構子。它的內容就是「逐一複製成員」，跟編譯器產生的一樣，其實也可以寫成 `Container(const Container&) = default;`，同樣符合原書的 Recommendation 2。

### 4.4 實測：寫了複製建構子，移動就不見了

> "If the copy constructor, move constructor, or destructor is written, none of these will be automatically generated." — Ch2 §2.4 Mistake 4 / Problem

> 📝 **筆者註記**：原書這句話簡化過頭了。實際規則見第 2 節的表：寫了複製建構子或解構子，**複製仍會自動產生**（只是 deprecated），**不產生的是移動**；寫了移動建構子，複製才會變成「刪除」。

用 type traits 實測四種寫法（`notes/ch02/code/m004-default-delete.cpp`）：

```cpp
// 筆者建議版：複製也交給編譯器，並把移動明確 default 回來
class Better {
    std::vector<int> values;
public:
    Better() = default;
    Better(const Better&) = default;
    Better(Better&&) noexcept = default;
    Better& operator=(const Better&) = delete;
    Better& operator=(Better&&) noexcept = default;
};
```

```text
$ g++ -std=c++20 -Wall -Wextra m004-default-delete.cpp -o x && ./x      # g++ 11.4（1＝可以，0＝不行）
OldStyle  預設建構:1  複製建構:1  複製賦值:0  移動建構(nothrow):0  移動賦值:0
NewStyle  預設建構:1  複製建構:1  複製賦值:0  移動建構(nothrow):0  移動賦值:0
Better    預設建構:1  複製建構:1  複製賦值:0  移動建構(nothrow):1  移動賦值:1
Nothing   預設建構:1  複製建構:1  複製賦值:1  移動建構(nothrow):1  移動賦值:1
```

- `OldStyle`（Listing 2.7）和 `NewStyle`（Listing 2.8）一樣：**沒有真正的移動建構子**。`std::move` 它會退回去複製整個 `vector`，而且因為複製可能丟例外，`vector<Container>` 擴容時也只能複製（見 Mistake 1 的 4.5）。
- 移動賦值也是 0：沒有移動賦值，就退回去找複製賦值，而複製賦值被 delete 了。
- `Better` 把移動 `= default` 回來，才同時做到「可複製建構、不可賦值、可移動」。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 特殊成員函式（special member functions） | 預設建構、解構、複製建構、複製賦值、移動建構、移動賦值這 6 個 |
| 隱式宣告（implicitly declared） | 你沒寫，編譯器依規則自動加上去的成員 |
| `= default` | 明確要求編譯器產生預設行為的版本 |
| `= delete` | 明確刪除，任何呼叫都是編譯錯誤 |
| deprecated（淘汰） | 標準還允許，但宣告未來可能移除，不要依賴 |
| type traits | `<type_traits>` 裡在編譯期查詢型別性質的工具，例如 `std::is_copy_assignable_v<T>` |

---

## 6. 重點整理

**原書 Recommendations**
- 用 `= delete` 拿掉不要的成員，讓它不能被使用。
- 用 `= default` 讓編譯器產生成員，省時間也少一個出錯的地方。

**筆者實務補充**
- 「private 不實作」只擋外人，類別自己誤用要到連結時才爆；`= delete` 在哪裡用都是編譯錯誤。
- **寫了任何一個複製操作或解構子，移動就不會自動產生**，需要的話要自己 `= default` 回來。俗話：動了一個，就要檢查其他五個。
- 最好的情況是一個都不寫（rule of zero），讓成員自己（`vector`、`unique_ptr`）管好複製和移動。

- **See also**：[Mistake 62](../ch09/m062-allowing-duplication-of-unique-objects.md)（舊式隱藏成員的做法）、[Mistake 1](m001-failing-to-use-move-semantics.md)（移動語意）、[Mistake 47](../ch07/m047-failing-to-code-the-big-3.md)（big 3）。
- **所以呢**：`= default` 讓編譯器幫你寫建構子；下一篇 [Mistake 5](m005-not-using-in-class-initializers.md) 更進一步，讓成員的初始值直接寫在宣告旁邊。
