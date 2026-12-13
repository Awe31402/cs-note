# Mistake 78：用裸指標管理動態資源（Using raw pointers to resources）

> 原書：Ch10 §10.6（Part 3 Classic (premodern) C++ ／ 第 10 章 Exceptions and resources）｜分類：正確性與有效性（correctness and effectiveness）｜最低標準：C++98（`boost::scoped_ptr`；現代標準解 `std::unique_ptr` 為 C++11／`std::make_unique` 為 C++14）

直接用裸指標（raw pointer）管理動態配置的物件，不只得在正常路徑與每個 `catch` 分支重複寫滿 `delete`、把寶貴精力耗在繁瑣的善後程式碼上，任何一處提早返回或新增例外點都可能漏刪而洩漏記憶體；改用智慧指標（smart pointer）把通用 RAII 交給編譯器處理，就能讓資源在所有路徑下自動安全回收。

---

## 1. 基本概念

- **擁有權裸指標 vs 非擁有觀察指標**：裸指標本身沒有錯，錯的是拿裸指標來**擁有（own）並負責釋放**動態資源。現代 C++ 的準則是：資源生命週期交給智慧指標管理，裸指標只保留給「不負責 `delete` 的非擁有觀察者（non-owning observer）」或與 C API 互動。
- **通用 RAII 智慧指標**：上一篇 Mistake 77 的 RAII 概念非常強大，但若每種型別都要自己寫一個包裝類別成本太高；智慧指標透過樣板（template）把「取得指標、離開作用域自動 `delete`」抽象成可重用的通用 RAII 類別。
- **四種指標管理方式的完整對照** *(整合原書 Listing 10.10–10.12 與 Modern C++)*：

| 指標型別 | 適用標準 | 所有權與複製語意 | 支援 STL 容器？ | 支援動態陣列 `delete[]`？ | 狀態與建議 |
| --- | --- | --- | --- | --- | --- |
| 裸指標 `T*` | C++98 | 無語意約束，需手動在每條路徑 `delete` | 可放但不自動釋放 | 需人工區分 `delete`/`delete[]` | **禁止用來擁有資源** |
| `std::auto_ptr<T>` | C++98 | **複製時悄悄轉移所有權並把來源設為空** | **不可**（破壞可複製需求） | **不可**（只呼叫 `delete` → UB） | **C++11 棄用、C++17 移除，嚴禁使用** |
| `boost::scoped_ptr<T>` | C++98 + Boost | 嚴格獨佔、完全禁止複製與指派 | 不可（不可複製／移動） | 需改用 `boost::scoped_array` | 舊標準專案無法升級 C++11 時的可靠過渡解 |
| `std::unique_ptr<T>` | C++11（`make_unique` C++14） | 獨佔、禁止複製、支援明確 `std::move` 移轉 | **完全支援**（支援 move） | **完全支援**（`unique_ptr<T[]>`） | **現代 C++ 獨佔資源首選**（共享改用 `std::shared_ptr`） |

> "Managing dynamic and limited resources is difficult when the developer uses pointers and must manage them through all normal and error paths. The RAII pattern implemented in classes that handle management automatically is a huge step in addressing these complexities adequately. However, each time another resource needs to be managed, a new class must be developed." — Ch10 §10.6 Mistake 78 / 導言

---

## 2. 錯誤長什麼樣（全景）

![動態資源指標的演進比較](figs/m078-smart-ptr-evolution.png)

- **辨識特徵（code smell）**：
  - 函式開頭宣告一整排初始化為 `NULL`／`nullptr` 的裸指標（例如 `Student* sammy = NULL;`），只為了讓它們在 `try` 與 `catch` 外都能看得到。
  - 在 `catch` 區塊與函式結尾出現幾乎一模一樣的成排 `if (p) delete p;` 清理程式碼（重複樣板、極易漏刪）。
  - 舊程式碼庫中殘留 `std::auto_ptr<T>`，編譯時出現 `-Wdeprecated-declarations` 警告，或在嚴格 C++17／C++20 標準模式下直接編譯失敗（`'auto_ptr' is not a member of 'std'`）。
- **出事層級**：**維護期（maintainability）與執行期（runtime）**（裸指標容易在後續修改時因漏刪而洩漏記憶體；`std::auto_ptr` 則會在看似無害的複製或放進 STL 容器時把來源指標悄悄變空，導致執行期空指標解參考崩潰）。

### 2.1 相關語言規則地圖

```text
C++98  std::auto_ptr<T>                 ---- 初代智慧指標失敗設計：複製即轉移，C++11 棄用、C++17 移除
C++98  boost::scoped_ptr / shared_ptr   ---- 經典 C++ 時代成熟的 RAII 智慧指標（Modern C++ 智慧指標前身）
C++11  std::unique_ptr / shared_ptr     ---- 內建標準庫智慧指標，搭配移動語意（move semantics）取代裸指標（本篇目標）
C++14  std::make_unique<T>(...)         ---- 異常安全的工廠函式，避免程式碼中出現裸 new
```

---

## 3. 判斷與修正流程

入口：在 code review 看到函式內以裸指標搭配 `new`／`delete` 管理資源，或看到舊碼使用 `std::auto_ptr`。

```text
檢查專案使用的 C++ 標準與指標用途：
    這支裸指標只是「觀察」別人擁有的物件（絕不負責 delete）嗎？
        是 -> 保留裸指標（或改用參考 T& / const T&）即可
        否（擁有資源、需要負責釋放）->
            專案是否支援 C++11 及以上？
                是（Modern C++）->
                    資源需要共享所有權嗎？
                        需要 -> 改用 std::shared_ptr + std::make_shared       ## 4.3 / Mistake 9
                        獨佔 -> 改用 std::unique_ptr + std::make_unique       ## 4.3 / 4.4
                            需要轉移所有權？-> 明確使用 std::move(ptr)        ## 4.4 / 4.5
                否（受限於 C++98/03 無法升級）->
                    絕不可使用 std::auto_ptr（三大致命缺陷）                  ## 4.2 / 4.4
                    優先引入 Boost：獨佔用 boost::scoped_ptr，共享用 boost::shared_ptr  ## 4.3
```

---

## 4. 詳細分析

### 4.1 Problem：裸指標迫使正常與例外路徑重複清理（Listing 10.10）

> "The code is correct, but the developer spends too much time thinking about and writing code to manage the Student instances. Unfortunately, this time is valuable but directed toward something other than solving the problem." — Ch10 §10.6 Mistake 78 / Problem

原書 `Listing 10.10` 在 `main()` 中以三個裸指標配置 `Student` 物件，其中第三個 `Eugene` 因為 GPA 為 `-1` 會拋出 `std::invalid_argument`。為了確保不洩漏前兩個已建立的物件，開發者被迫在 `try` 外先宣告三個空指標，並在 `catch` 與正常路徑重複寫兩套清理程式碼：

```cpp
// ⚠ 維護性差／易錯示範（節錄自原書 Listing 10.10）
int main() {
    // 為了讓 catch 與正常路徑都能釋放，被迫提前宣告成 NULL
    Student* sammy = NULL;
    Student* ginny = NULL;
    Student* gene = NULL;
    try {
        sammy = new Student("Samuel", 3.75);
        ginny = new Student("Virginia", 3.8);
        gene = new Student("Eugene", -1); // 建構失敗拋例外
    } catch (const std::invalid_argument& ex) {
        std::cout << "exception caught\n";
        // 錯誤路徑清理（重複程式碼 #1）
        if (sammy) delete sammy;
        if (ginny) delete ginny;
        if (gene)  delete gene;
        std::exit(1);
    }
    // 正常路徑清理（重複程式碼 #2）
    if (sammy) delete sammy;
    if (ginny) delete ginny;
    if (gene)  delete gene;
    return 0;
}
```

短短三個物件，整段 `main()` 就有一半以上的篇幅都在做瑣碎的指標善後。只要日後再新增第四個物件、或中途加一條 `return`／另一種例外型別，幾乎必定漏寫 `delete`。

### 4.2 Analysis：為什麼不能用經典標準庫的 `std::auto_ptr`（Listing 10.11）

> "Listing 10.11 shows a straightforward approach using auto_ptr managed resources, but their limitations are so significant that, in general, they should not be used. The C++11 standard deprecated auto_ptr, and it was removed from the C++17 standard. This rapid deprecation and removal suggests something about the pernicious nature of these managed pointers and their users’ opinions of them." — Ch10 §10.6 Mistake 78 / Analysis

經典 C++98 曾試圖用 `std::auto_ptr` 解決裸指標問題（原書 `Listing 10.11`）：

```cpp
// ⚠ 歷史警示示範（節錄自原書 Listing 10.11：std::auto_ptr 已於 C++11 棄用、C++17 移除）
try {
    std::auto_ptr<Student> sammy(new Student("Samuel", 3.75));
    std::auto_ptr<Student> ginny(new Student("Virginia", 3.8));
    std::auto_ptr<Student> gene(new Student("Eugene", -1));
} catch (const std::invalid_argument& ex) {
    std::cout << "exception caught\n";
}
```

雖然表面上消除了手動 `delete`，但 `std::auto_ptr` 因為當年 C++98 還沒有移動語意（move semantics），留下了**三大致命缺陷**：
1. **破壞直覺的「假複製、真搶奪」**：寫下 `p2 = p1;` 時，它會把所有權偷走並將來源指標 `p1` 悄悄設成 `NULL`！閱讀者完全看不出這行複製會修改來源物件，後續存取 `p1` 立刻崩潰。
2. **無法安全放入 STL 容器**：標準庫容器（如 `std::vector`）與演算法（如 `std::sort`）要求元素複製後原本與複本等價；把 `auto_ptr` 塞進容器會導致元素在排序或擴容時莫名變成空指標。
3. **不支援陣列**：`~auto_ptr()` 內部固定呼叫 `delete` 而非 `delete[]`，拿它管理動態陣列會直接觸發未定義行為與資源洩漏。

### 4.3 Solution：改用 Boost 或 Modern C++ 智慧指標（Listing 10.12）

> "The code in listing 10.12 demonstrates the usage of the boost::scoped_ptr, whose semantics are exclusive ownership; for shared semantics, use boost::shared_ptr. These Boost pointers work as expected and address the failings of the inferior std::auto_ptr. These Boost pointers were the basis for modern C++ std::unique_ptr and std::shared_ptr. Use them with confidence!" — Ch10 §10.6 Mistake 78 / Solution

針對無法升級 C++11 的舊專案，原書 `Listing 10.12` 推薦使用 `boost::scoped_ptr`（獨佔且不可複製，需要共享則用 `boost::shared_ptr`）：

```cpp
// 原書 Listing 10.12（受限 C++98/03 時以 Boost 取代裸指標與 auto_ptr）
#include <boost/scoped_ptr.hpp>

int main() {
    try {
        boost::scoped_ptr<Student> sammy(new Student("Samuel", 3.75));
        boost::scoped_ptr<Student> ginny(new Student("Virginia", 3.8));
        // 建構失敗拋出例外時，堆疊展開自動依反序釋放 ginny 與 sammy
        boost::scoped_ptr<Student> gene(new Student("Eugene", -1));
    } catch (const std::invalid_argument& ex) {
        std::cout << "exception caught\n";
    }
    return 0;
}
```

而在 **Modern C++（C++11／C++14 以上）**，標準庫 `<memory>` 已直接內建更強大的 `std::unique_ptr` 與 `std::shared_ptr`，不需任何第三方依賴：

```cpp
// Modern C++ 首選寫法（C++14 std::make_unique）
auto sammy = std::make_unique<Student>("Samuel", 3.75);
auto ginny = std::make_unique<Student>("Virginia", 3.8);
// 需要轉移獨佔所有權時，必須顯式呼叫 std::move（無法不小心隱式複製）
std::unique_ptr<Student> movedSammy = std::move(sammy);
```

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0`（含 Boost 1.74）實際編譯執行（完整程式碼見 [`notes/ch10/code/m078-raw-vs-smart.cpp`](code/m078-raw-vs-smart.cpp) 與 [`notes/ch10/code/m078-autoptr-pitfall.cpp`](code/m078-autoptr-pitfall.cpp)）。

**1. 裸指標 vs `boost::scoped_ptr` vs `std::unique_ptr`（開啟 ASan／LSan）：全部 0 洩漏，智慧指標自動依反序解構**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch10/code/m078-raw-vs-smart.cpp -o /tmp/m078-smart && /tmp/m078-smart
=== 1. 裸指標（Listing 10.10 模式：正常與例外路徑重複清理）===
  +Student(Samuel, 3.75)
  +Student(Virginia, 3.8)
  exception caught: gpa is negative
  ~Student(Samuel)
  ~Student(Virginia)

=== 2. Classic C++ + Boost：boost::scoped_ptr（Listing 10.12）===
  +Student(Samuel, 3.75)
  +Student(Virginia, 3.8)
  ~Student(Virginia)
  ~Student(Samuel)
  exception caught: gpa is negative

=== 3. Modern C++：std::unique_ptr + std::make_unique ===
  +Student(Samuel, 3.75)
  +Student(Virginia, 3.8)
  sammy after move is nullptr
  ~Student(Samuel)
  ~Student(Virginia)
  exception caught: gpa is negative
```

（注意第 3 段因 `movedSammy` 比 `ginny` 晚宣告，堆疊展開先解構 `movedSammy`（`Samuel`）再解構 `ginny`（`Virginia`），精準對應宣告反序。）

**2. `std::auto_ptr` 實測（`-std=c++14` 警告＋來源指標被悄悄清空；嚴格 C++20 下已移除）**

```text
$ g++ -std=c++14 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch10/code/m078-autoptr-pitfall.cpp -o /tmp/m078-ap14 && /tmp/m078-ap14
notes/ch10/code/m078-autoptr-pitfall.cpp:19:10: warning: ‘template<class> class std::auto_ptr’ is deprecated: use 'std::unique_ptr' instead [-Wdeprecated-declarations]
notes/ch10/code/m078-autoptr-pitfall.cpp:21:10: warning: ‘template<class> class std::auto_ptr’ is deprecated: use 'std::unique_ptr' instead [-Wdeprecated-declarations]
sammy.get() == nullptr? YES
copyOfSammy->name = Samuel
```

實測發現：本機 `g++ 11.4.0`（libstdc++）在預設 `-std=c++20` 下仍以相容擴充保留 `std::auto_ptr`（只出棄用警告），但加上 `-D_GLIBCXX_USE_DEPRECATED=0` 關閉過時擴充後即忠實反映 C++17 移除標準而編譯失敗：

```text
$ g++ -std=c++20 -D_GLIBCXX_USE_DEPRECATED=0 -Wall -Wextra -O0 -g notes/ch10/code/m078-autoptr-pitfall.cpp -o /tmp/m078-ap20-strict
notes/ch10/code/m078-autoptr-pitfall.cpp:19:10: error: ‘auto_ptr’ is not a member of ‘std’
```

### 4.5 筆者補充：實務細節與原書多處勘誤

*(筆者補充)* 閱讀本節原書程式碼與正文時，有幾處非常值得特別指正的細節：

1. **`if (p) delete p;` 其實是多餘的**：C++ 標準自 C++98 起就明文保證 `delete nullptr;`（與 `delete[] nullptr;`）是安全無副作用的空操作（no-op），不需要多寫一層 `if (sammy)` 檢查。另外，`Listing 10.10` 在 `catch` 裡呼叫 `std::exit(1);` 會直接終止行程而不對外層區域物件做堆疊展開（參見 [Mistake 34](../ch05/m034-calling-the-exit-function.md)），實務上應改為 `return 1;` 或重新拋出例外。
2. **原書勘誤（重要）**：
   - **`Student` 建構子丟棄 `gpa` 參數**：`Listing 10.10`、`10.11`、`10.12` 的建構子都寫成 `Student(const std::string& name, double gpa) : name(name), gpa(0)`，卻從未把合法的參數 `gpa` 存入成員 `this->gpa`（導致每個學生的 GPA 永遠是 `0`，與 Mistake 7 的 `Listing 2.13`／`2.14` 犯了同樣的筆誤）！本機範例已修正為 `gpa(gpa)`。
   - **`Listing 10.12` 標題誤植**：`Listing 10.12` 實際程式碼用的是 `boost::scoped_ptr`，標題卻複製貼上成 `Listing 10.12 Using auto_ptr objects to manage resources`。
   - **對 `std::unique_ptr` 與 `std::move` 的語意誤述**：`Solution` 文末寫道 `"std::move function, which turns the source instance into a moveable object that is then transferred to the target object via a copy assignment operator"`，緊接著示範 `std::unique_ptr<int> ptr2 = std::move(ptr1);`。這句話有兩處不精確：（1）`std::unique_ptr` 的 **copy assignment operator 已被刪除（`= delete`）**，絕不可能透過複製指定移轉所有權；（2）`ptr2 = std::move(ptr1)` 若寫在宣告處屬於**移動初始化（呼叫移動建構子，move constructor）**，寫在既有物件上才是呼叫**移動指定運算子（move assignment operator）**。
   - **省略標頭檔**：三個 listing 皆省略 `#include <iostream>`、`<string>`、`<stdexcept>`（`Listing 10.10` 另缺 `<cstdlib>`，`Listing 10.11` 另缺 `<memory>`）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 裸指標（raw pointer） | C++ 內建指標型別（`T*`），不具建構／解構語意，離開作用域不會自動釋放所指資源 |
| 智慧指標（smart pointer） | 以 RAII 樣板類別包裝指標的物件（如 `std::unique_ptr`、`boost::scoped_ptr`），自動管理生命週期 |
| `std::auto_ptr` | C++98 推出的初代智慧指標；因複製時會靜默清空來源且不支援 STL 容器與陣列，已於 C++11 棄用、C++17 移除 |
| `boost::scoped_ptr` | Boost 函式庫提供的不可複製獨佔型智慧指標，是 C++98 專案取代裸指標的可靠選擇 |
| 移動建構子／移動指定運算子（move constructor / move assignment） | C++11 引入的資源轉移機制，讓 `std::unique_ptr` 可在顯式 `std::move` 下安全轉移獨佔所有權 |

---

## 6. 重點整理

**原書 Recommendations**
- 只要可行，一律用 Modern C++ 智慧指標（若無法使用現代標準，則改用 Boost 智慧指標）取代擁有資源的裸指標。
- 盡快將既有程式碼中的 `std::auto_ptr` 至少替換為 Boost 智慧指標；更理想是直接升級為 Modern C++ 智慧指標。
- 絕不可將 `std::auto_ptr` 放入 STL 容器中，其複製語意違反容器預期。
- 絕不可用 `std::auto_ptr` 管理動態陣列，其解構子使用單一物件版 `delete` 會引發未定義行為。
- 只要環境允許，一律優先選擇 Modern C++ 的 `std::unique_ptr` 與 `std::shared_ptr`。

**筆者實務補充**
- 在 Modern C++ 中，除非在實作極底層容器或銜接 C API，否則不應該在業務程式碼裡直接看到裸 `new` 與 `delete`；改用 `std::make_unique`／`std::make_shared` 既防洩漏又讓所有權一目了然。

- **See also**：
  - [Mistake 8：Not using unique_ptrs for exclusive ownership](../ch02/m008-not-using-uniqueptrs-for-exclusive-ownership.md)（標準庫獨佔所有權智慧指標詳解）
  - [Mistake 9：Not using shared_ptrs for shared ownership](../ch02/m009-not-using-sharedptrs-for-shared-ownership.md)（標準庫共享所有權智慧指標詳解）
  - [Mistake 28：Misunderstanding NULL](../ch05/m028-misunderstanding-null.md)（為何不該用 `NULL` 初始化指標）
  - [Mistake 76：Allowing resource leaks when using exceptions](m076-allowing-resource-leaks-when-using-exceptions.md)（例外情境下動態資源管理的複雜性）
  - [Mistake 77：Failing to use the RAII pattern](m077-failing-to-use-the-raii-pattern.md)（如何設計專屬 RAII 類別自動管理資源）
- **所以呢**：學會用智慧指標告別裸指標後，如果維護舊碼仍不得不直面 `new` 與 `delete`，下一個立刻會炸開未定義行為的地雷就在眼前——下一篇 Mistake 79 要看的是**混用單一物件與陣列形式的 `new`/`delete` 會發生什麼事？**
