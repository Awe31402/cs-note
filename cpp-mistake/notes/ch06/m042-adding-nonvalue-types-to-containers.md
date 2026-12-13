# Mistake 42：將非值型別放進 STL 容器（Adding nonvalue types to containers）

> 原書：Ch6 §6.7（Part 2 Transitional C++ ／ 第 6 章 Better premodern C++）｜分類：正確性（correctness）｜最低標準：C++98（現代替代 `std::unique_ptr`／`std::reference_wrapper` 為 C++11）

把衍生類別物件直接塞進 `std::vector<Base>` 不會報編譯錯誤，但多型行為會瞬間消失——因為容器每個槽位只配得下 `sizeof(Base)`，衍生類別的成員與動態型別在複製進容器的那一刻就被硬生生截斷（物件切片，object slicing）。另一方面，若胡亂塞進不符合容器要求的舊型別（如 C++98 的 `std::auto_ptr`）或直接放裸指標卻沒管好所有權，則會編譯失敗、記憶體洩漏，甚至因容器擴容留下懸置指標。

---

## 1. 基本概念

- **值語意（value semantics）與物件切片（object slicing）**：STL 容器預設以「值」直接儲存元素，每個槽位大小固定為 `sizeof(T)`。當你把 `Employee` 放進 `std::vector<Person>` 時，只會呼叫 `Person` 的複製建構子拷貝基底部分，衍生類別的 `salary` 成員與 `vptr` 動態型別全被切掉。
- **C++98 容器元素需求 vs C++11 移動語意**：在 C++98 時代，STL 容器要求元素必須同時可複製建構（CopyConstructible）且可複製指定（CopyAssignable），所以所有權會轉移的 `std::auto_ptr` 根本放不進 `std::vector`。從 **C++11 起**，STL 容器改為支援 **move-only（僅可移動）型別**，於是 `std::vector<std::unique_ptr<Person>>` 成為管理多型物件的黃金標準！
- **五種在容器中存放多型元素的方案比較** *(筆者補充)*：

| 方案 | 最低標準 | 保留多型？ | 所有權語意 | 主要風險／注意事項 |
| --- | --- | --- | --- | --- |
| `std::vector<Person>`（本篇錯誤） | C++98 | **否（切片）** | 容器擁有值 | 靜默截斷衍生類別，0 警告 |
| `std::vector<std::auto_ptr<Person>>` | C++98（C++17 移除） | 無法編譯 | 破壞複製語意 | 不符合 CopyConstructible，已廢棄 |
| `std::vector<Person*>`（原書 C++98 解法） | C++98 | 是 | **容器不擁有** | 存 `new` 物件極易洩漏；指向外部易懸置 |
| `std::vector<std::unique_ptr<Person>>` | C++11 | **是** | **容器獨佔擁有** | 須配 `virtual ~Person()`；0 洩漏（首選） |
| `std::vector<std::reference_wrapper<Person>>` | C++11 | **是** | **非擁有借用** | 不可為空；若借用另一 `vector` 元素仍須防擴容失效 |

> "The problem with the single vector is that it holds objects of the base type. Only sufficient room for a base class object is allocated for each element, slicing off the derived class data. This problem also appears when using arrays for the same problem. So much for polymorphic behavior!" — Ch6 §6.7 Mistake 42 / Analysis

---

## 2. 錯誤長什麼樣（全景）

![Mistake 42：容器存放多型元素的三種記憶體佈局與所有權對照](figs/m042-container-memory.png)

- **辨識特徵（code smell）**：
  - 宣告了 `std::vector<Base>` 並呼叫 `push_back(derivedObj)`，後續再透過 `v[i].virtualMethod()` 期待多型分派。
  - 在舊程式看到 `std::vector<std::auto_ptr<T>>`（編不過）或為了繞開切片被迫拆成 `vector<Person>`、`vector<Employee>` 好幾個平行的容器。
  - 使用 `std::vector<Base*>` 裝 `new Derived(...)` 卻在離開作用域前忘了手動迴圈 `delete`，或裝著指向另一個會擴容的 `std::vector` 元素的指標。
  - Sanitizer 訊息：對 `vector<Person*>` 裝 `new` 物件卻未手動 `delete`，LSan 立刻報出 `Direct leak of 88 byte(s) in 2 allocation(s)`；若借用另一個會擴容的 `vector` 元素，擴容後透過舊指標讀取會立即觸發 ASan `heap-use-after-free`。
- **出事層級**：**執行期（runtime）**（靜默物件切片失去多型、記憶體洩漏或懸置指標 UB）；`auto_ptr`／`vector<Person&>` 則於 **編譯期（compile time）** 報錯。

### 2.1 相關語言規則地圖

```text
C++98  std::vector<Base> 物件切片          ---- 槽位大小固定為 sizeof(Base)，衍生部分被截斷（本篇核心）
C++98  std::vector<Base*> + virtual ~Base  ---- 原書過渡解法（保留多型，但容器不負責釋放）
C++11  std::vector<std::unique_ptr<Base>>  ---- 支援 move-only 元素，容器自動獨佔管理生命週期（現代首選）
C++11  std::reference_wrapper<Base>        ---- 取代編不過的 std::vector<Base&>，明確表達「僅借用」
```

---

## 3. 判斷與修正流程

入口：在 code review 看到想用 STL 容器存放多型繼承體系物件，或看到容器元素是裸指標／`auto_ptr`。

```text
要把一組物件放進 STL 容器 ->
    所有元素都是同一具體型別（不需要多型）？
        是 -> 直接用值語意容器 std::vector<ConcreteType>（最簡單、快取最友善）  ## 4.1
    需要同一容器混合存放 Base 與多個 Derived（多型集合）？
        是 -> 確認基底類別已有 public virtual ~Base()（見 Mistake 57）           ## 4.3
              再決定所有權（Ownership）：
                  容器獨佔這些物件的生命週期 ->
                      C++11 起：std::vector<std::unique_ptr<Base>>（首選）       ## 4.4 / 4.5
                  多個地方共享生命週期 ->
                      C++11 起：std::vector<std::shared_ptr<Base>>（見 Mistake 9）## 4.5
                  物件由外部擁有，容器僅暫時「借用／索引」 ->
                      C++11 起：std::vector<std::reference_wrapper<Base>>        ## 4.4 / 4.5
                      （或觀察型裸指標 Base*，但務必確保來源容器不會擴容失效！）   ## 4.4 / 4.5
```

![為什麼「借用另一 vector 元素」的指標／參考包裝仍會變成懸置指標](figs/m042-reallocation-dangling.png)

---

## 4. 詳細分析

### 4.1 Problem：直接塞 `vector<Person>` 發生切片，試用 `auto_ptr` 又編不過（Listing 6.14）

> "Because of its ownership semantics, the developer was encouraged to use automatic pointers (auto_ptr) during programming. Boldly marching forward, the code was developed and tested. Its results could have been more encouraging." — Ch6 §6.7 Mistake 42 / Problem

⚠ 錯誤示範（節錄自原書 `Listing 6.14`，完整可編譯重現見 [`notes/ch06/code/m042-problem-slicing.cpp`](code/m042-problem-slicing.cpp)）：

```cpp
Person p("Sue");
Employee e("Jane", 123.45);

std::vector<Person> people;
people.push_back(p);
// ⚠ 物件切片！Employee 的 salary 與 Employee vptr 在複製進 vector<Person> 時被截斷
people.push_back(e);
for (int i = 0; i < people.size(); ++i)
    std::cout << people[i].toString() << '\n'; // 只印出 "Sue" 與 "Jane"，沒有薪資！

// std::vector<std::auto_ptr<Person>> persons; // C++98 也不合法，C++17 已移除
```

### 4.2 Analysis：為什麼切片與 `auto_ptr` 雙雙碰壁

> "Only data types that are both copy constructible and assignable can be inserted into containers. The auto_ptr type is neither. Because it supports exclusive ownership semantics, instances cannot be added to the vector—so much for newfangled ideas." — Ch6 §6.7 Mistake 42 / Analysis

這段歷史背景很重要：
- **`std::vector<Person>` 必然切片**：連續記憶體陣列每個格子只能塞下 `sizeof(Person)` bytes，無論怎麼寫 `virtual`，塞進去的元素靜態與動態型別都只剩 `Person`。
- **為什麼 C++98 的 `auto_ptr` 進不了容器**：`auto_ptr` 的複製建構子參數是非 const 的 `auto_ptr&`（因為複製時會偷走來源所有權），不符合 C++98 容器要求的正常複製語意，強行使用會導致排序或擴容時悄悄把元素掏空。

### 4.3 Solution：C++98 改放指標＋虛擬解構子，Modern C++ 改用智慧指標（Listing 6.15）

> "Containers should contain value types, either primitives, class types not mixed with derived class instances, or pointers (raw pointers in this case). Modern C++ has addressed the raw pointer problem, so this advice should only be used in premodern C++." — Ch6 §6.7 Mistake 42 / Solution

原書 `Listing 6.15` 在 C++98 脈絡下改用 `std::vector<Person*>` 並替 `Person` 補上 `virtual ~Person()`，讓 `people.push_back(&p)` 與 `people.push_back(&e)` 都能保留完整多型；而在 Modern C++（C++11 起），應該依所有權直接選用 `std::unique_ptr<Person>`（容器擁有）或 `std::reference_wrapper<Person>`（容器僅借用）。

### 4.4 實測（本機編譯執行）

以下以本機 `g++ 11.4.0` 搭配 `-fsanitize=address,undefined` 實測切片版（[`m042-problem-slicing.cpp`](code/m042-problem-slicing.cpp)）、裸指標洩漏陷阱（[`m042-raw-ptr-pitfalls.cpp`](code/m042-raw-ptr-pitfalls.cpp)）與現代解（[`m042-modern-solutions.cpp`](code/m042-modern-solutions.cpp)）：

**1. 物件切片重現（`Listing 6.14`）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch06/code/m042-problem-slicing.cpp -o /tmp/m042-slice && /tmp/m042-slice
=== 1. std::vector<Person>（發生切片，失去多型）===
Sue
Jane
=== 2. 拆成各自獨立的容器（失去統一多型集合的彈性）===
Sue
Jane gets paid 123.45
```

**2. `std::vector<Person*>` 裝 `new` 物件忘記手動 `delete`：LSan 立刻抓出 88 bytes 洩漏**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch06/code/m042-raw-ptr-pitfalls.cpp -o /tmp/m042-raw && /tmp/m042-raw
=== 陷阱 A：std::vector<Person*> 存放 new 物件，離開作用域不會自動 delete ===
Sue
Jane gets paid 123.45
==49994==ERROR: LeakSanitizer: detected memory leaks
Direct leak of 48 byte(s) in 1 object(s) ...
Direct leak of 40 byte(s) in 1 object(s) ...
SUMMARY: AddressSanitizer: 88 byte(s) leaked in 2 allocation(s).
```

**3. 正確方案（C++98 借用區域物件、C++11 `unique_ptr` 獨佔擁有、C++11 `reference_wrapper` 借用）：0 警告、0 洩漏**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch06/code/m042-modern-solutions.cpp -o /tmp/m042-good && /tmp/m042-good
=== 1. C++98 原書寫法：std::vector<Person*>（指向區域物件）===
Sue
Jane gets paid 123.45
  [~Employee] Jane
  [~Person] Jane
  [~Person] Sue

=== 2. Modern C++（獨佔所有權）：std::vector<std::unique_ptr<Person>> ===
Alice
Bob gets paid 987.65
  [~Person] Alice
  [~Employee] Bob
  [~Person] Bob

=== 3. Modern C++（非擁有借用）：std::vector<std::reference_wrapper<Person>> ===
Carol
Dave gets paid 555
  [~Employee] Dave
  [~Person] Dave
  [~Person] Carol
```

### 4.5 筆者補充：修正原書「容器元素必可複製」的過時說法與擴容懸置雷

*(筆者補充)*
1. **C++11 起不再要求容器元素必可複製**：原書 Analysis 與 Recommendations 第 1 條寫「放進容器的型別必須同時 CopyConstructible 與 CopyAssignable」，這只適用於 C++98。C++11 起 STL 容器全面支援 **MoveConstructible（僅可移動）型別**——`std::vector<std::unique_ptr<Person>>` 完全合法且是最推薦的寫法！
2. **借用型容器怕「來源 `vector` 擴容」**：不論是 `vector<Person*>` 還是 `vector<std::reference_wrapper<Person>>`，若裡面的元素指向另一個 `std::vector<Employee>` 裡的物件，一旦來源 `vector` 因 `push_back`/`emplace_back` 重新配置記憶體，所有借用指標與參考包裝都會立刻失效成懸置指標（見上方第二張圖）。
3. **原書小註記**：`Listing 6.14`／`6.15` 省略 `<iostream>`／`<memory>`／`<sstream>`／`<string>`／`<vector>`，多處 `for (int i = 0; i < v.size(); ++i)` 觸發 `-Wsign-compare`；此外 `Listing 6.15` 的 `vector<Person*>` 解構時**並不會**去 `delete` 裡面的指標（原書 Solution 文末說 `"containers copy and delete elements during construction and destruction"` 對裸指標容器容易造成誤解——容器只會銷毀指標本身，不會銷毀指標指向的物件）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 物件切片（object slicing） | 將衍生類別以傳值放進基底類別變數或容器，導致衍生資料成員與多型 `vptr` 被截斷 |
| 值型別（value type） | 具備正常複製／移動與獨立生命週期語意、直接存放在容器槽位中的型別 |
| 僅可移動型別（move-only type） | 刪除複製操作但提供移動操作的型別（如 `std::unique_ptr`），C++11 起可直接放入 STL 容器 |
| `std::reference_wrapper<T>` | `<functional>` 提供的可複製、不可為空的參考包裝，用來取代無法編譯的 `std::vector<T&>` |
| 迭代器／指標失效（invalidation） | 容器擴容搬遷記憶體後，原本指向舊元素的指標、參考與迭代器全部變成懸置（UB） |

---

## 6. 重點整理

**原書 Recommendations**
- 確認放進容器的元素符合容器的操作語意需求（C++98 要求可複製建構與複製指定；C++11 起支援僅可移動型別）。
- 容器應存放單一具體值型別或指標型別，避免直接將衍生類別物件塞進基底類別容器而發生切片。
- 在支援 Modern C++ 的環境中，優先採用現代智慧指標取代裸指標容器。

**筆者實務補充**
- 容器擁有物件就用 `std::vector<std::unique_ptr<Base>>`（配 `virtual ~Base()`）；只借用外部物件就用 `std::vector<std::reference_wrapper<Base>>` 並管好被借用物件的生命週期與擴容。

- **See also**：
  - [Mistake 6：Overusing index-based loops](../ch02/m006-overusing-index-based-loops.md)（改用 range-based for 遍歷容器）
  - [Mistake 8：Not using unique_ptrs for exclusive ownership](../ch02/m008-not-using-uniqueptrs-for-exclusive-ownership.md)（獨佔所有權智慧指標）
  - [Mistake 9：Not using shared_ptrs for shared ownership](../ch02/m009-not-using-sharedptrs-for-shared-ownership.md)（共享所有權智慧指標）
  - [Mistake 35：Preferring arrays to vectors](../ch05/m035-preferring-arrays-to-vectors.md)（用 STL 容器取代原始陣列）
  - [Mistake 57：Failing to use virtual destructors in polymorphic base classes](../ch08/m057-failing-to-use-virtual-destructors-in-polymorphic.md)（多型基底類別務必宣告虛擬解構子）
  - [Mistake 59：Attempting to use polymorphic array elements](../ch08/m059-attempting-to-use-polymorphic-array-elements.md)（陣列存放多型元素的步長錯位與切片陷阱）
- **所以呢**：把元素安全放進 STL 容器之後，最後一個要改掉的 C 語言肌肉記憶就是「拿整數索引 `i` 掃陣列」——下一篇 [Mistake 43](m043-favoring-indexes-over-iterators.md) 要看為什麼改用迭代器（與 range-based for／標準演算法）能一次消滅差一錯誤並解鎖所有容器。
