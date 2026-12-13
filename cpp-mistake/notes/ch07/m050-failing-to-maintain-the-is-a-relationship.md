# Mistake 50：沒有守住 is-a 關係（Failing to maintain the is-a relationship）

> 原書：Ch7 §7.9（Part 3 Classic (premodern) C++ ／ 第 7 章 Establishing the class invariant）｜分類：可讀性、正確性、有效性｜最低標準：C++98；`override` 要 C++11

正方形是一種長方形嗎？數學上是，但在程式裡不是。`Rectangle` 允許分別設定高和寬；`Square` 繼承了 `setHeight()`，一呼叫就變成高寬不等的「正方形」。用 `Rectangle*` 處理一堆形狀的迴圈完全合法，卻把 `Square` 的不變式弄壞了，`validate()` 的 `assert` 讓程式當掉（exit 134）。原書的解法：抽出抽象基底 `Shape`，讓 `Rectangle` 和 `Square` 當**兄弟**，不要當父子。

---

## 1. 基本概念

> "Inheritance communicates information to the reader; therefore, to communicate correct and meaningful information, a publicly derived class instance must be substitutable for and behave like a base class instance in all cases." — Ch7 §7.9 Mistake 50

| 例子 | 直覺 | 程式裡的問題 |
| --- | --- | --- |
| `Square : Rectangle` | 正方形是特別的長方形 | 長方形的不變式包含「高寬可以各自改」，正方形做不到 |
| `Ostrich : Bird` | 鴕鳥是鳥 | 如果 `Bird` 有 `fly()`，鴕鳥不會飛 |
| `Circle`、`Square`、`Triangle : Shape` | 都是形狀 | 沒問題：都有面積、周長 |

- **LSP（Liskov 替換原則）**：函式的參數是基底（或基底的指標、參考）時，傳衍生物件進去也要照預期運作。詳見 [Mistake 48](m048-using-inheritance-just-for-code-reuse.md)。
- **抽象基底類別（abstract base class）**：至少有一個純虛擬函式（`= 0`），不能直接建立物件，只定義衍生類別共同的行為。
- **YAGNI（You Ain't Gonna Need It）**：現在用不到的行為就不要放進基底，即使直覺上覺得「鳥就該會飛」。
- 原書的看法：決定類別關係的是**要解決的問題**，不是現實世界的分類。不需要一起處理一堆相關物件，大概就不需要繼承階層。

---

## 2. 錯誤長什麼樣（全景）

![Square 繼承 Rectangle 如何破壞不變式](figs/m050-square-rectangle-lsp.png)

上半部：同一個 `setHeight(getWidth() + 1)` 對 `Rectangle` 合法，對 `Square` 卻把它變成 3×2，`Square::validate()` 的 `assert` 失敗，程式 SIGABRT。下半部：`Rectangle`、`Square`（和未來的 `Triangle`）都繼承抽象的 `Shape`，各自守自己的不變式。

**怎麼認出來**：
- 衍生類別覆寫基底的函式，卻是為了「禁止」或「限制」基底允許的事（`Square::setHeight` 順便改寬，或丟例外）。
- 衍生類別加了更嚴格的不變式，但基底有 setter 可以破壞它。
- 基底有個函式，某些衍生類別只能寫成空的或丟 `not supported`（鴕鳥的 `fly()`）。
- 繼承的理由是「它們很像，可以共用程式碼」。

### 2.1 相關語言規則地圖

```text
C++98  public 繼承、純虛擬函式 = 0、抽象類別不能建立物件；assert（NDEBUG 時消失）
C++11  override、final；std::unique_ptr 管多型物件
C++20  concepts 可以在編譯期描述「有 area()、perimeter()」的型別，不一定要繼承
```

---

## 3. 判斷與修正流程

入口：想讓 B public 繼承 A（例如 Square 繼承 Rectangle）

```text
B 繼承 A？ ->
    A 的每一個操作，對 B 都合法嗎？（setHeight 對 Square 合法嗎？）  ## 4.2
        有一個不合法 -> 不是 is-a                                    ## 4.2
            -> 抽出抽象基底，A、B 當兄弟                            ## 4.3
            -> 或拿掉 A 裡會破壞 B 的操作（例如做成不可變）            ## 4.3
    B 的不變式比 A 嚴格，A 又能改狀態？-> 一定會出事                ## 4.4
    基底的行為某些衍生類別做不到（鴕鳥 fly）？-> YAGNI：拿掉        ## 4.1
    基底要 virtual 解構子；不變式檢查不要只靠 assert                ## 4.3
```

---

## 4. 詳細分析

### 4.1 Problem：直覺上的 is-a

> "However, this advice will paint the unwary developer into a corner (and the painted floor will be lava)." — Ch7 §7.9 Mistake 50 / Problem

> "We intuitively consider birds to be flying animals, but ostriches are not flyers. Intuition can lead us to make mistakes." — Ch7 §7.9 Mistake 50 / Problem

`Shape` 和 `Circle`、`Square`、`Triangle` 是好例子：它們都有面積和周長，沒有一個會不符合 is-a。`Bird` 和 `Ostrich` 是壞例子：如果 `Bird` 定義了「飛」，鴕鳥就不是那種鳥。

### 4.2 Analysis：Square 不是 Rectangle（Listing 7.16）

> "A Square seems to be a special case of a Rectangle until one realizes that a rectangle whose height and width cannot vary independently is not a rectangle—it simply has a height and width that does not define a proper rectangle." — Ch7 §7.9 Mistake 50 / Analysis

```cpp
// 原書 Listing 7.16（⚠ 錯誤示範；註解是筆者加的）
class Rectangle {
private:
    double height;
    double width;
public:
    Rectangle(double h, double w) : height(h), width(w) {}
    double getHeight() { return height; }
    void setHeight(double h) { height = h; }
    double getWidth() { return width; }
    void setWidth(double w) { width = w; }
    virtual void validate() { assert(height >= 0 && width >= 0); }
};
// 為了省幾個字而寫出來的衍生類別
class Square : public Rectangle {
public:
    Square(double s) : Rectangle(s, s) {}
    void validate() override {
        Rectangle::validate();
        assert(getHeight() == getWidth());
    }
};
int main() {
    std::vector<Rectangle*> shapes { new Rectangle(3, 4),
            new Square(2) };
    for (auto shape : shapes) {
        // guarantee different lengths
        // Square 的高和寬會變得不一樣
        shape->setHeight(shape->getWidth() + 1);
        shape->validate();
    }
    return 0;
}
```

> "When the class invariant is tested, the problem is exposed for what it is—a Square is not a Rectangle (and vice versa), even though they might intuitively “feel” that way." — Ch7 §7.9 Mistake 50 / Analysis

### 4.3 Solution：抽象基底，兄弟類別（Listing 7.17）

> "The Rectangle and Square classes are related as siblings, not incorrectly as a parent and child." — Ch7 §7.9 Mistake 50 / Solution

![兩種直覺陷阱和兄弟架構](figs/m050-hierarchy-refactor.png)

```cpp
// 原書 Listing 7.17（註解是筆者加的）
// 抽象基底：只定義行為
class Shape {
public:
    virtual double area() = 0;
    virtual double perimeter() = 0;
    virtual void validate() = 0;
};
// 用自己的方式實作行為
class Rectangle : public Shape {
private:
    double height;
    double width;
public:
    Rectangle(double h, double w) : height(h), width(w) {}
    double area() override { return height * width; }
    double perimeter() override { return (height + width) * 2; }
    void validate() override { assert(height >= 0 && width >= 0); }
};
// 用另一種方式實作同一組行為
class Square : public Shape {
private:
    double side;
public:
    Square(double s) : side(s) {}
    double area() override { return side * side; }
    double perimeter() override { return side * 4; }
    void validate() override { assert(side >= 0); }
};
int main() {
    std::vector<Shape*> shapes { new Square(2), new Rectangle(3, 4) };
    for (auto shape : shapes)
        shape->validate();
    return 0;
}
```

> "Remember that code reuse (including keystroke savings) is a benefit of inheritance, never a reason for it." — Ch7 §7.9 Mistake 50 / Solution

> 📝 **筆者註記**：
> - **Listing 7.16 和 7.17 的基底都沒有 `virtual` 解構子，而且只 `new` 不 `delete`**。補上 `delete shape;` 之後，透過 `Shape*` 刪除就是 UB（和 [Mistake 48](m048-using-inheritance-just-for-code-reuse.md) 的 `Moveable` 一樣）。`Shape` 要加 `virtual ~Shape() = default;`，容器用 `std::vector<std::unique_ptr<Shape>>`。
> - **不變式只靠 `assert` 檢查**：用 `-DNDEBUG` 編譯（release build 常見）時 `assert` 整個消失。Listing 7.16 加 `-DNDEBUG` 就安靜地跑完，`Square` 變成 3×2 也沒人發現（4.4）。建構時就該擋掉負數（丟例外，見 [Mistake 74](../ch10/m074-not-throwing-exceptions-from-constructors.md)），不要等事後 `validate()`。
> - 原書開頭把 `Shape` 說成「a two-dimensional polygon」，接著又把 `Circle` 放進去；圓不是多邊形，說「二維圖形」比較準確。
> - *(筆者補充)* 另一個解法是讓 `Rectangle`、`Square` **不可變**（沒有 setter）。沒有能各自改高寬的操作，「正方形是一種長方形」就重新成立。LSP 看的是「操作」，不只是分類。
> - `area()`、`perimeter()`、`validate()` 不改物件，應該是 `const`（[Mistake 70](../ch09/m070-failing-to-mark-nonmutating-methods-constant.md)）；`m050-shape-siblings.cpp` 已補上。

### 4.4 實測

*(筆者補充)* `notes/ch07/code/m050-lsp-violation.cpp`（Listing 7.16，補 `#include`、`virtual` 解構子、`delete`，迴圈裡多印一行高寬）：

```text
$ g++ -std=c++20 -Wall -Wextra -g m050-lsp-violation.cpp -o x && ./x; echo "exit=$?"    # g++ 11.4，零警告
shape[0]: height=5, width=4 -> validating...
shape[1]: height=3, width=2 -> validating...
x: m050-lsp-violation.cpp:27: virtual void Square::validate() const: Assertion `getHeight() == getWidth()' failed.
Aborted (core dumped)
exit=134

$ g++ -std=c++20 -O2 -DNDEBUG m050-lsp-violation.cpp -o x && ./x; echo "exit=$?"
shape[0]: height=5, width=4 -> validating...
shape[1]: height=3, width=2 -> validating...
exit=0
```

`notes/ch07/code/m050-shape-siblings.cpp`（Listing 7.17，補 `virtual ~Shape()`、`const`、`unique_ptr`）：

```text
$ g++ -std=c++20 -Wall -Wextra m050-shape-siblings.cpp -o x && ./x; echo "exit=$?"     # 零警告
valid shape: area=4, perimeter=8
valid shape: area=12, perimeter=14
exit=0
```

1. **LSP 被破壞**：對 `Rectangle*` 做合法的 `setHeight`，`Square` 變成 3×2，`assert` 失敗，SIGABRT（exit 134）。
2. **`NDEBUG` 藏住錯誤**：同一份程式加 `-DNDEBUG`，exit 0，3×2 的「正方形」沒人發現。
3. **兄弟架構**：`Square` 根本沒有 `setHeight`，這種錯寫不出來。
4. *(小坑)* 把輸出導到檔案（`./x > out.txt 2>&1`）時，`Aborted` 前的 `shape[…]` 兩行會不見：導到檔案時 stdout 是全緩衝，`abort()` 不會清緩衝區（和 [Mistake 33](../ch05/m033-using-c-style-strings.md) 一樣）。上面的輸出是在終端機跑的。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| is-a | 「是一種」；public 繼承應該表達的關係 |
| LSP（Liskov 替換原則） | 需要基底物件的地方，放衍生物件也要照預期運作 |
| 抽象基底類別 | 至少一個純虛擬函式，不能直接建立物件 |
| 兄弟類別（siblings） | 繼承同一個基底、彼此沒有繼承關係的類別 |
| YAGNI | You Ain't Gonna Need It；現在用不到的功能就不要做 |
| `NDEBUG` | 定義了這個巨集，`assert` 就什麼都不做 |
| SIGABRT | `abort()` 送出的信號；shell 的 exit code 是 128 + 6 = 134 |

---

## 6. 重點整理

**原書 Recommendations**
- 程式碼共用（重用）是 public 繼承的好處，永遠不是理由。
- 只有在衍生類別「任何情況」都能正確代替基底物件，而且基底的每一個行為對它都有合理定義時，才用 public 繼承。
- 現實世界的行為如果不需要在基底建模，就算直覺說應該要有，也不要加。拿掉現在不需要的行為，這就是 YAGNI。
- 類別之所以用繼承相關，是因為它們是相關的東西，而且會放在同一個集合裡，每個都像基底物件一樣被使用，只是行為可能有些特化。

**筆者實務補充**
- 問「基底的每一個操作對衍生類別都合法嗎？」，不要問「現實中它是不是一種」。
- 衍生類別的不變式比基底嚴格、基底又有 setter，一定出事；改成兄弟類別，或讓兩者都不可變。
- 不變式要在建構時擋住，不要只靠 `assert`：release build 的 `NDEBUG` 會把它拿掉。
- 多型基底一定要 `virtual` 解構子；原書 Listing 7.16、7.17 都漏了。
- 俗話：正方形是長方形，是數學課的事；寫程式時要看它能不能被當成長方形來改。

- **See also**：[Mistake 48](m048-using-inheritance-just-for-code-reuse.md)（為了重用而繼承）、[Mistake 44](m044-failing-to-maintain-the-class-invariant.md)（類別不變式）、[Mistake 57](../ch08/m057-failing-to-use-virtual-destructors-in-polymorphic.md)（virtual 解構子）。原書本節沒有列 See also。
- **所以呢**：第 7 章到這裡結束。下一章 [8.1](../ch08/8.1-maintaining-the-class-invariant.md) 繼續談怎麼守住類別不變式。
