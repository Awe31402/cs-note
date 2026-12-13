# Mistake 19：用全域命名空間的 enum（Using global namespace enums）

> 原書：Ch4 §4.2（Part 1 Modern C++ ／ 第 4 章 Better modern C++: Additional topics）｜分類：有效性、可讀性（對正確性也有細微但重要的影響）｜最低標準：C++11（`using enum` 要 C++20）

傳統的 `enum` 有兩個毛病。第一，列舉的名字直接放進外層的範圍（常常是全域），交通號誌的 `Red` 和油漆顏色的 `Red` 會撞名。第二，它會**隱含轉成 `int`**，所以 `int color = 2;` 可以拿來跟 `Red` 比、黃燈可以跟白漆比、兩種顏色還能相加。C++11 的 `enum class` 把名字關在自己的範圍裡（`Traffic::Red`），也不再隱含轉 `int`。

---

## 1. 基本概念

> "Enumerations can now be encapsulated in a class namespace. This declutters the global namespace, allowing duplicated constant names in separate namespaces." — Ch4 §4.2 Mistake 19 / Solution

| | 舊 `enum`（unscoped） | `enum class`（scoped） |
| --- | --- | --- |
| 名字放在哪 | 外層範圍：`Red` | 自己的範圍：`Traffic::Red` |
| 隱含轉 `int` | 會 | 不會，要 `static_cast<int>` |
| 不同 enum 互相比較 | 可以（有警告） | 編譯錯誤 |
| 底層型別 | 實作決定（可以指定） | 預設 `int`（可以指定 `: std::uint8_t`） |
| 能放進越界值嗎 | 轉型就可以 | 轉型就可以（4.4） |

- **底層型別（underlying type）**：enum 實際用哪種整數存。`enum class Paint : std::uint8_t` 只佔 1 byte。
- **`[[fallthrough]]`**：C++17 屬性，標示 `switch` 裡「故意不寫 `break`、往下一個 case 跑」。

---

## 2. 錯誤長什麼樣（全景）

![同一件事，舊 enum 和 enum class 的反應](figs/m019-enum-vs-enum-class.png)

紅色列是舊 `enum` 的問題：拿 `int` 比、跨 enum 比、兩種顏色相加，編譯器頂多警告。換成 `enum class` 全部變成編譯錯誤。黃色列是筆者補充的：`enum class` 也**不能**保證值一定合法，`static_cast` 和 C++17 的 `Traffic t{7};` 都能放進越界值。

**怎麼認出來**：
- `enum Color { Red, Green };` 沒有 `class`。
- 為了避免撞名，名字加前綴：`Paint_Red`、`COLOR_RED`、`kTrafficRed`。
- `int color = …;` 拿來跟列舉值比較或 `switch`。

### 2.1 相關語言規則地圖

```text
C／C++98  enum：名字進外層範圍、隱含轉 int
C++11     enum class、可指定底層型別 enum E : std::uint8_t          ---- 本篇主角
C++17     [[fallthrough]]；有固定底層型別的 enum 可以 E e{整數}
C++20     using enum Traffic;：在一個範圍裡省掉 Traffic:: 前綴
C++23     std::to_underlying(e)：取底層整數值
```

---

## 3. 判斷與修正流程

入口：看到 `enum`

```text
看到 enum ->
    沒有 class？-> 改成 enum class                                        ## 4.3
        有程式碼拿它當 int 用？-> 改成 static_cast<int>(e)（或 C++23 std::to_underlying）
    switch 列舉值時寫了 default？（重點關注）                             ## 4.4
        有 -> 能不寫就不寫，讓 -Wswitch 在新增列舉值時提醒你漏了哪個 case
    值會從外面讀進來（檔案、網路、static_cast）？
        是 -> enum class 也擋不住越界值，要自己檢查                       ## 4.4
    switch 裡一直寫 Traffic::？-> C++20 using enum Traffic;               ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：全部擠在全域（Listing 4.3）

> "Enumerated constants are implemented as integers, so they are easily translatable to and from integers. This fact may sound powerful, but it often makes very little sense." — Ch4 §4.2 Mistake 19 / Problem

```cpp
// 原書 Listing 4.3（節錄，註解是筆者加的）
enum TrafficColor {
    Green,
    // 值是 1
    Yellow,
    // Red 這個名字進了全域
    Red
};
enum PaintColor {
    Gray,
    // 值也是 1
    White,
    Black,
    // 不能再叫 Red，只好改名
    Paint_Red,
    Blue,
    Paint_Yellow,
    Paint_Green
};
int main() {
    // 2 是什麼顏色？
    int color = 2;
    switch (color) {
    case Red:
        std::cout << "we have a red one\n";
        break;
    // ...
    // case White:   ← 跟 Yellow 一樣是 1：duplicate case value
    };
}
```

### 4.2 Analysis：四個問題

> "First, as noted, all constants are in one namespace, making duplicate values an error." — Ch4 §4.2 Mistake 19 / Analysis

原書列了四點：

1. 名字全在同一個範圍，重複就是錯誤，只好把名字改得不清不楚（`Paint_Red`）。
2. 背後都是整數，混用兩組 enum 會有相同的值：`Yellow` 和 `White` 都是 1，不能放在同一個 `switch`。
3. 變數可以被指定任意整數，`color = 2` 是哪一組的 2？
4. 整數變數不知道值有沒有越界。

> 📝 **筆者註記**：第 1 點說的「duplicate values」應該是 duplicate **names**。重複的**值**在 enum 裡是允許的（`enum { A = 1, B = 1 };` 合法），不能重複的是名字。

```text
$ g++ -std=c++20 -DDUP_CASE m019-enum.cpp      # switch (color) { case Yellow: … case White: … }
error: duplicate case value
```

### 4.3 Solution：`enum class`（Listing 4.4）

> "Although the backing variable type is an integer, the code cannot assign an integer value to the variable, since the assignment must be within the set of enumerated values for that class." — Ch4 §4.2 Mistake 19 / Solution

```cpp
// 原書 Listing 4.4（節錄，註解是筆者加的）
enum class Traffic { Green, Yellow, Red };
enum class Paint { Gray, Black, White, Red, Blue, Yellow, Green };
int main() {
    auto color = Traffic::Yellow;
    switch (color) {
    // Traffic::Red 和 Paint::Red 不衝突
    case Traffic::Red:
        std::cout << "we have a red light\n";
        break;
    // ...
    };
    Paint can = Paint::Blue;
    switch (can) {
    case Paint::Red:
        std::cout << "we have a red cube\n";
        break;
    // ⚠ case 是 Yellow，印的卻是 blue
    case Paint::Yellow:
        std::cout << "we have a blue cube\n";
        break;
    case Paint::White:
        [[fallthrough]];
    default:
        std::cout << "we have a white cube\n";
        break;
    };
}
```

```text
$ g++ -std=c++20 -Wall -Wextra m019-listing-4-4.cpp -o x && ./x      # g++ 11.4，零警告
we have a yellow light
we have a white cube
```

> 📝 **筆者註記（原書勘誤）**：
> - 第二個 `switch` 的 `case Paint::Yellow` 印出 "blue cube"，應為 `case Paint::Blue`。結果 `can = Paint::Blue` 掉進 `default`，印出 "white cube"（上面實測）。
> - 原書提醒「Don't forget the statement-ending semicolon (;) after the final closing brace (}).」。`switch` 結尾**不需要**分號，`};` 的分號只是一個空敘述；需要分號的是 **enum／class 定義**的結尾。
> - ❺ 說 `[[fallthrough]]` 消除「故意貫穿」的警告。`case Paint::White:` 緊接著 `default:`、中間沒有任何敘述時本來就不會警告（拿掉 `[[fallthrough]]` 後 `-Wimplicit-fallthrough` 零警告）；它是在 case 裡**有敘述**又不 `break` 時才需要。
> - `enum class Traffic : uint8_t` 要 `#include <cstdint>`，寫成 `std::uint8_t` 較標準。

### 4.4 實測：`enum class` 擋得住什麼、擋不住什麼

*(筆者補充)* `notes/ch04/code/m019-enum.cpp`：

```text
$ g++ -std=c++20 -Wall -Wextra m019-enum.cpp -o x && ./x      # g++ 11.4
warning: comparison between ‘enum TrafficColor’ and ‘enum PaintColor’ [-Wenum-compare]
warning: arithmetic between different enumeration types ‘TrafficColor’ and ‘PaintColor’ is deprecated [-Wdeprecated-enum-enum-conversion]
int color = 2 → 等於 Red？1  Yellow == White？1
Red + Blue = 6（兩種顏色相加？編譯器照算）
static_cast<int>(Traffic::Yellow) = 1
sizeof(Traffic)=4  sizeof(Paint : uint8_t)=1
static_cast<Traffic>(42) → （不是合法的 Traffic）  Traffic{7} → （不是合法的 Traffic）
using enum：yellow
```

換成 `enum class` 後，同樣的錯誤都變成編譯錯誤：

```text
-DASSIGN_INT  Traffic t2 = 2;                        error: cannot convert ‘int’ to ‘Traffic’ in initialization
-DCOMPARE     Traffic::Yellow == Paint::White        error: no match for ‘operator==’ (operand types are ‘Traffic’ and ‘Paint’)
```

**擋不住越界值**：原書說「Any attempt to assign a value out of bounds is prevented」。實測 `static_cast<Traffic>(42)` 和 C++17 的 `Traffic bad2{7};` 都編譯成功、零警告（`-std=c++14` 時 `Traffic{7}` 才是錯誤）。從檔案或網路讀進來的值，轉成 enum 前一定要自己檢查範圍。

**`switch` 不寫 `default`**：`-Wswitch`（含在 `-Wall`）會在漏了某個列舉值時警告；寫了 `default` 它就不吭聲了：

```text
$ g++ -std=c++20 -Wall -DMISSING_CASE m019-enum.cpp      # name() 少了 case Traffic::Red
warning: enumeration value ‘Red’ not handled in switch [-Wswitch]
```

越界值可以在 `switch` **之後**處理（`name()` 最後的 `return "（不是合法的 Traffic）";`），這樣兩邊都顧到。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| unscoped enum | 傳統 `enum`，名字放在外層範圍、會隱含轉 int |
| scoped enum／`enum class` | C++11，名字要加 `Traffic::`、不隱含轉 int |
| 底層型別（underlying type） | enum 實際用來存的整數型別 |
| `using enum`（C++20） | 把 enum class 的名字暫時搬進目前範圍 |
| `[[fallthrough]]` | 標示 switch 故意往下一個 case 跑 |
| `-Wswitch` | switch 一個 enum 卻漏了某個值時警告（有 `default` 時不警告） |

---

## 6. 重點整理

**原書 Recommendations**
- 把全域的 `enum` 改成 `enum class`，消除上述問題。

**筆者實務補充**
- `enum class` 擋住的是「拿 int、拿別的 enum 來混用」；擋不住 `static_cast<Traffic>(42)` 和 C++17 的 `Traffic{7}`，外來的值要自己檢查。
- `switch` 列舉值時盡量不寫 `default`，讓 `-Wswitch` 提醒漏掉的 case；越界值在 `switch` 後面處理。
- 原書 Listing 4.4 自己就有 `case Paint::Yellow` 印 "blue" 的錯，switch 的每個 case 都值得多看一眼。俗話：名字掛在門牌上（`Traffic::Red`），郵差才不會送錯家。

- **See also**：[Mistake 12](../ch03/m012-using-typedef.md)（`using namespace std;` 的撞名）、[Mistake 24](m024-using-awkward-constants.md)（常數的寫法）。原書本節沒有列 See also。
- **所以呢**：下一篇 [Mistake 20](m020-not-using-new-formatting-functionality.md) 談輸出格式：`printf` 不安全、`stringstream` 太囉嗦，C++20 有 `std::format`。
