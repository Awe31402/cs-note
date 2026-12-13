# Mistake 8：獨佔的資源沒有用 `unique_ptr`（Not using unique_ptrs for exclusive ownership）

> 原書：Ch2 §2.8（Part 1 Modern C++ ／ 第 2 章 Better modern C++: Classes and types）｜分類：正確性（並增進可讀性）｜最低標準：C++11（`make_unique` 要 C++14）

用 raw pointer 管理「只能有一個主人」的資源時，指標一被複製，就有兩個人都以為自己是主人，兩個都 `delete` 就是未定義行為。自己寫 RAII 類別可以解決，但每種資源都要寫一個。`std::unique_ptr` 是現成的獨佔所有權工具：不能複製、只能移動，離開範圍時自動釋放，而且跟 raw pointer 一樣大。

---

## 1. 基本概念

> "Exclusive ownership of dynamic resources is essential to keep track of unique resources. Such resources cannot be copied because doing so would leave the source and the target representing the single resource." — Ch2 §2.8 Mistake 8 / Problem

| 工具 | 所有權 | 能複製？ | 能移動？ | 陣列？ | 標準 |
| --- | --- | --- | --- | --- | --- |
| raw pointer `T*` | 看不出來（靠約定） | 能（危險） | — | 能（要記得 `delete[]`） | C++98 |
| `std::auto_ptr<T>` | 獨佔 | 「複製」其實是**偷偷搬走** | — | 不能 | C++98；C++11 淘汰；C++17 移除 |
| `std::unique_ptr<T>` | 獨佔 | **不能**（編譯錯誤） | 能（`std::move`） | 能：`unique_ptr<T[]>` | C++11 |
| `std::shared_ptr<T>` | 共享（參考計數） | 能 | 能 | C++17 起能 | C++11（見 Mistake 9） |

> "The std::make_unique function template (see listing 2.16) is preferred to using new. It has more exception safety, is more straightforward, avoids raw pointers, and is more performant—sometimes, you can have it all!" — Ch2 §2.8 Mistake 8 / Solution

---

## 2. 錯誤長什麼樣（全景）

![交出所有權：複製 raw pointer vs 移動 unique_ptr](figs/m008-ownership.png)

上半部是原書的錯誤：`Buffer* b2 = b1;` 只複製了**指標**，heap 上的 `Buffer` 還是只有一個，但現在有兩個「主人」。下半部是修正：`std::move` 把所有權交給 `b2`，`b1` 變成 `nullptr`，想複製則根本編不過。

**怎麼認出來**：

| 特徵 | 例子 |
| --- | --- |
| `new` 出來的指標存在 raw pointer 裡 | `Buffer* b1 = new Buffer();` |
| 同一個指標被指定給第二個變數 | `Buffer* b2 = b1;` |
| `delete` 前先檢查不是空的 | `if (b1) delete b1;`（檢查擋不住 double delete，`delete nullptr` 本來就安全） |
| 類別裡有 `T* data` ＋ 手寫解構子 `delete[] data` | Listing 2.15 的 `Buffer` |
| 還在用 `std::auto_ptr` | 舊程式碼 |

### 2.1 相關語言規則地圖

```text
C++98  auto_ptr                        ---- 第一次嘗試，「複製」會偷偷搬走
C++11  unique_ptr、移動語意             ---- 本篇主角；所有權靠 std::move 轉移（Mistake 1）
C++11  auto_ptr 淘汰
C++14  make_unique                      ---- Listing 2.16 用到；C++11 只能 unique_ptr<T>(new T)
C++17  auto_ptr 從標準移除（libstdc++ 仍保留並警告，見 4.4）
C++20  make_unique_for_overwrite        ---- 不做初始化的版本
```

---

## 3. 判斷與修正流程

入口：程式碼裡有 `new`，結果存在 raw pointer

```text
看到 T* p = new T(...) ->
    這個資源同一時間只有一個主人嗎？
        是 -> 改成 auto p = std::make_unique<T>(...)                 ## 4.3
            要交給別人？-> std::move(p)，之後 p 視為不能再用          ## 4.3、4.4
            是陣列？-> std::make_unique<T[]>(n)                      ## 4.3
            類別成員是 T* ＋ 手寫解構子？-> 成員改 unique_ptr，刪掉解構子
        不是，好幾個人共用 -> shared_ptr                             ## Mistake 9
    程式碼裡已經有兩個 raw pointer 指著它？（重點關注）              ## 4.1、4.2
        -> 兩邊都 delete 就是 double delete（未定義行為）
    還在用 auto_ptr？-> 換成 unique_ptr                             ## 4.4、Mistake 78
```

---

## 4. 詳細分析

### 4.1 Problem：複製指標，同一塊釋放兩次（Listing 2.15）

> "The first delete will work properly, but the second one takes the program into the fantasy land of undefined behavior where anything can happen—plead with the compiler for a crash." — Ch2 §2.8 Mistake 8 / Problem

⚠ 錯誤示範（原書 Listing 2.15，註解是筆者加的）：

```cpp
// notes/ch02/code/m008-listing-2-15.cpp
struct Buffer {
private:
    int* data;
public:
    Buffer() : data(new int[10]) {}
    ~Buffer() { delete[] data; }
};
int main() {
    Buffer* b1 = new Buffer();
    // 複製指標：兩個人都以為自己是主人
    Buffer* b2 = b1;
    if (b1)
        delete b1;
    // b2 不是 nullptr（它還存著舊位址），這個檢查擋不住
    if (b2)
        delete b2;
}
```

原書要讀者想像這幾行之間隔了很多程式碼：在真實專案裡，「誰負責 delete」很難一眼看出來。

### 4.2 Analysis：想轉移所有權，結果變成共享

> "Since the pointer is copied, it becomes shared, not exclusive. The fact that the original owner b1 deletes the resource seems sensible but overlooks the attempted ownership transfer." — Ch2 §2.8 Mistake 8 / Analysis

本機實測，原書說的「Twilight Zone」長這樣：

```text
$ g++ -std=c++20 m008-listing-2-15.cpp -o b && ./b      # g++ 11.4，一般編譯
Segmentation fault (core dumped)                         ← 這次運氣好，當掉了

$ g++ -std=c++20 -g -fsanitize=address m008-listing-2-15.cpp -o a && ./a
==37134==ERROR: AddressSanitizer: heap-use-after-free on address 0x502000000010 …
    #1 … in main m008-listing-2-15.cpp:15        ← 第二次 delete b2
    #1 … in main m008-listing-2-15.cpp:13        ← 第一次 delete b1 時釋放的
```

ASan 報的是 heap-use-after-free 而不是 double-free：第二次 `delete b2` 會先跑 `~Buffer()`，去讀已經被釋放的 `data` 成員，在真正釋放之前就先踩到了。

原書也指出，`Buffer` 本身的設計是合理的（它用 RAII 管理自己的陣列），錯的是**外面管 `Buffer*` 的方式**。

### 4.3 Solution：`unique_ptr` ＋ `make_unique` ＋ `std::move`（Listing 2.16）

> "Modern C++ has provided the std::unique_ptr for exclusive ownership. This template is well-designed and will work as expected under all conditions." — Ch2 §2.8 Mistake 8 / Solution

```cpp
// 原書 Listing 2.16（註解是筆者加的）
struct Buffer {
private:
    // 陣列版 unique_ptr：解構時自動 delete[]
    std::unique_ptr<int[]> data;
public:
    Buffer() : data(std::make_unique<int[]>(10)) {}
    // 不用寫解構子了
};
int main() {
    // 單一物件版，用 make_unique 建立，不寫 new
    auto b1 = std::make_unique<Buffer>();
    // 轉移所有權：b1 交出去，b2 接手
    auto b2 = std::move(b1);
}   // b2 離開範圍：Buffer 釋放一次，裡面的陣列也釋放一次
```

兩層都換掉了：`Buffer` 內部的 `int*` 換成 `unique_ptr<int[]>`（不用手寫解構子），外面的 `Buffer*` 換成 `unique_ptr<Buffer>`。

> "It’s better, I think, to consider a moved-from entity inaccessible and unusable. This approach is much easier to reason about." — Ch2 §2.8 Mistake 8 / Solution

對 `unique_ptr` 來說，移動後的來源保證是 `nullptr`（4.4 實測）；但對一般類別，標準只保證「有效但未指定的狀態」，所以原書建議一律把移動過的變數當成不能再用。

> 📝 **筆者註記**：
> - 原書 Recommendation 2 說 "an assignment will transfer the resource"。`unique_ptr` 的**複製**賦值是被刪除的，`b1 = b2;` 會編譯錯誤；要寫 `b1 = std::move(b2);` 才是轉移（4.4 實測）。
> - 「`make_unique` 比較快」這點對 `unique_ptr` 不太成立：`make_unique<T>(…)` 做的就是 `new T(…)`，效能一樣。真正有效能差異的是 `make_shared`（一次配置物件和控制區塊，見 Mistake 9）。`make_unique` 的好處是不寫 `new`、以及在 C++17 之前的例外安全。

### 4.4 實測

```cpp
// notes/ch02/code/m008-unique-ptr.cpp（節錄）
std::printf("sizeof(Buffer*)=%zu  sizeof(unique_ptr<Buffer>)=%zu\n",
            sizeof(Buffer*), sizeof(std::unique_ptr<Buffer>));
auto b1 = std::make_unique<Buffer>();
auto b2 = std::move(b1);
#ifdef COPY
auto b3 = b2;     // 複製
b1 = b2;          // 複製賦值
#endif
```

```text
$ g++ -std=c++20 -Wall -Wextra -g -fsanitize=address m008-unique-ptr.cpp -o u && ./u     # g++ 11.4
sizeof(Buffer*)=8  sizeof(unique_ptr<Buffer>)=8      ← 沒有額外的空間成本
move 前：b1=0x502000000010
move 後：b1=(nil)  b2=0x502000000010                 ← 所有權換手，b1 變空
                                                     ← ASan 沒有任何報告：沒洩漏、沒重複釋放

$ g++ -std=c++20 -DCOPY m008-unique-ptr.cpp
error: use of deleted function ‘std::unique_ptr<…>::unique_ptr(const std::unique_ptr<…>&)’
error: use of deleted function ‘std::unique_ptr<…>& std::unique_ptr<…>::operator=(const std::unique_ptr<…>&)’
```

`auto_ptr` 的現況：

```text
$ g++ -std=c++17 -Wall m008-auto-ptr.cpp      # g++ 11.4
warning: ‘template<class> class std::auto_ptr’ is deprecated: use 'std::unique_ptr' instead [-Wdeprecated-declarations]
```

原書說 `auto_ptr` 已被刪除，從**標準**來看沒錯（C++17 移除），但 libstdc++ 為了相容舊程式還留著，只給警告；clang++ 14 用同一套 libstdc++，`-std=c++17` 也編得過。不要以為「編得過就是可以用」。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 獨佔所有權（exclusive ownership） | 資源同一時間只有一個主人負責釋放 |
| `std::unique_ptr` | 獨佔所有權的智慧指標，不能複製、只能移動 |
| `std::make_unique` | 建立物件並包進 `unique_ptr` 的函式（C++14） |
| `std::auto_ptr` | C++98 的獨佔智慧指標，「複製」會偷偷轉移，已移除 |
| double delete | 同一塊記憶體釋放兩次，未定義行為 |
| RAII | 資源在建構時取得、解構時釋放（見 Mistake 77） |
| moved-from 狀態 | 被移動過的物件的狀態；`unique_ptr` 保證是空的 |

---

## 6. 重點整理

**原書 Recommendations**
- 動態資源不要用 raw pointer；除了共享的資源，一律用 `unique_ptr`。
- 獨佔的資源用 `unique_ptr`，轉移後來源不能再用（要寫 `std::move`）。
- 優先用 `unique_ptr`：它比 `shared_ptr` 簡單又省。

**筆者實務補充**
- `unique_ptr` 跟 raw pointer 一樣大（本機都是 8 bytes），沒有理由為了效能用 raw pointer 管資源。
- 陣列用 `unique_ptr<T[]>`，它會用 `delete[]`；類別成員換成 `unique_ptr` 之後，手寫的解構子通常可以整個刪掉。俗話：東西只有一份，鑰匙就只能有一把。

- **See also**：[Mistake 9](m009-not-using-sharedptrs-for-shared-ownership.md)（共享所有權）、[Mistake 1](m001-failing-to-use-move-semantics.md)（移動語意）、[Mistake 76](../ch10/m076-allowing-resource-leaks-when-using-exceptions.md)、[Mistake 77](../ch10/m077-failing-to-use-the-raii-pattern.md)（RAII）、[Mistake 78](../ch10/m078-using-raw-pointers-to-resources.md)（raw pointer 與 `auto_ptr` 的問題）。
- **所以呢**：一個主人用 `unique_ptr`；下一篇 [Mistake 9](m009-not-using-sharedptrs-for-shared-ownership.md) 處理「好幾個主人共用一份資源」的情況。
