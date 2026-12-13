# Mistake 47：沒有寫 Big 3（Failing to code the big 3）

> 原書：Ch7 §7.6（Part 3 Classic (premodern) C++ ／ 第 7 章 Establishing the class invariant）｜分類：正確性｜最低標準：C++98；Big 5、`std::unique_ptr` 要 C++11

一個 wiki `Page` 類別用指標指著自己的內文 `body`（放在 heap）。開發者加了複製建構子，卻只複製指標：兩頁共用同一份內文，改一頁另一頁跟著變；又沒寫解構子，內文永遠不釋放。只要類別自己管理動態資源，**複製建構子、複製指定、解構子**這三個（Big 3）就要一起寫；C++11 再加兩個搬移函式，變成 Big 5。實測還發現原書的三個 Listing 各有問題：Listing 7.8 少一個 `}` 編不過，三個 Listing 的 `main` 都漏掉 headers，Listing 7.9 複製被搬空的物件會解參考空指標。

---

## 1. 基本概念

> "The big 3—copy constructor, copy assignment operator, and destructor—are available in every version of C++ and should always be coded when dynamic resources are being used." — Ch7 §7.6 Mistake 47

| 成員 | 什麼時候呼叫 | 起點 | 要做的事 |
| --- | --- | --- | --- |
| 複製建構子 `T(const T&)` | `T b = a;`、傳值 | 一塊生記憶體（垃圾值） | 配置新資源，複製內容（深複製） |
| 複製指定 `T& operator=(const T&)` | `b = a;`（b 已存在） | 一個已經建好的物件 | 處理自我指定、處理舊資源，再深複製 |
| 解構子 `~T()` | 離開作用域、`delete` | 建好的物件 | 釋放資源 |
| 搬移建構子 `T(T&&)`（C++11） | `T b = std::move(a);` | 生記憶體 | 拿走來源的資源，把來源清成安全狀態 |
| 搬移指定 `T& operator=(T&&)`（C++11） | `b = std::move(a);` | 已建好的物件 | 釋放舊資源，拿走來源的資源 |

- **淺複製（shallow copy）**：只複製指標的值，兩個物件指向同一塊資源。編譯器自動產生的複製函式就是逐成員複製，所以對指標來說是淺複製。
- **深複製（deep copy）**：配置一塊新的資源，把內容複製過去。
- 資源不只記憶體，還有檔案、socket、資料庫連線；原書說這類錯誤會影響到程式以外的系統。

---

## 2. 錯誤長什麼樣（全景）

![淺複製、Big 3、Big 5 的記憶體圖](figs/m047-big3-memory.png)

第 1 列：兩個 `Page` 的 `body` 都指向同一塊 heap。第 2 列：Big 3 深複製，各自一塊。第 3 列：搬移後，`m2` 接手原本那塊，`m1` 變成空指標。

**怎麼認出來**：
- 類別有裸指標成員，而且建構子裡有 `new`。
- 寫了解構子 `delete`，卻沒寫複製建構子或複製指定（只寫一半最危險：重複釋放）。
- 複製建構子裡出現 `ptr(o.ptr)`：只複製了指標。
- `operator=` 沒有處理 `this == &o`，或先 `delete` 再 `new`（`new` 丟例外時物件就壞了）。

### 2.1 相關語言規則地圖

```text
C++98  Big 3：複製建構子、複製指定、解構子；編譯器自動產生的是逐成員（淺）複製
C++11  Big 5：加搬移建構子、搬移指定；= default、= delete；std::unique_ptr、std::shared_ptr
C++11  有自訂解構子或複製函式時，不會自動產生搬移函式（改用複製）
C++14  std::make_unique、std::exchange
Rule of 0：成員都是會自己管理的型別（string、vector、unique_ptr），五個都不用寫
```

---

## 3. 判斷與修正流程

入口：類別有資源成員（裸指標、檔案代號、socket…）

```text
有資源成員 ->
    可以換成會自己管理的型別嗎？（string、vector、unique_ptr）
        可以 -> Rule of 0：五個都不寫                              ## 4.4
    不行，要自己管 ->
        資源要共用還是獨佔？（headers 共用、body 獨佔）            ## 4.2
        複製建構子：獨佔的資源要深複製                              ## 4.3
        複製指定：自我指定、先配置新的再釋放舊的                    ## 4.4
        解構子：釋放獨佔的資源                                      ## 4.3
        C++11：搬移函式 noexcept，來源清成安全狀態                  ## 4.4
        不想讓人複製？-> = delete
```

---

## 4. 詳細分析

### 4.1 Problem：複製建構子共用了內文（Listing 7.7）

> "Unfortunately, the developer did not remember to add the copy assignment operator code." — Ch7 §7.6 Mistake 47 / Problem

```cpp
// 原書 Listing 7.7（⚠ 錯誤示範；註解是筆者加的）
class TextSection {
    // assume a clever implementation
};
class Page {
private:
    // 動態資源
    TextSection* headers;
    TextSection* body;
public:
    Page(TextSection* h) : headers(h), body(new TextSection()) {}
    // 只複製指標：兩個物件用同一個 body
    Page(const Page& o) : headers(o.headers), body(o.body) {}
    // 只有宣告，沒有定義
    Page& operator=(const Page&);
};
int main() {
    Page p1(new TextSection());
    Page p2 = p1;
    return 0;
}
```

### 4.2 Analysis：共用、洩漏、半套

> "The headers can be shared, since they are company mandated and not changeable. The body being shared is a problem." — Ch7 §7.6 Mistake 47 / Analysis

> "Copy constructors assume the new instance uses raw memory (filled with garbage values)." — Ch7 §7.6 Mistake 47 / Analysis

- 複製出來的頁面會改內文，因為 `body` 是共用的，原本那頁也跟著變。
- 沒有解構子：`Page` 消失後，heap 上的 `body` 沒人能找到，記憶體洩漏。
- 補了複製建構子和解構子，就一定也要補複製指定；複製指定要先把舊的 `body` 處理掉，才能深複製。

### 4.3 Solution：Big 3（Listing 7.8）和 Big 5（Listing 7.9）

> "This coordination of resources across the big 3 prevents resource leaks, often in the form of memory leaks." — Ch7 §7.6 Mistake 47 / Solution

```cpp
// 原書 Listing 7.8（註解是筆者加的）
class Page {
private:
    TextSection* headers;
    TextSection* body;
public:
    Page(TextSection* h) : headers(h), body(new TextSection()) {}
    // 深複製：配置新的 TextSection
    Page(const Page& o) : headers(o.headers), body(new TextSection(*(o.body))) {}
    Page& operator=(const Page&);
    ~Page() { delete body; }
};
Page& Page::operator=(const Page& o) {
    if (this == &o)
        return *this;
    headers = o.headers;
    delete body;
    body = new TextSection(*(o.body));
    return *this;
// ⚠ 原書這裡少了右大括號 }
int main() {
    Page p1(new TextSection());
    Page p2 = p1;
    return 0;
}
```

> "Modern C++ changes the verbiage from the big 3 to the big 5." — Ch7 §7.6 Mistake 47 / Solution

```cpp
// 原書 Listing 7.9（註解是筆者加的）
class Page {
private:
    TextSection* headers;
    std::unique_ptr<TextSection> body;
public:
    Page(TextSection* h) : headers(h),
body(std::make_unique<TextSection>()) {}
    Page(const Page& o) : headers(o.headers),
body(std::make_unique<TextSection>(*o.body)) {}
    Page& operator=(const Page& o) {
        headers = o.headers;
        body = std::make_unique<TextSection>(*o.body);
        return *this;
    }
    // 搬移交給編譯器
    Page(Page&&) = default;
    Page &operator=(Page&&) = default;
};
```

> 📝 **筆者註記**：
> - **Listing 7.8 編不過**：`operator=` 少了結尾的 `}`。g++ 報 `error: a function-definition is not allowed here before ‘{’ token`，指向 `main`。
> - **三個 Listing 的 `main` 都會洩漏 headers**：`Page p1(new TextSection());` 配置的 headers 沒有人負責釋放（`Page` 只 `delete body`）。原書說 headers 是共用的，那就該用 `std::shared_ptr<const TextSection>`，或由外面的物件擁有、`Page` 只存指標。ASan 實測 Listing 7.8、7.9 都報 `1 byte(s) leaked in 1 allocation(s)`（空類別大小 1）。
> - **Listing 7.8 的 `operator=` 先 `delete` 再 `new`**：`new` 丟例外時，`body` 已經是懸空指標，解構子會再 `delete` 一次。先 `new` 到暫存變數、成功後再 `delete` 舊的，或用 copy-and-swap。Listing 7.9 用 `unique_ptr` 就自動做對了（先建新的，再換掉舊的）。
> - **Listing 7.9 的被搬空物件不能複製**：`= default` 的搬移讓來源的 `body` 變成 `nullptr`；之後再複製它，`*o.body` 會解參考空指標。UBSan 報 `runtime error: reference binding to null pointer of type 'struct TextSection'`（4.4）。這正是原書 Recommendations 第三點「被搬空的物件要中和」想提醒的，但 Listing 7.9 自己沒做到。
> - 原書 Listing 7.9 少了 `#include <memory>`。

### 4.4 實測

*(筆者補充)* 錯誤示範（`notes/ch07/code/m047-shallow-leak.cpp`：Listing 7.7 加上真的內容和 `setBody`；`m047-double-free.cpp`：只補解構子的半套版本）：

```text
$ g++ -std=c++20 -Wall -Wextra m047-shallow-leak.cpp -o x && ./x       # g++ 11.4，零警告
p1 body = Page 2 edited
p2 body = Page 2 edited
$ g++ -std=c++20 -g -fsanitize=address m047-shallow-leak.cpp -o x && ./x
==56879==ERROR: LeakSanitizer: detected memory leaks
Direct leak of 32 byte(s) in 1 object(s) allocated from:
    #1 ... in Page::Page(TextSection*, std::__cxx11::basic_string<...>) m047-shallow-leak.cpp:16

$ g++ -std=c++20 m047-double-free.cpp -o x && ./x; echo "exit=$?"
Segmentation fault (core dumped)
exit=139
$ g++ -std=c++20 -g -fsanitize=address m047-double-free.cpp -o x && ./x
==56870==ERROR: AddressSanitizer: heap-use-after-free on address 0x503000000070 ...
```

原書 Listing 原樣（`m047-listing-7-8.cpp`、`m047-listing-7-9.cpp`）：

```text
$ g++ -std=c++20 m047-listing-7-8.cpp -o x
m047-listing-7-8.cpp:27:12: error: a function-definition is not allowed here before ‘{’ token
m047-listing-7-8.cpp:31:2: error: expected ‘}’ at end of input
$ g++ -std=c++20 -g -fsanitize=address -DFIX_BRACE m047-listing-7-8.cpp -o x && ./x
SUMMARY: AddressSanitizer: 1 byte(s) leaked in 1 allocation(s).

$ g++ -std=c++20 -g -fsanitize=address,undefined m047-listing-7-9.cpp -o x && ./x
SUMMARY: AddressSanitizer: 1 byte(s) leaked in 1 allocation(s).
$ g++ -std=c++20 -g -fsanitize=address,undefined -DCOPY_MOVED m047-listing-7-9.cpp -o x && ./x
m047-listing-7-9.cpp:16:1: runtime error: reference binding to null pointer of type 'struct TextSection'
```

正確示範 `m047-big3-big5-rule0.cpp`（三個 namespace：`big3` 先配置再釋放、`big5` 加 `noexcept` 搬移並把來源清成 `nullptr`、`rule0` 用 `shared_ptr<const TextSection>` 共用 headers、`TextSection` 值成員當 body）：

```cpp
// big5 的搬移建構子（節錄）
Page(Page&& o) noexcept
    : headers(o.headers), body(std::exchange(o.body, nullptr)) {
    o.headers = nullptr;
}
// rule0：五個特殊成員都不寫
std::shared_ptr<const TextSection> headers;
TextSection body;
```

```text
$ g++ -std=c++20 -Wall -Wextra m047-big3-big5-rule0.cpp -o x && ./x    # 零警告
=== 1. Classic Big 3 ===
p1=Page 1, p2=Page 2 edited, p3=Page 2 edited

=== 2. Modern Big 5 (noexcept move) ===
is_nothrow_move_constructible = true
after move: m1=<moved-from>, m2=Move source

=== 3. Modern Rule of 0 ===
header=ACME Shared Header, r2=Rule0 clone, r3=Rule0 original, nothrow_move=true
```

1. **淺複製**：改 p2 的內文，p1 也變成 `Page 2 edited`；沒有解構子，LSan 抓到 32 bytes 洩漏。
2. **半套（只補解構子）**：兩個物件 `delete` 同一塊，一般執行就 segfault（exit 139），ASan 報 `heap-use-after-free`。
3. **Big 3**：`p1` 保持 `Page 1`，複製出來的頁各自獨立。
4. **Big 5**：`noexcept` 讓 `std::vector` 擴容時敢用搬移（[Mistake 1](../ch02/m001-failing-to-use-move-semantics.md)）；被搬空的 `m1` 顯示 `<moved-from>`，不會當掉。
5. **Rule of 0**：不寫任何特殊成員，複製、搬移、解構都對，`nothrow_move=true`。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| Big 3（Rule of Three） | 複製建構子、複製指定、解構子；要寫一個就三個都寫 |
| Big 5（Rule of Five） | Big 3 加搬移建構子、搬移指定（C++11） |
| Rule of 0 | 成員都會自己管理資源，五個特殊成員都不用寫 |
| 淺複製／深複製 | 只複製指標／配置新資源並複製內容 |
| 自我指定（self-assignment） | `a = a;`；沒處理時可能先釋放了自己要複製的東西 |
| 被搬空的物件（moved-from object） | 被 `std::move` 拿走資源後的來源，只保證能解構、能重新指定 |
| copy-and-swap | 複製指定的寫法：先複製一份暫存，再和 `*this` 交換，例外安全 |
| RAII | 資源跟著物件的生命週期：建構時取得，解構時釋放 |

---

## 6. 重點整理

**原書 Recommendations**
- 類別只要用到動態資源，就一定要寫 Big 3：解構子、複製建構子、複製指定。
- 記得：建構子是初始化生記憶體；指定運算子是更新一個已經建好的物件，要妥善處理現有的資源。
- 被搬空的物件要中和，在正確重新初始化之前不能再用。

**筆者實務補充**
- 能用 Rule of 0 就用：`std::string`、`std::vector`、`std::unique_ptr`、`std::shared_ptr` 管資源，自己一個特殊成員都不寫。
- 一定要自己管時：複製指定「先配置新的，再釋放舊的」；搬移函式加 `noexcept`；被搬空的物件要能安全解構和複製（或者讓複製它變成明確的前置條件）。
- 原書的 Listing 7.8 少一個 `}`、三個 `main` 都漏掉 headers，Listing 7.9 複製被搬空的物件會解參考空指標。用 ASan／UBSan 跑一次就看得到。
- 俗話：誰 `new` 的誰負責 `delete`；說不清楚誰負責，就交給智慧指標。

- **See also**：[Mistake 1](../ch02/m001-failing-to-use-move-semantics.md)（Big 5 多出來的兩個）、[Mistake 46](m046-not-establishing-a-basis-for-methods.md)（減少函式數量和重複）、[Mistake 55](../ch08/m055-misunderstanding-shallow-and-deep-copy-semantics.md)（淺複製和深複製）、[Mistake 77](../ch10/m077-failing-to-use-the-raii-pattern.md)（RAII）。
- **所以呢**：下一篇 [Mistake 48](m048-using-inheritance-just-for-code-reuse.md)：繼承應該表示「是一種」，不是為了少寫幾行程式碼。
