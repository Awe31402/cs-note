# Mistake 1：沒有用移動語意（Failing to use move semantics）

> 原書：Ch2 §2.1（Part 1 Modern C++ ／ 第 2 章 Better modern C++: Classes and types）｜分類：效能（performance）｜最低標準：C++11

一個物件「獨佔」一大塊資料，要交給另一個物件時，C++11 以前只能**複製一份再把舊的刪掉**。資料越大，白做的工就越多。移動語意（move semantics）讓我們**只搬指標、不搬資料**，交接的成本跟資料大小無關。

---

## 1. 基本概念

> "Modern C++ provides a new type of reference called an rvalue reference (I think of them as “right references”), which refers to a value on the right-hand side of an operator." — Ch2 §2.1 Mistake 1 / Solution

- **左值（lvalue）**：有名字、之後還能再用的東西，例如變數 `p1`。
- **右值（rvalue）**：用完就丟的東西，例如暫時物件、函式回傳值。偷走它的內容沒有人會在意。
- **右值參考（rvalue reference）** `T&&`：只能綁到右值的參考。函式參數寫成 `T&&`，就代表「這個參數可以被我掏空」。
- **`std::move`**：不會搬任何東西，只是把左值**轉型**成右值，讓編譯器去選移動版本的函式。

> "The industry buzzphrase about it is, “Move doesn’t move.” … Move converts lvalues into rvalues, which makes them eligible for move semantics." — Ch2 §2.1 Mistake 1 / Solution

### 1.1 五個特殊成員函式（big 5）

原書 Recommendations 要我們把 big 3 擴充成 big 5：

| 成員函式 | 寫法 | 什麼時候被呼叫 | 對來源做什麼 |
| --- | --- | --- | --- |
| 解構子（destructor） | `~Page()` | 物件生命結束 | — |
| 複製建構子（copy constructor） | `Page(const Page&)` | 用左值建立新物件 | 不動，來源照舊 |
| 複製賦值（copy assignment） | `Page& operator=(const Page&)` | 把左值賦值給既有物件 | 不動 |
| 移動建構子（move constructor）**C++11** | `Page(Page&&)` | 用右值建立新物件 | 掏空，設成 `nullptr` |
| 移動賦值（move assignment）**C++11** | `Page& operator=(Page&&)` | 把右值賦值給既有物件 | 掏空 |

---

## 2. 錯誤長什麼樣（全景）

![Page p2 = p1：Listing 2.1 複製再刪來源 vs Listing 2.2 std::move](figs/m001-copy-vs-move.png)

一個 `Page` 物件本身很小（兩個指標），真正大的是 heap 上的 `TextSection`。差別全在**第二欄和第三欄的 heap**：

- **錯誤寫法（第 ② 欄）**：複製建構子先 `new` 一份、逐位元組複製，再 `delete` 來源那份。最後也只剩一份，但中間做了一次完整複製。
- **正確寫法（第 ③ 欄）**：移動建構子只把 `body` 指標抄過去，再把來源的指標設成 `nullptr`。heap 上的資料一個位元組都沒動。

**怎麼在 code review 認出來**：

| 特徵 | 例子 |
| --- | --- |
| 複製建構子的參數是**非 const** 參考 | `Page(Page& o)` |
| 複製建構子裡 `delete` 了來源的成員 | `delete o.body; o.body = 0;` |
| 類別擁有 raw pointer，卻只有 big 3、沒有 `&&` 版本 | 有 `~Page()`，沒有 `Page(Page&&)` |
| 傳大物件時寫一堆「先複製、再清空來源」的 helper | `transfer(a, b)`、`steal(a)` |

這是**執行期效能**問題：程式結果是對的，編譯器也不會警告（`-Wall -Wextra` 對 Listing 2.1 一個警告都沒有）。

### 2.1 相關語言規則地圖

```text
C++98  copy ctor / copy assignment / dtor（big 3）     ---- Listing 2.1 只能用這些
C++11  T&&、move ctor / move assignment、std::move     ---- 本篇主角（big 5）
C++11  noexcept                                        ---- 決定 vector 擴容時會不會用 move（4.5）
C++11  std::unique_ptr                                 ---- 獨佔所有權的現成工具（Mistake 8）
C++17  guaranteed copy elision                         ---- 從函式回傳暫時物件時，連 move 都省了（Mistake 63）
```

---

## 3. 判斷與修正流程

入口：code review 看到一個**擁有資源**（raw pointer、檔案、socket…）的類別被傳來傳去

```text
類別擁有獨佔資源，被拿去建立／賦值給另一個物件 ->
    交出去之後，來源還要用嗎？
        要 -> 真的需要兩份：複製（copy ctor）就對了                ## 4.1
        不要 -> 現在的寫法是「複製再刪來源」嗎？（重點關注）       ## 4.1、4.2
            是 -> 加 move ctor / move assignment                   ## 4.3
                  呼叫端：來源是左值就寫 std::move(x)              ## 4.3
                  move ctor 標 noexcept 了嗎？                     ## 4.5
                      沒有 -> 放進 std::vector 擴容時還是會複製
            能不能根本不自己管指標？-> 改用 std::unique_ptr         ## 4.5、Mistake 8
```

---

## 4. 詳細分析

### 4.1 Problem：用複製建構子「假裝」轉移所有權（Listing 2.1）

> "The p1 object exclusively owns the TextSection, and the ownership and data are “transferred” to p2; at least, this is the intent. The result is that a single copy of the data is owned by p2, but this path is costly." — Ch2 §2.1 Mistake 1 / Problem

⚠ 錯誤示範（原書 Listing 2.1，註解是筆者加的）：

```cpp
// notes/ch02/code/m001-listing-2-1.cpp（原書 Listing 2.1 + 觀察用 printf）
class Page {
private:
    TextSection* headers;   // 不擁有：只是指著別人的東西
    TextSection* body;      // 擁有：解構時要 delete
public:
    Page(TextSection* h) : headers(h), body(new TextSection()) {}
    // 參數不是 const：因為等一下要改動來源
    Page(Page& o);
    ~Page() { if (body) delete body; }
};

Page::Page(Page& o) {
    // 建構子裡做自我檢查沒有意義（見下方註記）
    if (this == &o)
        return;
    // 深複製：heap 上多出一整份資料
    body = new TextSection(*o.body);
    // 再把來源那份刪掉，維持「只有一份」
    delete o.body;
    o.body = 0;
    headers = o.headers;
    o.headers = 0;
}

int main() {
    Page p1(new TextSection());
    Page p2 = p1;   // 原書註解：An assignment operation with unanticipated behavior
}
```

作者的用意是對的：`body` 是獨佔的，交給 `p2` 之後 `p1` 不該再有。問題在於 C++98 沒有「搬」這個動作，只能**複製一份再刪掉舊的**。而且為了改動來源，參數只好寫成非 const 的 `Page&`，這違反了「複製不改來源」的習慣，讀程式的人會嚇一跳。

> 📝 **筆者註記（原書小瑕疵）**：
> - `Page p2 = p1;` 是**初始化**，呼叫的是複製建構子，不是賦值運算子；原書註解寫 "assignment operation" 不精確。
> - 建構子裡的 `if (this == &o) return;` 幾乎不可能成立；萬一成立，`body`、`headers` 會沒有初始化。自我檢查是給**賦值運算子**用的（見 Mistake 65）。
> - 用 ASan 跑會看到 `Direct leak of 1 byte(s)`：`main()` 裡 `new TextSection()` 給 `headers` 的那塊沒人 delete。原書的設計是 `Page` 不擁有 `headers`，所以這是範例的呼叫端漏了，不影響本篇重點。

### 4.2 Analysis：結果對了，但成本躲不掉

> "The copy constructor destroys the copied data, reducing the number of copies to one, but it cannot minimize the copying cost. … What is needed is a means of transferring the data without copying it." — Ch2 §2.1 Mistake 1 / Analysis

實際執行 Listing 2.1，可以看到 `TextSection` 的複製建構子真的被叫了一次，`p2.body` 是一塊**新的**位址：

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g m001-listing-2-1.cpp -o m001 && ./m001   # g++ 11.4
Page p1(new TextSection());
  TextSection()  建立          ← headers 用的
  TextSection()  建立          ← p1.body
  p1.body = 0x55fd6c055ee0
Page p2 = p1;
  TextSection(const&)  複製！   ← 白做的工就在這裡
  p1.body = (nil), p2.body = 0x55fd6c055f00
```

「只剩一份」這個結果是對的，但中間那次複製的成本跟資料大小成正比。資料 1 KB 沒感覺，64 MiB 就要 21 ms（4.4 實測）。

### 4.3 Solution：加上移動建構子，呼叫端用 `std::move`（Listing 2.2）

> "Because the target owns the transferred data after the move, it should be invalidated in the source to prevent incorrect access" — Ch2 §2.1 Mistake 1 / Solution

```cpp
// 原書 Listing 2.2（註解是筆者加的；原書少了 #include <utility>）
class Page {
private:
    TextSection* headers;
    TextSection* body;
public:
    Page(TextSection* h) : headers(h), body(new TextSection()) {}
    // 複製建構子回到正常樣子：const 參考、深複製、不碰來源
    Page(const Page& o) : headers(o.headers), body(new TextSection(*o.body)) {}
    // 移動建構子：直接接手來源的指標
    Page(Page&& o) : headers(o.headers), body(o.body) {
         // 來源一定要清空，否則兩邊解構時會 delete 同一塊（double free）
         o.headers = nullptr;
         o.body = nullptr;
    }
    // delete nullptr 是安全的，所以不用再 if (body)
    ~Page() { delete body; }
};

int main() {
    Page p1(new TextSection());
    // p1 是左值，要用 std::move 轉成右值，才會選到 Page(Page&&)
    Page p2 = std::move(p1);
}
```

改完之後分工很清楚：要兩份就複製（`const Page&`，來源不動），要交出去就移動（`Page&&`，來源被掏空）。原書還強調兩點：

> "In cases where the source object is not destroyed, its previous data must not be accessible under any circumstances. … This can usually be achieved by setting pointers to nullptr (or 0)." — Ch2 §2.1 Mistake 1 / Solution

> "Another nice feature is that when the move constructor and assignment operator are provided, the compiler makes every reasonable effort to use them whenever possible." — Ch2 §2.1 Mistake 1 / Solution

也就是說：只要類別提供了 `&&` 版本，**右值會自動走移動**（例如 `Page p = makePage();`），只有手上的是左值、又確定不再用它時，才需要自己寫 `std::move`。

原書也提到另一種寫法：用 `swap` 把兩邊對調，來源拿到目標的舊資料。這在移動**賦值**時很常見（目標原本就有資料要處理），本篇範例只示範建構子。

> 📝 **筆者註記**：Listing 2.2 的 ❶ 註解寫 "A move-capable copy constructor"，但那一行就是普通的複製建構子；另外原書文字講到 move assignment operator，listing 裡卻沒有寫出來。完整的 big 5 寫法見 Mistake 47、54。

### 4.4 實測：64 MiB 的資料，複製 vs 移動

為了看出差距，把 `TextSection` 換成 64 MiB 的 `std::vector<char>`，只計時「建構」那一步（釋放記憶體放在計時外）：

```cpp
// notes/ch02/code/m001-copy-vs-move.cpp（節錄）
Page* p2 = nullptr;
// 左值 -> 選到 Page(const Page&)
double t_copy = ms([&] { p2 = new Page(p1); });
Page* p3 = nullptr;
// std::move 轉成右值 -> 選到 Page(Page&&)
double t_move = ms([&] { p3 = new Page(std::move(p1)); });
```

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g m001-copy-vs-move.cpp -o m && ./m   # g++ 11.4，連跑 3 次結果一致
p1.body          = 0x56018b8f7eb0
copy:   21.053 ms   p2.body = 0x56018b8f8f00（新的一塊），p1 還在：0x56018b8f7eb0
move:    0.001 ms   p3.body = 0x56018b8f7eb0（就是 p1 原本那塊），p1 被清空：(nil)
```

兩件事一目了然：
- **時間**：複製 21 ms，移動 0.001 ms（量不太到），差了四個數量級以上；資料越大差越多。
- **位址**：移動後 `p3.body` 跟 `p1` 原本的位址**一模一樣**，證明資料完全沒搬；`p1.body` 變成 `nil`，就是 Solution 說的「把來源清空」。

### 4.5 筆者補充：move 建構子要標 `noexcept`

*(筆者補充)* 原書沒提，但實務上很常撞到：`std::vector` 擴容時要把舊元素搬到新記憶體。如果元素的移動建構子**沒有** `noexcept`，`vector` 為了「搬到一半丟例外時還能復原」，會**改用複製**。

```cpp
// notes/ch02/code/m001-noexcept-vector.cpp（節錄）
template <bool NoExcept>
struct Item {
    Item() = default;
    Item(const Item&) { ++copies; }
    // noexcept(false) 時，vector 擴容不敢用它
    Item(Item&&) noexcept(NoExcept) { ++moves; }
};
```

```text
$ g++ -std=c++20 -Wall -Wextra m001-noexcept-vector.cpp -o n && ./n   # g++ 11.4，push 1000 個元素
Item(Item&&)           擴容時 copy=1023  move=   0
Item(Item&&) noexcept  擴容時 copy=   0  move=1023
```

所以 Listing 2.2 的 `Page(Page&& o)` 實務上要寫成 `Page(Page&& o) noexcept`。這個規則來自 `std::move_if_noexcept`（C++11），屬於標準函式庫的保證，不是 GCC 的特例。

另外，如果類別只是要「獨佔一塊 heap」，最簡單的做法是根本不寫 big 5：把 `TextSection* body` 換成 `std::unique_ptr<TextSection>`，編譯器自動產生的移動建構子就是對的，而且自動禁止複製（見 Mistake 8）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 移動語意（move semantics） | 把資源的所有權從一個物件交給另一個，不複製資料 |
| 左值（lvalue） | 有名字、之後還能用的值；複製建構子接它 |
| 右值（rvalue） | 暫時的、用完就丟的值；移動建構子接它 |
| 右值參考（rvalue reference） | `T&&`，只能綁到右值的參考 |
| `std::move` | 把左值轉成右值的轉型，本身不搬任何東西 |
| 獨佔所有權（exclusive ownership） | 同一時間只有一個物件負責釋放這個資源 |
| 深複製（deep copy） | 連指標指向的資料一起複製一份（見 Mistake 55） |
| big 3／big 5 | 解構子＋複製建構子＋複製賦值（＋移動建構子＋移動賦值） |
| `noexcept` | 宣告函式不丟例外；`vector` 靠它決定擴容時能不能用移動 |

---

## 6. 重點整理

**原書 Recommendations**
- 資料獨佔、要交出去，就**移動不要複製**：加上移動建構子與移動賦值。
- 把 **big 3 擴充成 big 5**。

**筆者實務補充**
- **`std::move` 不會搬東西**，它只是把左值「蓋章」成右值，真正搬的是移動建構子。
- 移動完一定要**把來源清空**（設 `nullptr`），不然兩邊解構會 delete 同一塊。
- 移動建構子記得標 **`noexcept`**，不然放進 `vector` 擴容時還是在複製。俗話：搬家要先保證不會半路翻車，人家才敢讓你搬。

- **See also**：[Mistake 47](../ch07/m047-failing-to-code-the-big-3.md)（big 3）、[Mistake 54](../ch08/m054-mistaking-operator-and-copy-constructor-semantics.md)（保持複製／移動的語意）、[Mistake 62](../ch09/m062-allowing-duplication-of-unique-objects.md)（獨佔物件被複製）、[Mistake 8](m008-not-using-uniqueptrs-for-exclusive-ownership.md)（`unique_ptr`）。
- **所以呢**：移動語意解決了「交接很貴」；下一篇 [Mistake 2](m002-using-empty-exception-specifications.md) 講的 `noexcept`，正好就是讓移動真正被用上的那個關鍵字。
