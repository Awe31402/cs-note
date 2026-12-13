# Mistake 93：刪除指標後未設為空指標（Failing to set deleted pointers to NULL）

> 原書：Ch12 §12.3（Part 3 Classic (premodern) C++ ／ 第 12 章 General coding）｜分類：正確性（correctness）｜最低標準：C++98（Modern C++ 建議 C++11 `nullptr` 與 `std::unique_ptr`）

呼叫 `delete ptr;` 只會把堆積（heap）記憶體歸還給系統，並不會把 `ptr` 變數本身清成空值；`ptr` 仍握著已經失效的舊位址（成為懸置指標，dangling pointer）。往後程式若用 `if (ptr)` 檢查指標是否有效，判斷依然會成立，導致釋放後使用（use-after-free）或重複釋放（double-free）的未定義行為——最糟的情況下它甚至看起來「正常跑完」，卻暗中破壞記憶體與安全邊界。

---

## 1. 基本概念

- **懸置指標（dangling pointer）**：指向已經被釋放或已超出生命週期之物件的指標。`delete p;` 執行完畢後，`p` 存放的位址值維持不變（依然是非零位址），因此布林轉換 `if (p)` 仍會評估為 `true`。
- **`delete nullptr` 的標準保證**：C++ 標準 `[expr.delete]/2` 明定對空指標執行 `delete`（或 `delete[]`）是**完全安全的空操作（no-op）**，不會造成任何錯誤。
- **空指標的寫法演進與資源管理選擇**：

| 寫法／策略 | 適用標準 | 釋放後 `if (ptr)` | 再次釋放結果 | 能否解決多個別名（alias）指向同一物件？ |
| --- | --- | --- | --- | --- |
| **`delete ptr;` 後不置空（本篇錯誤）** | C++98 | **誤判為 `true`** → `heap-use-after-free`（UB） | **`double-free`（UB）** | 不能 |
| **`delete ptr; ptr = NULL;`（或 `0`）** | C++98 | 安全為 `false` | 安全 no-op | 不能（僅保護該單一指標變數）；且 `NULL` 屬巨集整數（見 Mistake 7／28） |
| **`delete ptr; ptr = nullptr;`** | C++11 | 安全為 `false` | 安全 no-op | 不能（若有 `Person* alias = ptr;`，`alias` 仍懸置） |
| **`std::unique_ptr<T>` + `reset()`** | C++11（C++14 `make_unique`） | 安全為 `false` | 安全 no-op（離開作用域亦自動釋放） | **從源頭防止複製出第二個擁有者**（獨佔所有權） |

> "Pointers are frequently used to manage dynamic resources; deleting them is critical for proper operation. Accessing the deleted resource via the pointer is often possible, but the behavior is undefined." — Ch12 §12.3 Mistake 93 / Introduction

---

## 2. 錯誤長什麼樣（全景）

![delete 後的記憶體狀態：懸置指標（UB）vs 置空 nullptr 或 unique_ptr](figs/m093-dangling-vs-nullptr.png)

- **辨識特徵（code smell）**：
  - 在函式流程中段（特別是條件分支、錯誤復原或例外清理路徑）執行 `delete p;` 後，沒有緊接著寫 `p = nullptr;`，而 `p` 並未立即離開作用域。
  - 後續程式碼依賴 `if (p)` 或 `if (p != nullptr)` 來判斷物件是否還活著。
  - **編譯器警告**：`g++ -Wall -Wextra` 對此類執行期懸置指標存取在 `-O0` 下通常**不會**發出警告（部分靜態分析器如 `clang-tidy` / `cppcheck` 或高最佳化等級下的 `-Wuse-after-free` 才可能抓到）。
  - **Sanitizer 訊息**：開啟 `-fsanitize=address,undefined` 執行時，AddressSanitizer（ASan）會針對釋放後讀取立即回報 `ERROR: AddressSanitizer: heap-use-after-free`，並於 Shadow bytes 標出 `[fd]`（Freed heap region）；若是重複釋放同一位址，則立刻回報 `ERROR: AddressSanitizer: attempting double-free`。
- **出事層級**：**執行期（runtime）**（未定義行為，可能表面正常印出殘留資料、輸出亂碼、觸發 `Segmentation fault`，或在長期執行中引發堆積損毀與資安漏洞）。

### 2.1 相關語言規則地圖

```text
C++98  [expr.delete] delete 不會修改指標值     ---- 釋放後原指標成為無效指標值，存取或再 delete 屬 UB（本篇核心）
C++98  [expr.delete]/2 delete 空指標為 no-op  ---- 設為空指標後，重複 delete 保證安全
C++11  nullptr 關鍵字（std::nullptr_t）        ---- 取代巨集 NULL / 0，型別安全（見 Mistake 7）
C++11  std::unique_ptr<T>（C++14 make_unique） ---- RAII 獨佔所有權，reset() 自動釋放並置空（見 Mistake 8／78）
```

---

## 3. 判斷與修正流程

入口：在 code review 看到手動管理動態記憶體的裸指標 `delete ptr;`（或 `delete[] arr;`）。

```text
看到手動 delete ptr; ->
    此資源是否真的需要裸指標（raw pointer）管理所有權？
        不需要（現代 C++ 專案，且無特殊底層介面限制）->
            若物件不需動態配置 -> 直接改用堆疊值物件（Person anne(...)）    ## 4.5
            若需動態生命週期／多型 -> 改用 std::unique_ptr<T>（reset 自動置空）## 4.4 / 4.5
        必須保留裸指標（維護遺留程式碼庫或實作底層容器）->
            ptr 在 delete 之後是否立刻離開作用域（例如解構子最後一行）？
                否（同作用域內還有後續程式碼、分支或例外清理）->
                    ⚠ 務必緊接著寫 ptr = nullptr;（C++98 寫 ptr = 0;）       ## 4.1 / 4.2 / 4.3
                    檢查是否有其他別名指標（alias）也指向同一塊記憶體？
                        有 -> 一併失效化或重構所有權，單靠置空無法救別名      ## 4.5
                是 -> 雖可省略，但養成 delete 後置空仍是低成本好習慣          ## 4.3
```

---

## 4. 詳細分析

### 4.1 Problem：`delete` 後未置空，導致 `if (anne)` 誤判並存取已釋放物件（Listing 12.5）

> "On a personal note, a project I used to work on contained 12 occurrences of this problem. A static code analyzer discovered these situations, which were not evident to the developer or maintainers. The following code is a very simplified case that illustrates the problem." — Ch12 §12.3 Mistake 93 / Problem

原書 `Listing 12.5` 示範了簡化版的典型錯誤：`delete anne;` 之後並未將 `anne` 置空，導致緊接在後的 `if (anne)` 防呆檢查完全失效：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 12.5，補上 <iostream> 與 <string>）
#include <iostream>
#include <string>

class Person {
private:
    std::string name;
    int age;
public:
    Person(const std::string& name, int age) : name(name), age(age) {}
    const std::string& getName() const { return name; }
    int getAge() const { return age; }
};

int main() {
    Person* anne = new Person("Annette", 28);
    if (anne)
        std::cout << anne->getName() << " is " << anne->getAge()
                  << " years old\n";

    delete anne; // 物件已解構並歸還記憶體，但 anne 仍存著舊位址

    if (anne)    // ⚠ 看似有防呆檢查，實際上永遠為 true -> use-after-free (UB)
        std::cout << anne->getName() << " is " << anne->getAge()
                  << " years old\n";
    return 0;
}
```

在真實大型專案裡，`delete` 與第二次存取往往相隔數十行、跨越函式呼叫，或藏在例外處理與早退分支中，肉眼極難察覺。

### 4.2 Analysis：為什麼「看起來能跑」反而比當機更危險？

> "Combinations of different compilers and systems react differently to this code, but in every case, any attempt to access the resource through the deleted pointer needs to be corrected. In the best case, the program crashes, preventing further access. This case of undefined behavior may appear to work but is dangerously wrong." — Ch12 §12.3 Mistake 93 / Analysis

記憶體配置器（如 glibc `malloc` / `tcache`）在回收一塊 heap 記憶體時，為了效能通常不會立刻把該頁歸還作業系統，也不會把所有位元組清零；它只會在區塊開頭寫入內部空閒串列（free-list）的中繼資料，並保留該區塊供下次配置重用。這造成兩種極度危險的後果：
1. **靜默讀取舊資料或垃圾資料**：如果剛好讀到還沒被覆寫的欄位（例如 `age`），程式看似「正常印出 28」，把 bug 藏到上線才爆發；若讀到被配置器中繼資料覆寫的 `std::string` 長度欄位，則會直接印出無窮亂碼或觸發 `Segmentation fault`。
2. **觸發 `double-free` 毀損堆積**：若後續清理路徑看到 `if (anne)` 為真而再次執行 `delete anne;`，將直接破壞配置器內部結構，這更是 C/C++ 記憶體安全漏洞的經典成因之一。

### 4.3 Solution：刪除後立刻把指標設為空指標（Listing 12.6）

> "The simplest way to solve this problem is to null a pointer after deleting it. If the deletion is at the end of a scope, this advice can be ignored, but it is good to practice it in general. Accessing through a null pointer is a far better option than successfully accessing a deleted resource." — Ch12 §12.3 Mistake 93 / Solution

在傳統裸指標程式碼中，最直接有效的止血方法就是在 `delete` 下一行立刻將指標置空（原書 `Listing 12.6` 使用 `NULL`，但在 Modern C++ 應使用 `nullptr`）：

```cpp
// 正確寫法（改寫自原書 Listing 12.6，以 C++11 nullptr 取代 NULL）
delete anne;
anne = nullptr; // 立刻切斷懸置位址

if (anne) // 此時條件為 false，安全略過，不會存取已釋放資源
    std::cout << anne->getName() << " is " << anne->getAge()
              << " years old\n";

delete anne; // 即使重複執行 delete nullptr，標準也保證是安全 no-op
```

把已刪除的指標置空有三重好處：第一，`if (anne)` 的有效性檢查恢復意義；第二，即使意外再次 `delete anne;` 也不會發生 `double-free`；第三，萬一某段程式碼沒檢查就直接解參考 `anne->getAge()`，對 `0x0` 解參考會在作業系統硬體層級**立刻明確當機（SEGV）**，遠比默默讀寫已釋放記憶體好除錯得多。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch12/code/m093-dangling-uaf.cpp`](code/m093-dangling-uaf.cpp)、[`notes/ch12/code/m093-double-free.cpp`](code/m093-double-free.cpp) 與 [`notes/ch12/code/m093-null-and-unique-ptr.cpp`](code/m093-null-and-unique-ptr.cpp)）。

**1. 錯誤版 A（釋放後讀取 + ASan）：立即抓出 `heap-use-after-free`，並指出配置與釋放行號**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch12/code/m093-dangling-uaf.cpp -o /tmp/m093-uaf && /tmp/m093-uaf
Annette is 28 years old
=================================================================
==44143==ERROR: AddressSanitizer: heap-use-after-free on address 0x504000000030 at pc 0x56381ab051b5 bp 0x7ffc77337330 sp 0x7ffc77337320
READ of size 4 at 0x504000000030 thread T0
    #0 0x56381ab051b4 in Person::getAge() const notes/ch12/code/m093-dangling-uaf.cpp:13
    #1 0x56381ab04a28 in main notes/ch12/code/m093-dangling-uaf.cpp:24
...
0x504000000030 is located 32 bytes inside of 40-byte region [0x504000000010,0x504000000038)
freed by thread T0 here:
    #0 0x7f11452b724f in operator delete(void*, unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:172
    #1 0x56381ab049e6 in main notes/ch12/code/m093-dangling-uaf.cpp:21
...
previously allocated by thread T0 here:
    #0 0x7f11452b61e7 in operator new(unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:99
    #1 0x56381ab04744 in main notes/ch12/code/m093-dangling-uaf.cpp:17
...
SUMMARY: AddressSanitizer: heap-use-after-free notes/ch12/code/m093-dangling-uaf.cpp:13 in Person::getAge() const
==44143==ABORTING
```

*(註：無 ASan 直接執行 `Listing 12.5` 時，因 `std::string` 物件已被解構且頭端位元組遭 glibc 配置器改寫，本機實測會直接觸發 `Segmentation fault`（exit 139）或瘋狂輸出被毀損長度的空位元組。)*

**2. 錯誤版 B（重複釋放 + ASan）：忘記置空導致第二次 `delete` 立即報 `attempting double-free`**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch12/code/m093-double-free.cpp -o /tmp/m093-df && /tmp/m093-df
count = 42
=================================================================
==44149==ERROR: AddressSanitizer: attempting double-free on 0x502000000010 in thread T0:
    #0 0x7fc34eeb724f in operator delete(void*, unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:172
    #1 0x55ea3292f59f in main notes/ch12/code/m093-double-free.cpp:10
...
freed by thread T0 here:
    #0 0x7fc34eeb724f in operator delete(void*, unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:172
    #1 0x55ea3292f589 in main notes/ch12/code/m093-double-free.cpp:8
...
SUMMARY: AddressSanitizer: double-free ../../../../src/libsanitizer/asan/asan_new_delete.cpp:172 in operator delete(void*, unsigned long)
==44149==ABORTING
```

**3. 修正版（`anne = nullptr;` 與 `std::unique_ptr` + ASan／UBSan）：0 警告、0 錯誤、0 洩漏**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch12/code/m093-null-and-unique-ptr.cpp -o /tmp/m093-fixed && /tmp/m093-fixed
=== 1. 傳統指標：delete 後立刻設為 nullptr（對照 Listing 12.6）===
Annette is 28 years old
anne is nullptr -> safely skipped

=== 2. Modern C++：使用 std::unique_ptr 自動管理與置空 ===
Bob is 35 years old
bob is empty after reset() -> safely skipped
exit code: 0
```

### 4.5 筆者補充：置空指標的極限、Modern C++ 根治法與原書小註記

*(筆者補充)* 把 deleted 指標設成 `nullptr` 是維護傳統裸指標時必備的防線，但實務上必須認清它的邊界與更根本的現代寫法：

1. **置空治標不治「別名（aliasing）」**：若程式碼寫了 `Person* alias = anne; delete anne; anne = nullptr;`，只有 `anne` 變成了 `nullptr`，`alias` 依然是指向已釋放記憶體的懸置指標！因此不要把 `p = nullptr;` 當成免死金牌，核心問題仍是**裸指標缺乏所有權語意**。
2. **Modern C++ 根治方案——用值語意或 `std::unique_ptr`**：
   - 像 `Listing 12.5` 這種只在區域作用域存活的物件，根本不需要 `new`，直接宣告堆疊變數 `Person anne("Annette", 28);` 就完全不會有懸置指標與洩漏。
   - 若真的需要動態生命週期，改用 `std::unique_ptr<Person>`（C++14 用 `std::make_unique`）：它禁止複製（杜絕意外產生第二個擁有者），呼叫 `ptr.reset()` 時會在底層**原子式地釋放資源並自動將內部指標置為 `nullptr`**，離開作用域也會自動釋放。
3. **小細節——標準 `new` 失敗不會回傳 `nullptr`**：`Listing 12.5` 與 `12.6` 在 `new Person(...)` 後緊接著寫 `if (anne)`。事實上標準 C++ 的 `operator new` 配置失敗時會直接拋出 `std::bad_alloc` 例外，除非明確使用 `new (std::nothrow)`，否則該行 `if (anne)` 永遠為 `true`。
4. **原書小註記／勘誤**：
   - `Listing 12.5` 與 `Listing 12.6` 省略 `#include <iostream>` 與 `#include <string>`，且 `Person::getName()` 與 `Person::getAge()` 未標記 `const`（對照 Mistake 70）。
   - `Listing 12.6` 寫的是巨集 `anne = NULL;`，而在 Modern C++（C++11 起）依原書 Recommendations 與 Mistake 7 應統一改用 `nullptr`。
   - 正文 `resources..` 與 `effect..` 各多印了一個句點。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 懸置指標（dangling pointer） | 指向已釋放或已銷毀記憶體位址的無效指標 |
| 釋放後使用（use-after-free, UAF） | 透過已釋放記憶體的指標進行讀寫或呼叫成員函式的未定義行為 |
| 重複釋放（double-free） | 對同一塊已釋放的動態記憶體再次呼叫 `delete`／`free` 的未定義行為 |
| `nullptr` | C++11 引入的空指標字面值（型別為 `std::nullptr_t`），用來取代整數常數 `0` 與巨集 `NULL` |
| `std::unique_ptr` | C++11 獨佔所有權智慧指標，離開作用域自動釋放，且 `reset()` 會同步將內部指標置空 |

---

## 6. 重點整理

**原書 Recommendations**
- 釋放動態資源後，務必將對應指標設為空指標——在傳統 C++ 使用 `0`，在 Modern C++ 使用 `nullptr`。

**筆者實務補充**
- 若身處 C++11 以上環境，更根本的做法是**避免用裸指標管理資源所有權**：優先用值語意或 `std::unique_ptr`（`reset()` 自帶釋放並置空），並在開發測試階段開啟 `-fsanitize=address,undefined` 即時抓出任何 `heap-use-after-free` 與 `double-free`。

- **See also**：
  - [Mistake 7：Failing to use nullptr](../ch02/m007-failing-to-use-nullptr.md)（為何 Modern C++ 應使用 `nullptr` 而非 `NULL`／`0`）
  - [Mistake 8：Not using unique_ptrs for exclusive ownership](../ch02/m008-not-using-uniqueptrs-for-exclusive-ownership.md)（以 `std::unique_ptr` 根治獨佔動態資源的生命週期管理）
  - [Mistake 76：Allowing resource leaks when using exceptions](../ch10/m076-allowing-resource-leaks-when-using-exceptions.md)（例外路徑上的資源管理風險）
  - [Mistake 78：Using raw pointers to resources](../ch10/m078-using-raw-pointers-to-resources.md)（裸指標管理資源的種種陷阱）
- **所以呢**：解決了懸置指標的安全漏洞後，下一篇 Mistake 94 開始轉往程式碼簡潔度與可讀性——**寫回傳 `bool` 的判斷函式時，為什麼不該多宣告一個區域布林變數繞遠路？**
