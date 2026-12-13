# Mistake 77：未能運用 RAII 模式管理資源（Failing to use the RAII pattern）

> 原書：Ch10 §10.5（Part 3 Classic (premodern) C++ ／ 第 10 章 Exceptions and resources）｜分類：正確性與可讀性（correctness and readability）｜最低標準：C++98（現代 `= delete` 禁複製為 C++11／`std::vector` 則自 C++98 起可用）

把動態記憶體或系統資源散落在呼叫端與類別之間手動配對 `new`／`delete`，一旦遇上例外分支，不是忘記釋放造成資源洩漏，就是兩邊搞不清所有權而重複釋放觸發雙重釋放（double free）崩潰；唯有遵循 RAII 模式讓專責類別獨佔管理資源的取得與釋放，才能讓正常與錯誤路徑都自動安全收尾。

---

## 1. 基本概念

- **RAII（Resource Acquisition Is Initialization，資源取得即初始化）**：由 C++ 之父 Bjarne Stroustrup 提出的核心慣用法（亦有人稱作 **SBRM，Scope-Bound Resource Management**，作用域綁定資源管理）。核心精神是將資源的生命週期嚴格綁定在物件的生命週期上：**建構子負責取得資源，解構子負責釋放資源**。
- **全有或全無語意（all-or-nothing semantics）**：RAII 類別的建構子應只負責取得資源（或把資源取得放在建構子的最後一步）。建構成功就代表資源已就緒，離開作用域時無論正常或例外都必定呼叫解構子釋放；若資源取得本身失敗，建構子拋出例外且不呼叫解構子，因為此時根本沒有資源需要釋放。
- **獨佔所有權（exclusive ownership）與雙重釋放（double free）**：若呼叫端把外部配置的資源交給 RAII 類別接管，呼叫端就**絕不可再存取或刪除該資源**；否則當 RAII 解構子與呼叫端各自執行一次 `delete[]`，就會對同一位址觸發雙重釋放（未定義行為，通常直接當機）。
- **四種常見資源管理寫法比較** *(筆者補充：整合原書 Listing 10.7–10.9 與現代 C++ Rule of Zero)*：

| 設計方式 | 誰負責配置 | 誰負責釋放 | 例外發生時結果 | 推薦程度 |
| --- | --- | --- | --- | --- |
| 建構子內配置＋業務驗證（Listing 10.7） | 類別建構子 | 類別解構子 | 建構中斷跳過解構 → **記憶體洩漏** | 避免 |
| 外部配置＋共享裸指標所有權（Listing 10.8） | 呼叫端 `main()` | 類別解構子 **與** `catch` | 同一塊記憶體被釋放兩次 → **Double Free（UB）** | 避免 |
| 自訂 RAII 類別（Listing 10.9＋禁複製） | RAII 建構子獨佔 | RAII 解構子獨佔 | 正常與例外路徑皆精準釋放一次 | Classic C++／自訂系統資源適用 |
| 標準庫 RAII 容器／智慧指標（`std::vector`） | 標準庫元件 | 標準庫元件 | 0 手動 `new`/`delete`，符合 **Rule of Zero** | **現代 C++ 首選** |

> "The central idea behind RAII is that the constructor should allocate dynamic resources. In many cases, the best approach is to make that the only responsibility of the constructor (outside of anything done in its initialization list). In some cases, this may not be practical, so the approach should be modified so that acquiring the dynamic resource is the constructor’s last task." — Ch10 §10.5 Mistake 77 / Solution

---

## 2. 錯誤長什麼樣（全景）

![三種動態資源所有權設計比較](figs/m077-raii-ownership.png)

- **辨識特徵（code smell）**：
  - **型態一（洩漏）**：建構子身兼多職——先 `new[]` 配置空間，接著在同一建構子裡做資料驗證、複製、運算並可能 `throw`，出事時沒清理就離開。
  - **型態二（雙重釋放）**：呼叫端用 `new[]` 配置裸指標傳給類別，類別解構子寫了 `delete[]`，但呼叫端自己在 `catch` 區塊或函式尾端又補寫了一行 `delete[]`。
  - **型態三（不完整 RAII）**：類別寫了自訂解構子 `delete[]`，卻忘了處理複製建構子與複製指定運算子（違反 Rule of 3/5），一旦被複製照樣 double free。
  - 編譯器警告：`g++ -Wall -Wextra` 對上述三種錯誤皆**完全靜音**。
  - Sanitizer 訊息：`-fsanitize=address,undefined` 在 Listing 10.7 報 `LeakSanitizer: Direct leak of 24 byte(s)`；在 Listing 10.8 直接當場中止並報 `ERROR: AddressSanitizer: attempting double-free`。
- **出事層級**：**執行期（runtime）**（輕則長期洩漏記憶體，重則堆積損毀、程式崩潰或引發安全漏洞）。

### 2.1 相關語言規則地圖

```text
C++98  RAII / SBRM + Stack Unwinding    ---- 建構取得、解構釋放，正常與例外路徑自動對稱（本篇核心）
C++98  Rule of Three                    ---- 自訂 RAII 類別寫了 ~T() 就必須處理 copy ctor / copy assignment
C++11  = delete / move semantics        ---- 獨佔型 RAII 應 = delete 複製操作，必要時提供 noexcept move（Rule of Five）
C++11  Rule of Zero（std::vector 等）   ---- 直接組合標準庫 RAII 成員，讓編譯器自動產生所有特殊成員函式
```

---

## 3. 判斷與修正流程

入口：在 code review 看到函式或類別需要管理動態陣列、檔案控制代碼、資料庫連線或互斥鎖等有限資源。

```text
該資源是否已有標準庫 RAII 封裝（std::vector / std::string / std::unique_ptr / std::lock_guard）？
    有 -> 直接使用標準庫元件（Rule of Zero），不要自己手寫 new/delete     ## 4.4 / 4.5
    沒有（例如 C API handle、自訂資源或教學／舊專案限制）->
        設計專責 RAII 類別封裝該資源：
            1. 建構子只做資源取得（或將取得放在最後一步），把業務運算移到成員函式  ## 4.1 / 4.3
            2. 若外部傳入既有資源，呼叫端必須完全放棄所有權（不可再 delete）       ## 4.2
            3. 解構子負責無條件安全釋放資源（且不拋例外，參見 Mistake 75）         ## 4.3
            4. 補齊複製／移動語意（獨佔資源應 = delete 複製，切忌用 = default！）   ## 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：建構子配置後遇負分拋例外造成洩漏（Listing 10.7）

> "The constructor (needlessly) allocates its array, copies the input values, and computes the average. The developer knows that negative values might be a problem, so an appropriate test is made, and an exception is thrown if a wrong value is discovered." — Ch10 §10.5 Mistake 77 / Problem

原書 `Listing 10.7` 的 `Grades` 建構子接收外部陣列後，自己又配置一份 `double[size]`，接著在複製過程中檢查負分並拋出 `std::invalid_argument`：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 10.7，補上標頭檔以便編譯）
class Grades {
private:
    int size;
    double* grades;
    double average;
public:
    Grades(int size, const double* grades)
        : size(size), grades(0), average(0) {
        if (size == 0)
            return;
        // 1. 先配置動態記憶體
        this->grades = new double[size];
        for (int i = 0; i < size; ++i) {
            if (grades[i] < 0)
                // ⚠ 2. 未釋放 this->grades 就拋出例外 -> ~Grades() 不執行 -> 記憶體洩漏！
                throw std::invalid_argument("negative score");
            this->grades[i] = grades[i];
        }
        double sum = 0.0;
        for (int i = 0; i < size; ++i)
            sum += this->grades[i];
        average = sum / size;
    }
    ~Grades() { delete [] grades; }
    double getAverage() const { return average; }
};
```

這段程式碼同時犯了三個問題：建構子拋例外前沒釋放資源、建構子身兼計算平均的額外職責掩蓋了資源問題，以及沒必要地多複製了一份陣列。

### 4.2 Analysis：半吊子 RAII 與共享所有權導致的 Double Free（Listing 10.8）

> "If the calling code wishes to pass ownership to the RAII class, it must never manage or access that resource afterward—it must depend on the access granted by the class. The execution of this code shows that a double free occurs under error conditions. A double free occurs when the code deletes the pointer and later deletes the same pointer again, resulting in undefined behavior." — Ch10 §10.5 Mistake 77 / Analysis

原書 `Listing 10.8` 展示開發者想改用 RAII，卻落入另一個經典陷阱：讓 `Grades` 建構子直接接管 `main()` 配置的 `scores`，把驗證與計算移到 `getAverage()`；但在 `main()` 的 `catch` 區塊裡，開發者誤以為「出錯了，原本的建立者該自己收尾」，又寫了一次 `delete[] scores;`：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 10.8）
class Grades {
private:
    int size;
    double* grades;
public:
    // 接管外部傳入的指標所有權
    Grades(int size, double* grades) : size(size), grades(grades) {}
    // 離開 try 區塊（含拋例外時）一定會釋放 grades
    ~Grades() { delete [] grades; }
    double getAverage() const {
        if (size == 0) return 0.0;
        double sum = 0.0;
        for (int i = 0; i < size; ++i) {
            if (grades[i] < 0)
                throw std::invalid_argument("negative score");
            sum += grades[i];
        }
        return sum / size;
    }
};

int main() {
    // ... 配置 scores = new double[count] 並輸入成績 ...
    try {
        Grades g(count, scores);
        std::cout << "Average score is " << g.getAverage() << '\n';
    } catch (const std::invalid_argument& ex) {
        std::cout << ex.what() << '\n';
        // ⚠ 致命錯誤：堆疊展開時 g.~Grades() 已 delete[] scores，此處觸發 Double Free！
        delete [] scores;
    }
    return 0;
}
```

可怕的是：當輸入**沒有負分**（正常路徑）時，程式完全不進入 `catch`，一切看似完美無瑕；唯有測試**錯誤路徑**時，雙重釋放才會現形。這也證明測試必須同時覆蓋正常與例外路徑。

### 4.3 Solution：讓 RAII 類別獨佔取得與釋放資源（Listing 10.9）

> "If the constructor completes successfully, the destructor will be called under normal and error conditions. If the acquisition fails, the destructor will not be called; this approach is correct, since there is no resource to deallocate. This all-or-nothing approach is the heart of the RAII pattern." — Ch10 §10.5 Mistake 77 / Solution

原書 `Listing 10.9` 把配置權完全收回 `Grades` 內部：呼叫端不再碰任何 `new[]` 或 `delete[]`，只建立 `Grades g(count);`，並透過 `addGrade()` 填入成績、`getAverage()` 計算平均：

```cpp
// 原書 Listing 10.9 骨架（實務上還須補上禁複製與邊界檢查，見 §4.4 與 §4.5）
class Grades {
private:
    int size;
    int next;
    double* grades;
public:
    // 建構子只專心取得資源：若 new[] 拋 std::bad_alloc，無資源可漏；若成功，~Grades() 必執行
    Grades(int size) : size(size), next(0), grades(0) {
        this->grades = new double[size];
    }
    ~Grades() { delete [] grades; }
    void addGrade(double grade) { grades[next++] = grade; }
    double getAverage() const {
        if (size == 0) return 0.0;
        double sum = 0.0;
        for (int i = 0; i < next; ++i) {
            if (grades[i] < 0)
                throw std::invalid_argument("negative score");
            sum += grades[i];
        }
        return sum / size; // 註：若填入筆數少於 size，應除以 next（見 §4.5）
    }
};
```

這麼做之後，資源所有權變得單純且唯一：呼叫端再也不用煩惱正常結束或例外跳出時該由誰釋放，所有清理都交給編譯器保證呼叫的 `~Grades()` 自動完成。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch10/code/m077-leak.cpp`](code/m077-leak.cpp)、[`notes/ch10/code/m077-double-free.cpp`](code/m077-double-free.cpp) 與 [`notes/ch10/code/m077-raii.cpp`](code/m077-raii.cpp)）。

**1. Listing 10.7（建構中途拋例外 + ASan／LSan）：抓出 24 bytes 記憶體洩漏**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch10/code/m077-leak.cpp -o /tmp/m077-leak && /tmp/m077-leak
caught: negative score

=================================================================
==40247==ERROR: LeakSanitizer: detected memory leaks

Direct leak of 24 byte(s) in 1 object(s) allocated from:
    #0 0x7f8b7e4b6357 in operator new[](unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:102
    #1 0x558218e29012 in Grades::Grades(int, double const*) notes/ch10/code/m077-leak.cpp:17
    #2 0x558218e287f4 in main notes/ch10/code/m077-leak.cpp:38
    #3 0x7f8b7d429d8f in __libc_start_call_main ../sysdeps/nptl/libc_start_call_main.h:58

SUMMARY: AddressSanitizer: 24 byte(s) leaked in 1 allocation(s).
```

**2. Listing 10.8（共享所有權 + ASan）：立即抓出 Double Free 並中止程式**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch10/code/m077-double-free.cpp -o /tmp/m077-df && /tmp/m077-df
Average score is ~Grades() deleting grades
caught: negative score
=================================================================
==40254==ERROR: AddressSanitizer: attempting double-free on 0x503000000040 in thread T0:
    #0 0x7fc9668b6e57 in operator delete[](void*) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:163
    #1 0x55bde8d41ce1 in main notes/ch10/code/m077-double-free.cpp:40
...
0x503000000040 is located 0 bytes inside of 24-byte region [0x503000000040,0x503000000058)
freed by thread T0 here:
    #0 0x7fc9668b6e57 in operator delete[](void*) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:163
    #1 0x55bde8d4201c in Grades::~Grades() notes/ch10/code/m077-double-free.cpp:15
    #2 0x55bde8d41985 in main notes/ch10/code/m077-double-free.cpp:37
...
SUMMARY: AddressSanitizer: double-free ../../../../src/libsanitizer/asan/asan_new_delete.cpp:163 in operator delete[](void*)
==40254==ABORTING
```

**3. 修正版（自訂 RAII 禁複製 + Modern C++ `std::vector` + ASan／LSan）：0 警告、0 洩漏、0 Double Free**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch10/code/m077-raii.cpp -o /tmp/m077-raii && /tmp/m077-raii
=== 1. 自訂 RAII（正常路徑）===
Average score is 90
~GradesRAII() releasing 3 doubles

=== 2. 自訂 RAII（例外路徑：自動釋放且無 double free）===
~GradesRAII() releasing 3 doubles
caught: negative score

=== 3. Modern C++ std::vector（Rule of Zero）===
caught: negative score
```

### 4.5 筆者補充：Rule of Zero、RAII 類別的複製陷阱與原書勘誤

*(筆者補充)* 以下三點是實務上寫 RAII 類別時最容易踩到的細節，以及原書本節值得留意的勘誤：

1. **優先 Rule of Zero，不得已才自訂 RAII**：以 `Grades` 這個案例來說，資料本身就是動態陣列，在實務上直接用 `std::vector<double>` 當成員（見 `m077-raii.cpp` 的 `GradesModern`）不但自動符合 RAII，連複製、移動、擴容、邊界安全都一次到位，完全不必自己寫 `new[]`／`delete[]` 與解構子。只有在封裝標準庫沒有的系統資源（如 C library handle、POSIX file descriptor、GPU buffer）時，才需要自己寫專責 RAII wrapper。
2. **重要勘誤——RAII 類別切忌用 `= default` 產生複製操作**：原書 `Solution` 正文寫道 `"All such operations must be coded to prevent disasters, using defaulted operators to implement an RAII class fully."`（行 662）。請特別小心：對持有**裸指標**（如 `double* grades`）的自訂 RAII 類別而言，把 copy constructor 與 copy assignment 設為 `= default` 只會做**淺複製**，兩個物件指向同一塊記憶體，解構時立刻引發 double free！正確做法是要嘛以 `= delete` 禁止複製（並視需求自訂 `noexcept` move 操作，符合 Rule of Five），要嘛自行實作深複製（deep copy）——原書此處很可能是把 `deleted` 誤植為 `defaulted`（與 Mistake 62 出現過相同筆誤）。
3. **原書其他小註記／勘誤**：
   - `Listing 10.7`、`10.8`、`10.9` 皆省略了 `#include <iostream>` 與 `#include <stdexcept>`。
   - `Listing 10.9` 的 `getAverage()` 迴圈只加總前 `next` 筆已填入成績（`i < next`），最後卻除以容量 `size`（`return sum/size;`）而非實際筆數 `next`；且 `addGrade()` 未檢查 `next >= size` 的越界寫入、`Grades(int size)` 也未檢查 `size < 0`。本機範例 `m077-raii.cpp` 已一併修正。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| RAII（Resource Acquisition Is Initialization） | 資源取得即初始化；以物件建構取得資源、以物件解構自動釋放資源的設計模式 |
| SBRM（Scope-Bound Resource Management） | 作用域綁定資源管理；RAII 在語意上更直觀的別稱，強調資源隨作用域自動歸還 |
| 雙重釋放（double free） | 對同一塊已釋放的動態記憶體再次呼叫 `delete`／`delete[]`／`free`，屬於未定義行為 |
| 獨佔所有權（exclusive ownership） | 同一時間只有單一物件有權管理與釋放某筆資源，外部不可私自刪除 |
| Rule of Three / Five / Zero | 類別若自訂解構子就必須一併處理複製（與移動）操作；理想上應直接組合標準庫 RAII 成員免寫任何特殊函式（Rule of Zero） |

---

## 6. 重點整理

**原書 Recommendations**
- 使用 **RAII** 來管理動態與有限資源，確保所有已取得的資源在正常與例外路徑下都會自動釋放。
- 盡可能將 RAII 類別建構子的職責縮減到**只取得資源**；若做不到，也務必把資源取得放在建構子的**最後一步**。
- 若建構子接收外部傳入的資源以接管所有權，呼叫端之後**絕不可再存取或刪除**該資源——它已成為 RAII 類別獨佔管理的資源。

**筆者實務補充**
- 自訂裸指標 RAII 類別時，務必明確 `= delete` 複製建構子與複製指定運算子（或實作深複製），千萬不可套用 `= default` 造成淺複製雙重釋放；若只是管理動態陣列，優先直接用 `std::vector` 享受 Rule of Zero。

- **See also**：
  - [Mistake 54：Mistaking operator= and copy constructor semantics](../ch08/m054-mistaking-operator-and-copy-constructor-semantics.md)（錯誤複製語意如何導致資源損毀）
  - [Mistake 62：Allowing duplication of unique objects](../ch09/m062-allowing-duplication-of-unique-objects.md)（如何禁止獨佔資源物件被意外複製）
  - [Mistake 76：Allowing resource leaks when using exceptions](m076-allowing-resource-leaks-when-using-exceptions.md)（為何需要 RAII 來防堵例外造成的洩漏）
  - [Mistake 79：Mixing new and delete forms](m079-mixing-new-and-delete-forms.md)（混用 `new`/`delete` 與 `new[]`/`delete[]` 的未定義行為）
- **所以呢**：RAII 很強大，但如果每多一種動態物件就得自己手寫一個專屬 RAII 類別未免太累；下一篇 Mistake 78 要看的是**如何用通用的智慧指標取代滿地的裸指標，並避開已遭淘汰的 `std::auto_ptr` 歷史大坑。**
