# Mistake 46：沒有替方法建立基底（Not establishing a basis for methods）

> 原書：Ch7 §7.5（Part 3 Classic (premodern) C++ ／ 第 7 章 Establishing the class invariant）｜分類：正確性、有效性｜最低標準：C++98；委託建構子要 C++11

一個 `Cylinder`（圓柱）類別有三個建構子，每個都自己算一次底面積和體積，公式寫了好幾遍。現在沒錯，但哪天要加「半徑必須是正的」，或改公式，只要漏改一個建構子，三個版本就各說各話。原書借用數學的**基底（basis）**概念：找出最少的一組核心函式，其他函式都用它們來寫。這不只是「不要重複程式碼」，而是「**不要重複知識**」。

---

## 1. 基本概念

> "A basis is a mathematical concept that defines a minimal set of functions—all are essential, and none overlap—from which other nonbasis functions can be implemented." — Ch7 §7.5 Mistake 46

| 運算 | 用基底怎麼寫（原書的整數例子） |
| --- | --- |
| 加法 `a + b` | **基底** |
| 負號 `-a` | **基底** |
| 減法 `a - b` | `a + (-b)` |
| 乘法 `a * b` | 重複加法 |
| 除法 `a / b` | 重複減法，也就是重複加上負數 |

- **DRY（Don't Repeat Yourself）**：原書強調它的意思是「不要重複**知識**」，而不是「不要重複**程式碼**」。兩段長得像的程式碼不一定代表同一件事；兩段長得不一樣的程式碼卻可能藏著同一個公式。
- **分歧（divergence）**：同一份知識寫在好幾個地方，改了一處、忘了另一處，最後不知道哪個才對。
- 這個原則用在建構子、成員函式、一般函式都可以；繼承時，衍生類別覆寫的函式也可以呼叫基底類別的版本，而不是重寫一份。

---

## 2. 錯誤長什麼樣（全景）

![Cylinder 的依賴結構](figs/m046-basis-dependency.png)

左邊（Listing 7.5）：三個建構子各自設定四個欄位，`area` 和 `volume` 的公式重複出現。右邊（Listing 7.6 和 C++11 版）：建構子都交給同一個入口，`volume()` 用 `baseArea()` 算，底面積公式只有一份。

**怎麼認出來**：
- 好幾個建構子的本體幾乎一樣，只差幾個預設值。
- 同一個公式在好幾個函式裡出現（`PI * r * r`）。
- 類別存了一個「可以從其他欄位算出來」的欄位（`area`、`volume`），而且要在好幾個地方手動更新。
- 新增一個檢查（例如 `r > 0`）時，要改很多地方。

### 2.1 相關語言規則地圖

```text
C++98  預設參數 Cylinder(double r = 1, double h = 1)；private 輔助函式 init()
C++11  委託建構子 Cylinder() : Cylinder(1, 1) {}；預設成員初始值 double r = 1;
C++11  constexpr；static constexpr 常數
C++20  std::numbers::pi
```

---

## 3. 判斷與修正流程

入口：類別有好幾個建構子或好幾個計算函式

```text
有重複？ ->
    建構子重複                                                     ## 4.3
        C++11 以上 -> 委託建構子：其他建構子都委託給最完整的那一個   ## 4.4
        只是預設值不同 -> 預設參數（Mistake 82）
        C++98 -> private init() 輔助函式（原書做法）
    計算重複                                                       ## 4.3
        找出最小的那個（底面積），其他用它組（體積 = 底面積 × 高）
        可以算出來的欄位不要存（area、volume），要用時再算           ## 4.4
    驗證邏輯 -> 只放在基底建構子，其他建構子自動受保護              ## 4.4
    太勉強了？-> 放寬；原則是工具，不是教條                          ## 4.3
```

---

## 4. 詳細分析

### 4.1 Problem：每個建構子各寫一份（Listing 7.5）

> "Its constructors and operations are coded separately and independently." — Ch7 §7.5 Mistake 46 / Problem

```cpp
// 原書 Listing 7.5（⚠ 錯誤示範；註解是筆者加的）
class Cylinder {
private:
    double radius;
    double height;
    // 可以從 radius、height 算出來，卻另外存
    double area;
    double volume;
public:
    // 非 static 的 const 成員：每個物件都帶一份
    const double PI = 3.1415927;
    Cylinder() {
        radius = 1;
        height = 1;
        area = PI;
        volume = PI;
    }
    Cylinder(double h) {
        radius = 1;
        height = h;
        area = PI;
        volume = PI * h;
    }
    Cylinder(double r, double h) {
        radius = r;
        height = h;
        // 底面積公式
        area = PI * r * r;
        // 又寫一次底面積公式
        volume = PI * r * r * h;
    }
    double getBaseArea() const { return area; }
    double getVolume() const { return volume; }
};
```

### 4.2 Analysis：重複的是知識，不只是程式碼

> "However, DRY is often implemented as a “do not repeat code” approach, instead of the more helpful “do not repeat knowledge” approach." — Ch7 §7.5 Mistake 46 / Analysis

> "Divergence occurs when the replicated knowledge changes in one place but not another." — Ch7 §7.5 Mistake 46 / Analysis

### 4.3 Solution：輔助函式當建構基底，體積用底面積算（Listing 7.6）

> "In this case, the volume method should be implemented in terms of the basearea method, rather than a helper function." — Ch7 §7.5 Mistake 46 / Solution

```cpp
// 原書 Listing 7.6（註解是筆者加的）
class Cylinder {
private:
    double radius;
    double height;
    // 建構子的基底
    void init(double r, double h) {
        radius = r;
        height = h;
    }
public:
    const double PI = 3.1415927;
    Cylinder() { init(1, 1); }
    Cylinder(double h) { init(1, h); }
    Cylinder(double r, double h) { init(r, h); }
    // 計算的基底
    double basearea() { return PI * radius * radius; }
    // 用基底算
    double volume() { return basearea() * height; }
};
```

> "Relax this approach if it becomes unwieldy or overly awkward." — Ch7 §7.5 Mistake 46 / Recommendations

> 📝 **筆者註記**：
> - **`const double PI = 3.1415927;` 是非 `static` 的 `const` 成員**。它有兩個副作用：每個物件都多帶 8 bytes；而且有 `const` 成員的類別**不能做複製指定**（`c1 = c2;` 編譯失敗）。實測 `book_v1::Cylinder` 是 24 bytes、`std::is_copy_assignable_v` 是 `false`（4.4）。應該寫 `static constexpr double PI = …;`，或直接用 `std::numbers::pi`（[Mistake 24](../ch04/m024-using-awkward-constants.md)）。
> - `init()` 是在建構子本體裡**賦值**，不是初始化。C++11 以後可以用**委託建構子**：`Cylinder() : Cylinder(1, 1) {}`，真正的初始化只寫在一個建構子的初始化清單裡。
> - `basearea()`、`volume()` 不會改物件，應該加 `const`（[Mistake 70](../ch09/m070-failing-to-mark-nonmutating-methods-constant.md)）。Listing 7.5 的 getter 有 `const`，改寫後反而不見了。
> - 三個建構子只差預設值，用預設參數 `Cylinder(double r = 1, double h = 1)` 也行，這就是原書 See also 指的 [Mistake 82](../ch11/m082-using-overloaded-functions-instead-of-parameter-defaulting.md)。不過要注意：原本的 `Cylinder(double h)` 是「只給高度」，預設參數版的單一參數會變成「只給半徑」，語意不一樣。

### 4.4 實測

*(筆者補充)* `notes/ch07/code/m046-duplicated-cylinder.cpp`（Listing 7.5）：

```text
$ g++ -std=c++20 -Wall -Wextra m046-duplicated-cylinder.cpp -o x && ./x    # g++ 11.4，零警告
sizeof(Cylinder) = 40 bytes
c1: area=3.14159, vol=3.14159
c2: area=3.14159, vol=15.708
c3: area=12.5664, vol=62.8319
```

`notes/ch07/code/m046-basis-cylinder.cpp`（`book_v1` 是 Listing 7.6；`modern` 是筆者版：委託建構子、`requirePositive` 驗證、`std::numbers::pi`、`const` 成員函式）：

```cpp
// 筆者版（節錄）
Cylinder(double r, double h)
    : radius(requirePositive(r, "radius")),
      height(requirePositive(h, "height")) {}
explicit Cylinder(double h) : Cylinder(1.0, h) {}
Cylinder() : Cylinder(1.0, 1.0) {}
double baseArea() const { return std::numbers::pi * radius * radius; }
double volume() const { return baseArea() * height; }
```

```text
$ g++ -std=c++20 -Wall -Wextra m046-basis-cylinder.cpp -o x && ./x         # 零警告
=== 1. 原書 Listing 7.6 ===
sizeof(book_v1::Cylinder) = 24 bytes, copy-assignable = false
b1: basearea=12.5664, volume=62.8319

=== 2. Modern C++ 委託建構子版 ===
sizeof(modern::Cylinder) = 16 bytes, copy-assignable = true
m1: area=3.14159, vol=3.14159
m2: area=3.14159, vol=15.708
m3: area=12.5664, vol=62.8319
委託建構子自動攔截非法值: height must be positive
```

1. **大小**：Listing 7.5 是 40 bytes（radius、height、area、volume、PI）；Listing 7.6 拿掉 area、volume 後是 24 bytes；再把 PI 拿掉是 16 bytes。
2. **複製指定**：有 `const double PI` 成員就是 `copy-assignable = false`；筆者版是 `true`。
3. **驗證只寫一次**：`Cylinder(-3.0)` 走 `explicit Cylinder(double h) : Cylinder(1.0, h)`，由基底建構子丟出 `height must be positive`。三個建構子共用同一個檢查，不會分歧。
4. 三個版本算出來的數字都一樣，代表重構沒有改變行為。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 基底（basis） | 最少的一組必要、互不重疊的函式，其他函式都用它們實作 |
| DRY | Don't Repeat Yourself；原書強調是不要重複「知識」 |
| 分歧（divergence） | 重複的知識只改了一處，各處結果不再一致 |
| 委託建構子（delegating constructor） | C++11，建構子在初始化清單呼叫同類別的另一個建構子 |
| 複製指定（copy assignment） | `a = b;`；類別有 `const` 或參考成員時，編譯器不會產生 |
| `std::is_copy_assignable_v` | C++17 type trait，查一個型別能不能複製指定 |

---

## 6. 重點整理

**原書 Recommendations**
- 把建構子共同的程式碼抽成輔助函式，成為類別基底的一部分。
- 想想怎麼用基底函式實作其他函式：程式更簡單、不會分歧、知識只有一個來源。
- 基底函式越少越好、彼此不重疊；新增函式時先用基底寫，再檢討要不要加新的基底。
- 太勉強、太彆扭時就放寬；原則是用來減少技術債的，死守反而更糟。
- 找機會把被覆寫的函式整理成基底。

**筆者實務補充**
- C++11 以後用委託建構子取代 `init()`：初始化只寫一次，驗證也只寫一次。
- 原書的 `const double PI` 成員讓物件變大、還不能 `c1 = c2;`；用 `static constexpr` 或 `std::numbers::pi`。
- 可以算出來的值（面積、體積）不要存成欄位，要用時再算。俗話：同一件事只說一次，說兩次就會有兩個版本。

- **See also**：[Mistake 82](../ch11/m082-using-overloaded-functions-instead-of-parameter-defaulting.md)（用預設參數代替多個建構子）、[Mistake 24](../ch04/m024-using-awkward-constants.md)（常數）、[Mistake 70](../ch09/m070-failing-to-mark-nonmutating-methods-constant.md)（`const` 成員函式）。
- **所以呢**：下一篇 [Mistake 47](m047-failing-to-code-the-big-3.md)：類別管理動態記憶體時，複製建構子、複製指定、解構子三個要一起寫。
