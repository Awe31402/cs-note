# Mistake 3：衍生類別改寫虛擬函式時沒寫 `override`（Not using override on derived virtual functions）

> 原書：Ch2 §2.3（Part 1 Modern C++ ／ 第 2 章 Better modern C++: Classes and types）｜分類：有效性、可讀性｜最低標準：C++11

衍生類別想改寫（override）基底的虛擬函式，只要名字打錯一個字、或少寫一個 `const`，編譯器就會把它當成一個**全新的普通函式**，安安靜靜編譯通過。程式跑起來呼叫的還是基底版本，bug 要等客戶抱怨才發現。`override` 讓編譯器幫你檢查「我真的有改寫到東西」。

---

## 1. 基本概念

> "Misnamed derived class virtual functions are not syntactically wrong—at least not for the reason of the misnaming! The compiler merely sees and compiles a new method like any other nonvirtual method added to the class." — Ch2 §2.3 Mistake 3 / Analysis

- **改寫（override）**：衍生類別定義一個跟基底虛擬函式**名字、參數、`const`／參考修飾都一樣**的函式，透過基底指標呼叫時會跑衍生版本。
- **隱藏（hide）**：名字一樣但簽章不同，衍生版本只是把基底版本「蓋住」，不會進 vtable。
- **`override`**（C++11）：寫在函式參數列後面，意思是「這個函式**一定**要改寫到某個基底的虛擬函式」，沒改寫到就是編譯錯誤。
- **`final`**（C++11）：同一個位置，意思是「到我為止，後面的類別不准再改寫」。

> "A tangential point: override is technically a contextual keyword, not a regular one. It is a keyword only in specific contexts (e.g., following a method’s parameter list)." — Ch2 §2.3 Mistake 3 / Solution

讓「改寫」悄悄失敗的四種差異 *(筆者補充；第 2、3 列在 4.4 實測過)*：

| 基底 | 衍生 | 差在哪 | 結果 |
| --- | --- | --- | --- |
| `virtual double area() const` | `double aria() const` | 名字打錯（原書例子） | 新函式，基底版本照跑 |
| `virtual void draw() const` | `void draw()` | 少了 `const` | 隱藏，不是改寫 |
| `virtual void scale(double)` | `void scale(float)` | 參數型別不同 | 隱藏，不是改寫 |
| `virtual void f() &` | `void f() &&` | 參考修飾不同 | 隱藏，不是改寫 |

---

## 2. 錯誤長什麼樣（全景）

![打錯字的 aria() 不會進 vtable](figs/m003-vtable-typo.png)

虛擬函式靠 **vtable**（虛擬函式表）運作：每個類別有一張表，表上每一格指向「這個類別用的版本」。`Circle` 的 `area()` 名字對，所以表上那格換成 `&Circle::area`。`Square` 寫的是 `aria()`，表上 `area` 那格**沒人換**，還是指著 `Shape::area`，於是回傳 0。

**怎麼認出來**：
- 衍生類別裡有「看起來像改寫」的函式，但後面沒有 `override`。
- 衍生類別在函式前面重複寫 `virtual`（原書說這算是一種文件，但它**不會**幫你檢查）。
- 執行結果「跑到基底版本」：例如本例 `Square` 面積印出 0。

這是**維護期／執行期**的問題：編譯器預設不警告，`-Wall -Wextra` 對原書 Listing 2.5 一聲不吭。

### 2.1 相關語言規則地圖

```text
C++98  virtual / 改寫規則            ---- 簽章完全一樣才算改寫，否則是新函式或隱藏
C++11  override（contextual keyword） ---- 本篇主角：要求一定改寫到
C++11  final                          ---- 禁止再被改寫或繼承
GCC    -Wsuggest-override             ---- 有改寫卻沒寫 override 時警告（4.4）
GCC/Clang -Woverloaded-virtual        ---- 同名但簽章不同、把基底版本蓋住時警告（4.4）
```

---

## 3. 判斷與修正流程

入口：code review 看到衍生類別裡跟基底同名（或很像）的成員函式

```text
衍生類別裡有一個函式 ->
    它是想改寫基底的虛擬函式嗎？
        不是 -> 名字最好跟基底的虛擬函式差遠一點，免得誤會
        是 -> 後面有沒有 override？（重點關注）                  ## 4.1、4.2
            沒有 -> 加上 override                                ## 4.3
                編譯錯誤？-> 名字／const／參數型別對不上，修正簽章  ## 4.4
            有 -> 編譯器已經幫你檢查過了
    團隊層級：開 -Wsuggest-override（最好配 -Werror），漏寫就擋下  ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：週五晚上的打字錯誤（Listing 2.5）

> "Listing 2.5 shows a quick and happy attempt to slip in some functionality late Friday evening. The code compiles, the developer is happy, and the code ships." — Ch2 §2.3 Mistake 3 / Problem

⚠ 錯誤示範（原書 Listing 2.5，筆者補了 `#include`、虛擬解構子，迴圈改用 range-for 以免 `-Wsign-compare` 警告）：

```cpp
// notes/ch02/code/m003-override.cpp（節錄）
struct Shape {
    std::string type;
    explicit Shape(const std::string& t) : type(t) {}
    virtual double area() const { return 0; }
};
struct Square : public Shape {
    double side;
    Square(double s) : Shape("square"), side(s) {}
    // 打錯字：aria。編譯器把它當成 Square 自己的新函式
    double aria() const { return side * side; }
};
struct Circle : public Shape {
    double radius;
    Circle(double r) : Shape("circle"), radius(r) {}
    // 名字對：真的改寫到 Shape::area
    double area() const { return pi * radius * radius; }
};
```

```text
$ g++ -std=c++20 -Wall -Wextra m003-override.cpp -o o && ./o      # g++ 11.4，零警告
square: 0          ← 邊長 2 的正方形，面積應該是 4
circle: 12.5664
```

原書也提到另一個痛點：專案大了以後，基底和衍生類別可能在很遠的檔案裡。光看衍生類別，**看不出哪個函式是虛擬的、改寫的是哪一層的版本**。

### 4.2 Analysis：編譯成功不等於改寫成功

> "The developer should have noticed that successful compilation does not imply a proper redefinition of a virtual method." — Ch2 §2.3 Mistake 3 / Analysis

對編譯器來說，`aria()` 完全合法：一個新的、非虛擬的成員函式。「你**本來想**改寫 `area()`」這件事，編譯器沒辦法知道。C++11 之前，唯一能表達這個意圖的方法是寫註解。

### 4.3 Solution：加上 `override`（Listing 2.6）

> "First, it documents that this class redefines a virtual method, enhancing readability. Second, the compiler verifies that the method redefined a known virtual method—typos are errors, not new methods." — Ch2 §2.3 Mistake 3 / Solution

```cpp
// 原書 Listing 2.6（節錄）
struct Square : public Shape {
    double side;
    Square(double s) : Shape("square"), side(s) {}
    // override：一定要改寫到基底的某個虛擬函式，否則編譯錯誤
    double area() const override { return side*side; }
};
```

在打錯字的版本加上 `override`，編譯器馬上抓到：

```text
$ g++ -std=c++20 -Wall -Wextra -DUSE_OVERRIDE m003-override.cpp     # g++ 11.4
m003-override.cpp:21:12: error: ‘double Square::aria() const’ marked ‘override’, but does not override
```

一個字換來兩個好處：讀的人一眼知道「這是改寫」，編譯器保證「真的改寫到了」。

> 📝 **筆者註記**：原書 Listing 2.5 的迴圈寫 `for (int i = 0; i < shapes.size(); ++i)`，在 `-Wall -Wextra` 下會有 `-Wsign-compare` 警告（`int` 比 `size_t`）；Listing 2.6 改用 range-for 就沒這問題（見 Mistake 6）。兩個 listing 都省略了 `#include`，`Shape` 也沒有虛擬解構子（見 Mistake 57）。

### 4.4 實測：簽章差一點點也一樣；讓編譯器提醒你寫 `override`

*(筆者補充)* 打錯名字很明顯，更隱蔽的是**少一個 `const`** 或**參數型別差一點**：

```cpp
// notes/ch02/code/m003-signature.cpp（節錄）
struct Base {
    virtual void draw() const { std::puts("Base::draw"); }
    virtual void scale(double) { std::puts("Base::scale"); }
};
struct Derived : Base {
    // 少了 const：不是改寫，是隱藏
    void draw() { std::puts("Derived::draw"); }
    // double -> float：不是改寫，是隱藏
    void scale(float) { std::puts("Derived::scale"); }
};
// main：Base& b = d; b.draw(); b.scale(2.0);
```

```text
$ g++ -std=c++20 -Wall -Wextra m003-signature.cpp -o s && ./s     # g++ 11.4，零警告
Base::draw
Base::scale
```

兩個都叫到基底版本。能幫上忙的警告：

| 旗標 | 抓什麼 | 對 Listing 2.5 | 對 m003-signature.cpp |
| --- | --- | --- | --- |
| `-Wall -Wextra` | — | 不警告 | 不警告 |
| g++ `-Wsuggest-override` | 有改寫卻沒寫 `override` | 只警告 `Circle::area`（`aria` 沒改寫到東西，它不管） | 不警告 |
| g++ `-Woverloaded-virtual` | 同名函式蓋住了基底的虛擬函式 | 不警告（名字不同） | `‘virtual void Base::draw() const’ was hidden` 等 2 條 |
| clang++ `-Wall` | 同上（clang 的 `-Wall` 就含 `-Woverloaded-virtual`） | 不警告 | `'Derived::draw' hides overloaded virtual function` 等 2 條 |

結論：**沒有一個警告能直接抓到「打錯名字」**。最可靠的組合是 `-Wsuggest-override -Werror`：逼大家每個改寫都寫 `override`，寫了 `override` 之後，打錯字、少 `const`、型別不同就全部變成編譯錯誤。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 改寫（override） | 衍生類別用完全相同的簽章重新定義基底的虛擬函式 |
| 隱藏（name hiding） | 衍生類別的同名函式把基底的同名函式蓋住，但不參與動態派發 |
| vtable（虛擬函式表） | 每個多型類別一張的函式指標表，虛擬呼叫靠它找到正確版本 |
| 簽章（signature） | 函式名稱＋參數型別＋`const`／參考修飾；改寫時必須完全一致 |
| 情境關鍵字（contextual keyword） | 只在特定位置才是關鍵字，其他地方仍可當名字用；`override`、`final` 都是 |
| `final` | 禁止後面的類別再改寫這個函式（或禁止繼承這個類別） |

---

## 6. 重點整理

**原書 Recommendations**
- 用 `override` 標明「這是改寫繼承來的虛擬函式」，當成文件。
- 用 `override` 讓編譯器檢查改寫的名字和基底對得上。
- `override` 是情境關鍵字，雖然可以拿來當變數名，但別這樣做，會讓人看不懂。

**筆者實務補充**
- 會悄悄失敗的不只打錯字，**少 `const`、參數型別不同**也一樣；`override` 全部抓得到。
- 用 `-Wsuggest-override -Werror` 把「漏寫 `override`」變成編譯錯誤。俗話：先簽名蓋章，簽錯名字當場退件。

- **See also**：[Mistake 57](../ch08/m057-failing-to-use-virtual-destructors-in-polymorphic.md)（多型基底要有虛擬解構子）、[Mistake 6](m006-overusing-index-based-loops.md)（用 range-for 取代索引迴圈）。原書本節沒有列 See also。
- **所以呢**：`override` 讓編譯器檢查「改寫」；下一篇 [Mistake 4](m004-writing-simple-or-hiding-unwanted-supplied-class.md) 讓編譯器幫忙處理另一件事：自動產生（或明確禁止）建構子和賦值運算子。
