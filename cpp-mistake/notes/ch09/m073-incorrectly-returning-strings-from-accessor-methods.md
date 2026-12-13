# Mistake 73：從存取子方法不當回傳字串（Incorrectly returning strings from accessor methods）

> 原書：Ch9 §9.13（Part 3 Classic (premodern) C++ ／ 第 9 章 Class operations）｜分類：效能（performance）與正確性（correctness）｜最低標準：C++98

在 C++ 裡，`std::string` 不像 Java 或 Python 的字串那樣不可變（immutable），而是可以隨時原地修改的可變物件。如果你為了避免字串複製開銷，直接讓存取子回傳**非 `const` 參考**（`std::string& getName()`），就會把類別的 `private` 成員當成可讀可寫的別名直接交到呼叫端手上——對方只要對拿到的變數做一次 `+=`，就會在編譯器零警告下繞過所有封裝與驗證，直接竄改物件內部資料。

---

## 1. 基本概念

- **C++ 的 `std::string` 是可變的（mutable）**：呼叫 `name += "x"`、`name.clear()` 或 `name[0] = 'Z'` 都會直接修改該字串物件的內容，而不是產生新字串。
- **參考是別名（alias），不是複本（copy）**：宣告 `std::string& ref = sam.getName();` 後，`ref` 與 `sam.name` 共用**完全相同的記憶體位址**，改動 `ref` 就等同直接改動 `sam` 裡面的私有成員。
- **存取子回傳 `std::string` 成員的四種常見方式比較** *(筆者補充：完整對照效能、封裝與生命週期風險)*：

| 回傳簽章 | 複製／配置開銷 | 能否保護 `private` 封裝？ | 暫時物件懸空參考風險 | 適用時機 |
| --- | --- | --- | --- | --- |
| `std::string& getName()` | 零複製 | **完全破壞！**（外部可直接竄改） | 有 | **⚠ 錯誤示範**（存取子絕不應這樣寫） |
| `const std::string& getName() const` | 零複製 | **安全**（編譯期禁止透過回傳值修改） | **有**（若對暫時物件綁定參考，詳見 §4.5） | **原書推薦**：直接回傳物件既有的 `std::string` 成員 |
| `std::string getName() const` | 可能配置並複製（短字串受 SSO 減輕） | **安全**（呼叫端只拿到獨立複本） | **無** | 計算型存取子（如組合姓名）或常對暫時物件呼叫的 API |
| `std::string_view getName() const`（C++17） | 零複製（只傳指標＋長度） | **安全**（唯讀視圖） | **有**（視圖不可活得比原物件久） | C++17+ 不想把介面綁死在底層必為 `std::string` 時（注意不保證結尾有 `'\0'`） |

> "Using the class well is important, since many user-written classes have at least one instance variable of this type. C++ is one of the few languages that does not make strings immutable, so this introduces a subtle problem for correctness." — Ch9 §9.13 Mistake 73

---

## 2. 錯誤長什麼樣（全景）

![存取子回傳 std::string 的別名效應與封裝保護](figs/m073-return-string-alias.png)

- **辨識特徵（code smell）**：
  - 類別的查詢方法（如 `getName()`、`getTitle()`、`getItems()`）回傳**非 `const` 參考**（`std::string&`、`std::vector<T>&`）或**非 `const` 指標**（`std::string*`），同時函式尾端也沒辦法加上 `const`（因為從 `const` 成員函式回傳非 `const` 成員參考會編譯失敗）。
  - 呼叫端寫出 `std::string& name = sam.getName(); name += "x";` 或 `sam.getName().clear();`，`-Wall -Wextra` 完全不警告。
  - 若進一步回傳 `const std::string&` 卻誤把暫時物件的回傳值存成參考（`const std::string& r = makePerson().getName();`），ASan 會立刻報出 `AddressSanitizer: heap-use-after-free`。
- **出事層級**：**執行期（runtime）**（靜默破壞私有成員與類別不變式；若發生懸空參考則為執行期未定義行為 UB）。

### 2.1 相關語言規則地圖

```text
C++98  const T& accessor() const              ---- 零複製＋編譯期唯讀雙重保護（本篇主角）
C++98  reference aliasing / private bypass    ---- 存取控制（private）只檢查名稱查找，不擋已交出去的參考或指標
C++11  ref-qualifiers (& / &&)                ---- 可區分左值回傳 const string&、右值暫時物件回傳 string 避免懸空參考
C++17  std::string_view (<string_view>)       ---- 零複製唯讀字串視圖，介面不綁定底層一定要存 std::string
```

---

## 3. 判斷與修正流程

入口：在類別中撰寫或檢視一個回傳 `std::string`（或其他大型類別成員）的存取子方法。

```text
先確認：這個存取子是否真的必要？（見 Mistake 51）
    必要 -> 回傳的字串是「直接對應某個現成成員變數」還是「即時組裝的新字串」？
        即時組裝的區域變數（如 firstName + " " + lastName）->
            必須回傳值 std::string（絕不可回傳區域變數參考，見 Mistake 84）
        既有的成員變數（如 private std::string name）->
            需要避免複製成本嗎？
                需要 -> 宣告為 const std::string& getName() const        ## 4.1 / 4.2 / 4.3
                        （C++17+ 若不想綁死底層型別，亦可評估 std::string_view）  ## 4.5
                        呼叫端如何接值？
                            純讀取   -> const std::string& name = obj.getName();  ## 4.3 / 4.4
                            需要修改 -> std::string copy = obj.getName();         ## 4.4
                        ⚠ 確認不會把「暫時物件」的回傳參考留存超過完整敘述！     ## 4.5
                不介意小複製成本，或物件常以暫時值回傳 ->
                    直接回傳值 std::string getName() const（完全免除生命週期風險） ## 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：為了效能回傳非 `const` 參考，意外讓呼叫端竄改私有資料（Listing 9.32）

> "The developer assigned to this task recently learned about the power of references and chose to return a reference to the name instance variable to help performance. References are faster than copies, but they have some drawbacks." — Ch9 §9.13 Mistake 73 / Problem

原書 `Listing 9.32` 模擬一位剛學到「參考比複製快」的開發者，把 `Person::getName()` 寫成回傳 `std::string&`。結果呼叫端拿到 `name` 後加上 `"x"`，自以為改的是區域複本，實際上卻改掉了 `sam` 內部的私有欄位：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 9.32，補齊標頭檔）
#include <iostream>
#include <string>

class Person {
private:
    std::string name;
    int age;
public:
    Person(const std::string& name, int age) : name(name), age(age) {}
    // ⚠ 錯誤：回傳非 const 參考，等於把 private 成員的寫入權限拱手讓人
    std::string& getName() { return name; }
    int getAge() { return age; }
};

int main() {
    Person sam("Samantha", 26);
    std::string& name = sam.getName();
    // ⚠ 直接修改了 sam 的私有成員 name！
    name += "x";
    std::cout << sam.getName() << " is " << sam.getAge() << " years old\n";
    return 0;
}
```

程式編譯時毫無警告，執行後卻印出 `Samanthax is 26 years old`——`private` 關鍵字在這裡完全形同虛設。

### 4.2 Analysis：為什麼 `private` 擋不住你親手交出去的參考

> "A reference is a different name for the same thing (entity)—an alias. If the alias is modified, the entity is modified. The desire for an efficient implementation obscured the fact that the actual instance variable is exposed." — Ch9 §9.13 Mistake 73 / Analysis

C++ 的存取控制（`private` / `protected` / `public`）只在**編譯期檢查成員名稱是否可見**，並不會在執行期監控記憶體位址。一旦類別成員函式自己把 `name` 的非 `const` 參考（或非 `const` 指標）交出去，外部就取得了與 `sam.name` 完全相同位址的可變別名（alias）。這不只是 `std::string` 的問題，**任何非基本型別成員**（如 `std::vector`、自訂類別）只要從存取子回傳非 `const` 參考或指標，都會爆發一模一樣的封裝破口。

### 4.3 Solution：回傳 `const std::string&` 並將方法標記為 `const`（Listing 9.33）

> "The way to gain the performance of a reference and the unassailability of a private instance variable is to ensure a const reference is returned for the std::string variable, as shown in listing 9.33. If the reference is stored in some local variable, the compiler ensures it must also be constant. Therefore, an attempt to modify the data through the reference results in a compilation error." — Ch9 §9.13 Mistake 73 / Solution

解法兼顧了效能與正確性：把回傳型別改為 `const std::string&`，同時把存取子本身標成 `const` 成員函式（呼應 Mistake 70）：

```cpp
// 正確寫法（節錄自原書 Listing 9.33，補齊標頭檔）
class Person {
private:
    std::string name;
    int age;
public:
    Person(const std::string& name, int age) : name(name), age(age) {}
    // 兩個 const 各司其職：回傳唯讀參考（零複製）＋保證函式本身不改狀態
    const std::string& getName() const { return name; }
    int getAge() const { return age; }
};

int main() {
    Person sam("Samantha", 26);
    // 呼叫端若以參考承接，編譯器強制必須為 const std::string&
    const std::string& name = sam.getName();
    // name += "x";  // 編譯失敗！保護私有成員不被篡改
    std::cout << name << " is " << sam.getAge() << " years old\n";
    return 0;
}
```

此外原書也提醒一個語意重點：呼叫端若把存取子拿到的資料複製出來再修改（`std::string copy = sam.getName(); copy += "x";`），雖然不會破壞 `sam`，但那份區域變數已經與原物件的語意脫節，使用時要清楚它不再代表 `sam` 當前的姓名。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch09/code/m073-mutable-string-ref.cpp`](code/m073-mutable-string-ref.cpp) 與 [`notes/ch09/code/m073-const-string-ref.cpp`](code/m073-const-string-ref.cpp)）。

**1. 錯誤版（`Listing 9.32`）：印出位址直接證明 `name` 就是 `sam.name` 的別名**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch09/code/m073-mutable-string-ref.cpp -o /tmp/m073-bad && /tmp/m073-bad
修改前 sam.getName() = Samantha
&name          = 0x7fff21be9da0
&sam.getName() = 0x7fff21be9da0（位址完全相同！）
修改後: Samanthax is 26 years old
```

**2. 修正版（`Listing 9.33` + ASan/UBSan）：零複製唯讀，且明確複製不影響原物件**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch09/code/m073-const-string-ref.cpp -o /tmp/m073-good && /tmp/m073-good
[唯讀參考] Samantha is 26 years old
  &name == &sam.getName() ? true（零複製）
[明確複製] localCopy = Samanthax，原物件 sam.getName() 仍為 Samantha
```

**3. 修正版嘗試寫入 `name += "x"`：編譯期立刻報錯攔截**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -DDEMO_MUTATE_ERROR notes/ch09/code/m073-const-string-ref.cpp -o /tmp/m073-err
notes/ch09/code/m073-const-string-ref.cpp: In function ‘int main()’:
notes/ch09/code/m073-const-string-ref.cpp:23:10: error: no match for ‘operator+=’ (operand types are ‘const string’ {aka ‘const std::__cxx11::basic_string<char>’} and ‘const char [2]’)
   23 |     name += "x";  // 編譯失敗：不可修改 const std::string&
      |     ~~~~~^~~~~~
```

### 4.5 筆者補充：暫時物件懸空參考（ASan 實測）、`std::string_view` 與原書小註記

*(筆者補充)* 回傳 `const std::string&` 雖是經典解法，但在現代 C++ 實務上有三個進階細節務必掌握：

1. **最大隱藏陷阱：對暫時物件（rvalue）綁定 `const std::string&` 會變成懸空參考（dangling reference）！**
   很多人誤以為「`const&` 會延長暫時物件的生命週期」，但這條規則**只適用直接綁定在暫時物件本身**，**不適用**綁定在「呼叫暫時物件成員函式所回傳的參考」上！寫出 `const std::string& dangling = makeLongNamedPerson().getName();` 後，暫時 `Person` 物件在分號結束瞬間就會被解構，`dangling` 立刻指向已釋放記憶體。以下為本機 [`notes/ch09/code/m073-dangling-ref-demo.cpp`](code/m073-dangling-ref-demo.cpp) 搭配 ASan 的真實抓包結果：

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch09/code/m073-dangling-ref-demo.cpp -o /tmp/m073-dang && /tmp/m073-dang
=================================================================
==37883==ERROR: AddressSanitizer: heap-use-after-free on address 0x504000000010 at pc 0x7f764d04008f bp 0x7ffe17f5d8f0 sp 0x7ffe17f5d098
READ of size 33 at 0x504000000010 thread T0
    #0 0x7f764d04008e in __interceptor_fwrite ...
    #2 0x5576ad04d913 in main notes/ch09/code/m073-dangling-ref-demo.cpp:23
0x504000000010 is located 0 bytes inside of 34-byte region [0x504000000010,0x504000000032)
freed by thread T0 here:
    ...
    #7 0x5576ad04ddc7 in Person::~Person() notes/ch09/code/m073-dangling-ref-demo.cpp:6
    #8 0x5576ad04d8b8 in main notes/ch09/code/m073-dangling-ref-demo.cpp:21
```

   若類別經常以工廠函式回傳暫時物件，可用 C++11 **參考限定詞（ref-qualifiers）**提供重載，徹底根除這個問題：
   ```cpp
   const std::string& getName() const &  { return name; }            // 左值物件：零複製回傳 const&
   std::string        getName() &&       { return std::move(name); } // 右值暫時物件：安全移出，絕不懸空
   ```
2. **C++17 `std::string_view` 與回傳值取捨**：回傳 `const std::string&` 會把公開介面綁死在「類別內部必須存有一個 `std::string` 成員」上（一旦日後改由 `firstName` + `lastName` 即時組裝，就無法再回傳 `const std::string&`）。若底層是連續字元緩衝區（如 `std::string`、`char[]`、字串字面值）且不需 NUL 結尾保證，C++17 起可評估回傳 `std::string_view`——同樣零複製唯讀，但仍須遵守「視圖不可活得比原物件久」的生命週期規則。而現代主流標準庫對短字串（通常 ≤ 15 bytes）有 SSO（Small String Optimization），若 API 單純或呼叫頻率不高，回傳值 `std::string` 換取完全免除懸空參考往往也很划算。
3. **原書小註記**：`Listing 9.32` 與 `Listing 9.33` 皆省略了 `#include <iostream>` 與 `#include <string>`；此外 `Listing 9.32` 的 `getAge()` 亦漏標 `const`（已在 `Listing 9.33` 修正）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 別名（alias） | C++ 參考（reference）的本質：與原物件共用同一塊記憶體位址的另一個名字 |
| 常數參考（`const` reference） | 透過 `const T&` 零複製存取原物件，同時由編譯器禁止透過該參考修改物件狀態 |
| 不可變字串（immutable string） | 如 Java／Python 字串般建立後不可原地修改的字串模型；C++ 的 `std::string` 為可變（mutable） |
| 懸空參考（dangling reference） | 指向已解構或已釋放物件的參考，存取它屬於未定義行為（UB） |
| 短字串最佳化（SSO, Small String Optimization） | `std::string` 實作將短字串直接存放在物件內部緩衝區、免去 heap 配置的常見最佳化 |

---

## 6. 重點整理

**原書 Recommendations**
- 為了效能，從存取子回傳 `std::string` 實例變數時應使用參考（避免不必要的記憶體配置與複製）；為了正確性，該參考**務必宣告為 `const`**，防止呼叫端無意間竄改物件私有狀態。
- 時刻牢記「參考就是別名」——它代表的是原始資料本身，而不是複本。

**筆者實務補充**
- 回傳 `const std::string&` 時別忘了順手幫存取子本身加上尾端 `const`（`const std::string& getName() const`），並將同一原則推廣到所有非基本型別成員（如 `std::vector`、自訂類別）。
- 絕不要把回傳 `const std::string&`（或 `std::string_view`）的存取子結果綁定到來自**暫時物件**的區域參考上；必要時加上 `&`／`&&` 參考限定詞重載，或直接傳值回傳以換取生命週期安全。

- **See also**：
  - [Mistake 51：Writing nonessential accessors](../ch08/m051-writing-nonessential-accessors.md)（先思考是否真的需要暴露這個存取子）
  - [Mistake 70：Failing to mark nonmutating methods constant](m070-failing-to-mark-nonmutating-methods-constant.md)（存取子本身必須標記為 `const` 成員函式）
  - [Mistake 84：Returning pointers or references to local objects](../ch11/m084-returning-pointers-or-references-to-local-objects.md)（回傳區域變數參考造成懸空參考的另一類經典錯誤）
- **所以呢**：Mistake 73 為第 9 章「類別操作（Class operations）」畫下句點——從變數遮蔽、複製語意、運算子設計到函式邊界與回傳常數參考，我們已經補齊了類別介面的全套護欄；下一章將進入第 10 章「例外與資源管理（Exceptions and resources）」，先從 [§10.1 Using exceptions](../ch10/10.1-using-exceptions.md) 釐清何時該用例外、以及為什麼 C++ 程式必須具備例外安全思維。
