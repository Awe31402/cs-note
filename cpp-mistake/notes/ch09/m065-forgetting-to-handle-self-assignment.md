# Mistake 65：忘記處理自我指派（Forgetting to handle self-assignment）

> 原書：Ch9 §9.5（Part 3 Classic (premodern) C++ ／ 第 9 章 Class operations）｜分類：正確性（correctness）、效能（performance）｜最低標準：C++98

在管理動態資源的複製指派運算子（copy assignment operator）中，如果沒處理自我指派（self-assignment）就先 `delete` 舊資源再從來源複製，一旦來源與目標恰好是同一個物件，程式會先把自己的資料親手刪掉，緊接著再去讀取那塊已釋放的記憶體。這不只在寫 `a = a` 時會發生，在指標解參考（`*p1 = *p2`）與容器索引（`autos[i] = autos[j]`）中更是防不勝防，輕則當場當機，重則釀成靜默的資料損毀與未定義行為（undefined behavior, UB）。

---

## 1. 基本概念

- **自我指派（self-assignment）**：指派運算子的左側目標物件（`*this`）與右側來源參數（`rhs`）實際上是記憶體中的同一個物件（`this == &rhs`）。
- **別名（aliasing）**：透過不同的指標、參考或陣列索引存取同一個記憶體物件（例如 `*pcar1 = *pcar2`、`autos[i] = autos[j]`、或基底與衍生參考指向同一實體）。因為別名的存在，自我指派在真實程式中往往完全看不出來。
- **釋放後使用（use-after-free, UAF）**：對已經 `delete` 歸還給堆積（heap）的記憶體進行讀寫操作，屬於嚴重的未定義行為（UB），也是常見記憶體安全漏洞的根源。
- **四種自我指派防護與資源管理策略比較** *(筆者補充：整合原書解法與現代 C++ 例外安全實務)*：

| 策略 | 處理自我指派 | 例外安全等級 | 自我指派額外開銷 | 適用情境 |
| --- | --- | --- | --- | --- |
| 不檢查、先刪後建（本篇錯誤） | **失敗（UAF / UB）** | 無（拋例外後變懸空指標） | — | **絕對禁止** |
| 入口檢查 `this == &rhs`（原書解法） | 安全（直接返回） | 基本（若 `new` 拋例外，原資源已刪） | **零成本**（一次指標比較） | 自我指派頻繁或極在意效能、且已注意例外安全 |
| 先建新資源、成功後再刪舊資源 | 安全（無須特判） | **強例外安全（strong guarantee）** | 自我指派仍會多做一次複製 | 單一資源成員、不方便實作 `swap` 時 |
| Copy-and-swap 慣用法／RAII（`unique_ptr`） | **天然安全** | **強例外安全（strong guarantee）** | 自我指派會多做一次複製（可搭配檢查或優先選用 RAII） | **現代 C++ 推薦首選**（維護性與安全性最佳） |

> "However, a subtle problem can trip up developers when the assignment is between the same object. It might seem that self-assignment is not likely, but when using pointers, the actual object is much more obscure than named variables. If self-assignment is handled incorrectly, data can be lost, a crash could occur, or undefined behavior can be experienced." — Ch9 §9.5 Mistake 65

---

## 2. 錯誤長什麼樣（全景）

![自我指派（mustang = mustang 或 *p1 = *p2）的 Heap 記憶體變化](figs/m065-self-assign-heap.png)

- **辨識特徵（code smell）**：
  - `operator=` 內部管理裸指標（raw pointer）或動態資源，沒有任何 `if (this == &rhs)` 檢查，也沒有先複製再交換（copy-and-swap），第一件事就是直接 `delete ptr;`（或 `delete[] buf;`），下一行卻去存取 `rhs.ptr` 的內容。
  - 編譯器警告：`g++ 11.4.0 -Wall -Wextra` 對使用者自訂 `operator=` 的直接自我指派（`mustang = mustang;`）**不會發出任何警告**；`clang++` 雖有 `-Wself-assign-overloaded` 可抓出字面上的 `mustang = mustang;`，但對 `*p1 = *p2;` 或 `garage[i] = garage[j];` 一樣束手無策。
  - Sanitizer 訊息：開啟 `-fsanitize=address,undefined` 執行時，AddressSanitizer（ASan）會立刻在讀取 `car.engine->getVin()` 的那一刻報出 `ERROR: AddressSanitizer: heap-use-after-free` 並中止程式；未開 ASan 時則可能出現 glibc `double free or corruption`、`std::length_error` 當機，或更糟——悄悄讀到殘留舊資料看似沒事。
- **出事層級**：**執行期（runtime）**（堆積釋放後使用 UAF、記憶體損毀與未定義行為）。

### 2.1 相關語言規則地圖

```text
C++98  this == &rhs / copy-and-swap           ---- 經典自我指派防護與強例外安全慣用法（本篇主角）
C++98  delete nullptr                         ---- 標準保證 delete 空指標為無操作（no-op），無須外層 if
C++11  std::addressof(rhs)                    ---- 即使類別重載了 operator&，仍可安全取得真實位址
C++11  std::unique_ptr / Rule of Zero         ---- 以 RAII 智慧指標取代裸指標，從根本消除手動 delete 陷阱
```

---

## 3. 判斷與修正流程

入口：在 code review 看到一個管理動態記憶體（或檔案、鎖等獨佔資源）的類別正在實作複製指派運算子 `operator=`。

```text
檢查類別是否自己持有裸指標／手動管理資源？
    可以改用 std::unique_ptr / std::vector / 值成員嗎？
        可以 -> 改用標準 RAII 容器／智慧指標，遵守 Rule of Zero                 ## 4.5
        必須手寫 operator= ->
            是否先 delete 舊資源才讀取來源參數 rhs？
                是，且沒處理自我指派 -> 嚴重 UAF 漏洞！                          ## 4.1 / 4.2
            選擇修正方案：
                需要最簡明且自我指派零成本 ->
                    入口加 if (this == &rhs) return *this;，釋放後歸零 nullptr    ## 4.3 / 4.4
                    （注意：並檢查後續 new 拋例外是否破壞類別不變式）               ## 4.5
                需要同時滿足自我指派安全＋強例外安全（推薦） ->
                    改採 copy-and-swap 慣用法：operator=(T rhs) noexcept         ## 4.4 / 4.5
```

![自我指派與例外安全比較（Auto::operator=）](figs/m065-self-assign-seq.png)

---

## 4. 詳細分析

### 4.1 Problem：先刪除 `engine` 再從同一個物件讀取 VIN（Listing 9.14）

> "It is assumed that deleting the existing Engine is essential (and it is), so the code deletes it before the copy. Because the assignment source and target are the same, the attempt to obtain the VIN is an access to deleted data." — Ch9 §9.5 Mistake 65 / Problem

原書 `Listing 9.14` 設計了一個持有動態配置 `Engine*` 的 `Auto` 類別。開發者記得在覆寫指標前要先 `delete` 舊的 `Engine` 以免記憶體洩漏，卻忘了來源 `car` 與目標 `*this` 可能是同一個物件：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 9.14，補上 #include <string>）
#include <string>

class Engine {
private:
    std::string vin;
public:
    Engine(std::string vin) : vin(vin) {}
    std::string getVin() { return vin; }
};

class Auto {
private:
    Engine* engine;
public:
    Auto(Engine* engine) : engine(engine) {}
    Auto& operator=(const Auto& car) {
        // ⚠ 危險：自我指派時，this->engine 與 car.engine 是同一個指標！
        if (engine)
            delete engine;
        // ⚠ 讀取剛被 delete 掉的記憶體 -> Heap Use-After-Free（UB）
        engine = new Engine(car.engine->getVin());
        return *this;
    }
};

int main() {
    Engine* e1 = new Engine("123456789");
    Auto mustang(e1);
    mustang = mustang; // 觸發自我指派災難
}
```

只要平時測試都是 `carA = carB;`（兩個不同物件），這段程式碼永遠表現正常；可是一旦碰到自我指派，災難立刻引爆。

### 4.2 Analysis：為什麼平時都沒事，一撞到就當機或靜默損毀

> "The two objects will not be identical in many assignment cases, so this code works without issue. But in this case, the source and target are the same object. This case is self-assignment, and now the code causes a problem." — Ch9 §9.5 Mistake 65 / Analysis

當 `mustang = mustang;`（或 `mustang = alias;`）執行時：
1. 成員函式內的 `this` 與參數 `&car` 指向同一塊 `Auto` 物件，因此 `this->engine` 和 `car.engine` 存的是**完全相同的堆積位址**。
2. `delete engine;` 呼叫 `Engine::~Engine()`（連同內部的 `std::string vin` 緩衝區一起釋放）並把這塊 32-byte 記憶區塊還給堆積配置器。
3. 下一行 `car.engine->getVin()` 解參考這個剛變成懸空指標（dangling pointer）的位址，試圖複製已經被銷毀的 `std::string`。在 glibc 配置器下，剛釋放區塊的前幾個位元組已被覆寫成 free-list（tcache）中繼資料，導致讀出錯亂的字串指標或天文數字般的長度，進而拋出 `std::length_error` 或直接觸發 `double free or corruption`。
4. 正如原書所說，**當場當機反而是「好日子（a good day）」**；最可怕的是某些平台或短字串最佳化（SSO）下，已釋放記憶體剛好還沒被覆寫，程式悄悄帶著損毀狀態繼續跑下去，釀成難以追蹤的幽靈 bug。

### 4.3 Solution：檢查 `this == &car` 並於釋放後歸零指標（Listing 9.15）

> "What is needed is code that checks whether the receiving object and the parameter object are identical. In this case, the deletion should not occur. Nothing should occur in this case." — Ch9 §9.5 Mistake 65 / Solution

原書 `Listing 9.15` 在 `operator=` 入口加上身份比對（identity test）：若來源與目標位址相同就直接回傳 `*this`，既避免誤刪自身資源，又省下無意義的釋放與重新配置。此外，原書也提醒在 `delete` 之後應立刻將指標歸零（C++11 起用 `nullptr` 取代 `0`）：

```cpp
// 正確寫法（節錄自原書 Listing 9.15，補上 #include <string> 並改用 nullptr）
class Auto {
private:
    Engine* engine;
public:
    Auto(Engine* engine) : engine(engine) {}
    Auto& operator=(const Auto& car) {
        // 1. 先檢查自我指派：若為同一個物件，立刻退出不做任何刪除或複製
        if (this == &car)
            return *this;
        // 2. 確認非自我指派後才釋放舊資源，並立刻將指標設為 nullptr
        if (engine) {
            delete engine;
            engine = nullptr;
        }
        // 3. 安全存取有效的來源資料並建立新資源
        engine = new Engine(car.engine->getVin());
        return *this;
    }
};
```

原書同時提醒，別以為「沒人會傻到寫 `mustang = mustang;`」就可以偷懶省略這項檢查——實務上自我指派幾乎都藏在**指標別名**與**容器索引**後面：

```cpp
autos[i] = autos[j];   // 當 i == j 時即為自我指派
*pcar1 = *pcar2;       // 當兩指標指向同一個物件時即為自我指派
```

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch09/code/m065-self-assign-bug.cpp`](code/m065-self-assign-bug.cpp) 與 [`notes/ch09/code/m065-self-assign-fixed.cpp`](code/m065-self-assign-fixed.cpp)）。

**1. 錯誤版（無 sanitizer）：釋放後讀到被 glibc tcache 覆寫的錯亂字串長度，直接拋出 `std::length_error` 當機**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch09/code/m065-self-assign-bug.cpp -o /tmp/m065-bad-noasan && /tmp/m065-bad-noasan
指派前 VIN: 12345678901234567
terminate called after throwing an instance of 'std::length_error'
  what():  basic_string::_M_create
Aborted (core dumped)
```

**2. 錯誤版（開啟 ASan／UBSan）：精準抓出 `heap-use-after-free`，指出第 23 行釋放、第 24 行讀取**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch09/code/m065-self-assign-bug.cpp -o /tmp/m065-bad && /tmp/m065-bad
指派前 VIN: 12345678901234567
=================================================================
==37646==ERROR: AddressSanitizer: heap-use-after-free on address 0x503000000070 at pc 0x55f65f75bac1 bp 0x7ffdc6c3b3f0 sp 0x7ffdc6c3b3e0
READ of size 8 at 0x503000000070 thread T0
    #0 0x55f65f75bac0 in std::__cxx11::basic_string<char, ...>::_M_data() const /usr/include/c++/11/bits/basic_string.h:195
    #1 0x55f65f75b42f in std::__cxx11::basic_string<char, ...>::basic_string(...) /usr/include/c++/11/bits/basic_string.h:459
    #2 0x55f65f759ff5 in Engine::getVin[abi:cxx11]() const notes/ch09/code/m065-self-assign-bug.cpp:10
    #3 0x55f65f75a3ca in Auto::operator=(Auto const&) notes/ch09/code/m065-self-assign-bug.cpp:24
    #4 0x55f65f759951 in main notes/ch09/code/m065-self-assign-bug.cpp:40
...
0x503000000070 is located 0 bytes inside of 32-byte region [0x503000000070,0x503000000090)
freed by thread T0 here:
    #0 0x7fd2c98b724f in operator delete(void*, unsigned long) ...
    #1 0x55f65f75a2fd in Auto::operator=(Auto const&) notes/ch09/code/m065-self-assign-bug.cpp:23
    #2 0x55f65f759951 in main notes/ch09/code/m065-self-assign-bug.cpp:40
SUMMARY: AddressSanitizer: heap-use-after-free ...
```

**3. 修正版（`this == std::addressof(car)` 與 `Copy-and-Swap` + ASan／UBSan）：0 警告、0 洩漏、別名與容器索引皆安全**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch09/code/m065-self-assign-fixed.cpp -o /tmp/m065-good && /tmp/m065-good
=== 1. AutoChecked（this == std::addressof(car) 檢查）===
自我指派後 mustang VIN: 12345678901234567
garage[0] VIN: VIN-AAA-0001

=== 2. AutoCopySwap（copy-and-swap 慣用法）===
自我指派後 camaro VIN: 98765432109876543
一般指派後 camaro VIN: 55555555555555555
```

### 4.5 筆者補充：強例外安全（Copy-and-Swap）、`std::addressof` 與原書勘誤

*(筆者補充)* 原書給出的 `if (this == &car)` 是最直覺的入門解法，但若把標準拉到現代產品級 C++，還有四個關鍵細節要補齊：

1. **強例外安全（strong exception safety）與 Copy-and-Swap 慣用法**：在 `Listing 9.15` 中，即便通過了 `this == &car` 檢查，程式仍先執行 `delete engine; engine = nullptr;` 才呼叫 `new Engine(...)`。萬一 `new Engine(...)` 記憶體不足拋出 `std::bad_alloc`（或建構過程拋出其他例外），原本的 `Engine` 已經被刪掉回不去了，`Auto` 物件從此變成 `engine == nullptr` 的半殘狀態。改採 **copy-and-swap 慣用法**（見 [`code/m065-self-assign-fixed.cpp`](code/m065-self-assign-fixed.cpp) 的 `AutoCopySwap`）：
   ```cpp
   // 參數傳值先完成新資源複製；函式內僅做 noexcept 指標交換，離開時自動釋放舊資源
   AutoCopySwap& operator=(AutoCopySwap car) noexcept {
       swap(*this, car);
       return *this;
   }
   ```
   不僅天然免疫自我指派，若複製配置拋例外更會在動到 `*this` 之前就安全中斷，一次達成「自我指派安全＋強例外安全＋零重複程式碼」。
2. **泛型程式碼改用 `std::addressof(car)`（C++11 `<memory>`）**：若某個類別重載了單目取址運算子 `operator&`，寫 `this == &car` 可能呼叫到重載函式而失效；改用 `this == std::addressof(car)` 可保證取得物件真實記憶體位址。另外，`delete nullptr;` 在 C++ 標準中明確保證安全無害，`if (engine)` 外層判斷其實可以省略。
3. **終極解法是 RAII（`std::unique_ptr` 或直接以值持有 `Engine`）**：只要不裸用 `new`/`delete`（見 Mistake 77、Mistake 78），就幾乎不需要自己煩惱自我指派的記憶體釋放順序。
4. **原書小註記／勘誤**：
   - `Listing 9.14` 與 `Listing 9.15` 皆省略了 `#include <string>`。
   - 兩份 listing 中的 `Auto` 類別雖然持有動態配置的 `Engine*`，卻**未宣告解構子 `~Auto()` 與複製建構子**（違反 Rule of Three，見 Mistake 47），直接編譯 `Listing 9.15` 搭配 LSan 執行會回報 `e1` 記憶體洩漏；此外 `Listing 9.15` 未檢查 `car.engine` 是否為空指標，且 `Engine::getVin()` 漏標 `const`。本機範例已一併補齊。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 自我指派（self-assignment） | 將物件指派給它自己（`this == &rhs`），常因指標或容器索引別名而隱晦發生 |
| 別名（aliasing） | 透過兩個以上的指標、參考或索引存取記憶體中的同一個物件 |
| 釋放後使用（use-after-free, UAF） | 存取已被 `delete` 釋放的堆積記憶體，屬嚴重的未定義行為與資安漏洞 |
| 懸空指標（dangling pointer） | 指向已被釋放或生命週期已結束之記憶體位址的無效指標 |
| 複製並交換慣用法（copy-and-swap idiom） | 先建立副本再以 `noexcept` 交換指標／狀態，藉此同時達成自我指派安全與強例外安全的 C++ 慣用法 |
| 強例外安全保證（strong exception safety） | 操作若拋出例外，物件狀態將完整回滾至呼叫前，絕不留下半殘狀態 |

---

## 6. 重點整理

**原書 Recommendations**
- 出於正確性與效能考量，在每一個複製指派與複合指派運算子中都應檢查自我指派。
- 刪除動態資源後，務必將對應指標設為空指標（`nullptr`），避免殘留懸空指標。
- 一旦發現目標物件與來源物件相同，應立即退出函式，不刪除也不重新配置資源。
- 隨時提防透過指標（`*p1 = *p2`）或容器元素（`autos[i] = autos[j]`）產生的隱晦自我指派。

**筆者實務補充**
- 若需手寫管理動態資源的 `operator=`，優先採用 **copy-and-swap 慣用法**（或先配置新資源成功後再釋放舊資源），把自我指派安全與強例外安全一次到位；能用 `std::unique_ptr` 或值語意取代裸指標時則更應優先改用 RAII。
- 開發與 CI 階段務必開啟 `-fsanitize=address,undefined`（ASan／UBSan），第一時間攔截這類 `heap-use-after-free`。

- **See also**：
  - [Mistake 47：Failing to code the big 3](../ch07/m047-failing-to-code-the-big-3.md)（管理資源的類別必須成套處理大三元／大五元）
  - [Mistake 55：Misunderstanding shallow and deep copy semantics](../ch08/m055-misunderstanding-shallow-and-deep-copy-semantics.md)（深複製與資源所有權管理）
  - [Mistake 64：Not returning a reference from copy assignment operators](m064-not-returning-a-reference-from-copy-assignment.md)（複製指派運算子的正確回傳型別）
  - [Mistake 77：Failing to use the RAII pattern](../ch10/m077-failing-to-use-the-raii-pattern.md)／[Mistake 78：Using raw pointers to resources](../ch10/m078-using-raw-pointers-to-resources.md)（用 RAII 與智慧指標取代裸指標）
- **所以呢**：搞定了複製指派的回傳型別與自我指派陷阱，類別的「指派」介面終於穩妥了；接下來 Mistake 66 要看另一組表面幾乎長得一樣、實際回傳型別與效能卻天差地遠的運算子——**前置 `++x` 與後置 `x++` 該怎麼區分與實作？**
