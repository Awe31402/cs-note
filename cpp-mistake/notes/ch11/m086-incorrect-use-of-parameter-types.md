# Mistake 86：錯誤使用參數型別（Incorrect use of parameter types）

> 原書：Ch11 §11.6（Part 3 Classic (premodern) C++ ／ 第 11 章 Functions and coding）｜分類：效能（performance）／可讀性（readability）｜最低標準：C++98（`std::string_view` 需 C++17）

在 C++ 中把物件傳進函式時，如果隨手把大型物件（例如 `std::string` 或容器）用傳值（pass by value）傳入，每次呼叫都會白白付出堆疊複製、堆積配置與解構成本；反之，如果為了省複製而隨便改用非 `const` 參考或指標，函式裡一個不起眼的筆誤就會靜默破壞呼叫端的原始資料，而且指標語法還藏著極易踩雷的解參考陷阱。

---

## 1. 基本概念

選擇參數型別時，原書提出三個必須同時考量的維度：**大小（size）**、**用途（usage）** 與 **安全性（safety）**：

- **大小（size）**：在 64 位元平台上，指標與參考本身只佔 **8 bytes**；而一個 `std::string` 物件本身在常見實作（如 libstdc++）就佔 **32 bytes**，若字串超過小型字串最佳化（Small String Optimization, SSO）門檻，傳值還會觸發額外的堆積配置（`new`）與深複製，離開函式時再多一次解構與 `delete`。相對地，內建型別（如 `int`、`double`、`bool`）不大於 8 bytes 且無非平凡複製建構子，直接傳值反而最快最乾淨。
- **用途（usage）**：先問清楚這個參數是**唯讀輸入（in）**、**就地修改（in-out）**，還是**輸出（out）**。若是唯讀輸入，不該讓函式有機會改動原資料；若是就地修改大型容器（如排序），則必須傳址（參考或指標）。
- **安全性（safety）**：只要函式**不應該**修改呼叫端的資料，就一定要加上 **`const`**，讓編譯器在編譯期把任何誤改擋下來。比起指標，參考不可為空（non-null）且語法直覺，通常是更安全乾淨的選擇。
- **五種常見參數傳遞方式完整對照表** *(筆者補充：涵蓋原書討論與 C++17 `std::string_view`)*：

| 參數型別 | 傳入大小（x86-64） | 可修改原資料？ | 可為空？ | 傳入 `"literal"` 會配置堆積嗎？ | 適用情境 |
| --- | --- | --- | --- | --- | --- |
| 傳值 `T` | `sizeof(T)`＋深複製 | 否（改的是副本） | 否 | 若 `T` 為 `std::string` 會配置 | 內建型別、`≤ 2 * sizeof(void*)` 且平凡可複製的小型別（或 sink 轉移所有權） |
| `const T&` | 8 bytes（位址） | 否（編譯期禁止） | 否 | 若 `T` 為 `std::string` 且字面值超 SSO，**會建立暫時物件並配置** | 大型／非平凡複製物件的**唯讀輸入首選（C++98 起）** |
| `T&` | 8 bytes（位址） | **是** | 否 | 不適用（無法繫結右值字面值） | 明確需要**就地修改**呼叫端物件（in-out，如 `sort(vec)`） |
| `T*` | 8 bytes（位址） | **是**（除非 `const T*`） | **是（須判空）** | 不適用 | **可選（optional）物件**、C 介面相容，或需要重新指向別處時 |
| `std::string_view`（C++17，傳值） | 16 bytes（`{ptr, len}`，走暫存器） | 否（唯讀視圖） | 可為空視圖（`empty()`） | **不會（0 配置！）** | **現代 C++ 唯讀字串參數首選**：通吃 `std::string`、`const char*` 與子字串 |

> "C++ allows parameters to be passed by value, pointer, or reference. Choosing correctly is essential. Three aspects of using parameters well are their size, usage, and safety." — Ch11 §11.6 Mistake 86 / 開頭導論

---

## 2. 錯誤長什麼樣（全景）

![傳遞 std::string 的四種參數型別記憶體佈局比較](figs/m086-param-passing-layout.png)

- **辨識特徵（code smell）**：
  - 函式簽章直接以傳值接收 `std::string`、`std::vector<T>` 或大型自訂類別，函式體內卻只是唯讀它（沒打算搬移或修改副本）。
  - 函式明明只做讀取（例如字串拼接 `catenate`），卻寫成 `std::string& b` 或 `std::string* c`，既不標 `const` 又沒判空。
  - 指標與下標運算子混用（如 `std::string* c` 卻寫成 `c[0] = 'z'`）——編譯完全通過，實際上 `c[0]` 是對指標做陣列索引取出整個 `*c` 物件，並呼叫 `std::string::operator=(char)` 把**整條字串覆寫成單一字元 `"z"`**！
  - **編譯器警告**：以上三種錯誤在 `-Wall -Wextra` 下**全部零警告**（靜態分析工具如 `clang-tidy` 的 `performance-unnecessary-value-param` 才會提醒傳值問題）。
- **出事層級**：**執行期（runtime）**（靜默效能退化、原始資料遭函式副作用意外竄改）與**維護期（maintainability）**（呼叫端無法從簽章判斷參數是否會被修改）。

### 2.1 相關語言規則地圖

```text
C++98  const T&（唯讀左值參考）            ---- 本篇核心解法：避免大型物件複製，同時編譯期防誤寫
C++98  指標下標等價規則 c[0] == *(c + 0)   ---- std::string* 寫 c[0]='z' 其實是覆寫整條字串！
C++11  move semantics / 值傳遞 sink 模式   ---- 若函式本來就要保存一份副本，可傳值再 std::move
C++11  回傳非 const 值                     ---- 避免寫 const std::string f()，否則會抑制移動賦值
C++17  std::string_view（<string_view>）   ---- 唯讀字串參數現代首選：傳字面值也零堆積配置
```

---

## 3. 判斷與修正流程

入口：在撰寫或 review 函式簽章時，決定每一個參數該用什麼型別傳遞。

```text
判斷這個參數的用途（usage）：
    1. 函式需要修改呼叫端的原物件（in-out）？
        必須一定有物件（不可為空）-> 使用非 const 參考 T&                         ## 4.1 / 4.2
        物件可能是可選的（允許缺席）-> 使用非 const 指標 T*（並檢查 nullptr）      ## 4.2
    2. 函式只讀取參數，絕不修改原物件（in-only）？
        是唯讀字串且專案支援 C++17 以上？
            是 -> 直接傳值 std::string_view（免 const&，接收字面值零配置）          ## 4.4 / 4.5
            否 ->
                型別大小 <= 指標大小（如 int/double/指標）且平凡可複製？
                    是 -> 直接傳值 T（乾淨、安全、免多一次間接定址）                ## 4.2
                    否（如 std::string / std::vector / 自訂大型類別）->
                        使用 const T&（8B 傳址＋編譯期防寫入）                      ## 4.3 / 4.4
    3. 函式內部「一定會留存一份擁有權副本」（sink parameter，如 setter 存入成員）？
        可考慮傳值 T 搭配 std::move，兼顧左值複製與右值零複製轉移                   ## 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：三個唯讀字串參數各自犯了不同錯誤（Listing 11.9）

> "Passing a string by value consumes much more space than passing by a pointer or a reference. The advantage is that the parameter is a copy of the source data, and the function cannot modify that data. The advantage of a reference is its simple syntax. One advantage of a pointer is its familiarity with older code bases." — Ch11 §11.6 Mistake 86 / Problem

原書 `Listing 11.9` 的 `catenate()` 只是想把三個字串串接起來回傳，卻故意對三個參數分別用了傳值、非 `const` 參考、非 `const` 指標三種不當寫法：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 11.9，補上 #include <iostream> 與 <string>）
#include <iostream>
#include <string>

// ⚠ a 傳值浪費複製；b 與 c 漏標 const，導致筆誤直接破壞呼叫端的 msg2 與 msg3
const std::string catenate(std::string a, std::string& b, std::string* c) {
    std::string combined(a);
    b[0] = '-';     // ⚠ 筆誤：靜默改掉呼叫端的 msg2[0]
    combined += b;
    c[0] = 'z';     // ⚠ 致命指標陷阱：c 是 std::string*，c[0] 等同 *c，把整個 msg3 覆寫成 "z"！
    combined += *c;
    return combined;
}

int main() {
    std::string msg1 = "Hello";
    std::string msg2 = ", ";
    std::string msg3 = "world!";
    std::cout << catenate(msg1, msg2, &msg3) << '\n';
    return 0;
}
```

這段程式碼不只無法印出預期的 `"Hello, world!"`，更慘的是它會印出 **`Hello- z`**，而且呼叫結束後 `msg2` 已被偷改成 `"- "`，`msg3` 甚至整條被抹成 `"z"`！

### 4.2 Analysis：大小、用途與安全性三面向失守

> "The first parameter is inefficient; passing a data type that consumes more than the size of a pointer should be carefully considered. Further, the constructor and destructor for the copy must be factored into the cost of using this approach. Regardless of its ease and built-in safety for the caller’s data, passing by value should be used only for smaller data and built-in types." — Ch11 §11.6 Mistake 86 / Analysis

逐一拆解 `Listing 11.9` 三個參數的問題：

1. **參數 1 `std::string a`（傳值）**：雖然不會意外改到 `msg1`，但一個 `std::string` 佔 32 bytes，每次呼叫都要呼叫複製建構子（長字串還多一次 `operator new` 與字元拷貝），函式結束時再執行一次解構子（與 `operator delete`），純粹為了讀取卻付出最高代價。
2. **參數 2 `std::string& b`（非 `const` 參考）**：只傳 8 bytes 位址、效能好，但因為少了 `const`，呼叫端無法分辨它究竟是唯讀輸入還是輸出參數，函式裡一個誤寫 `b[0] = '-'` 就把呼叫端的 `msg2` 改爛了。
3. **參數 3 `std::string* c`（非 `const` 指標）**：除了同樣少了 `const` 保護、還可能傳入 `nullptr` 之外，指標語法更容易釀成筆誤——作者本意（或讀者直覺）常以為 `c[0] = 'z'` 像 `b[0] = '-'` 一樣只改第一個字元，但因為 `c` 是 `std::string*`，`c[0]` 其實是 `*(c + 0)` 即整個 `std::string` 物件！呼叫 `std::string::operator=(char)` 的結果就是把整條 `"world!"` 清空覆寫成單字元 `"z"`（若真的只要改第一個字元，寫法得是 `(*c)[0] = 'z'`）。這正是原書說指標語法容易讓人做「腦內體操（mental gymnastics）」的活生生例證。

### 4.3 Solution：唯讀大型參數全面改為 `const std::string&`（Listing 11.10）

> "Since the string arguments are input only, each parameter specifies them as const references. They are now clearly not permitted to modify the caller’s data, eliminating the possibility of being output parameters. The minimum amount of data is passed from the call site to the function using references, positively effecting performance. Finally, the compiler blocks any inadvertent typo that attempts to modify the caller’s data through the reference when it enforces its constness." — Ch11 §11.6 Mistake 86 / Solution

原書 `Listing 11.10` 將三個唯讀輸入參數統一改為 `const std::string&`：

```cpp
// 正確寫法（節錄自原書 Listing 11.10，補上標頭檔；實務建議移除回傳型別的 const，詳見 §4.5）
#include <iostream>
#include <string>

const std::string catenate(const std::string& a,
                           const std::string& b,
                           const std::string& c) {
    std::string combined(a);
    // b[0] = '-';  // 編譯期直接報錯！const 參考徹底杜絕誤改呼叫端資料
    combined += b;
    // c[0] = 'z';  // 編譯期直接報錯！
    combined += c;
    return combined;
}

int main() {
    std::string msg1 = "Hello";
    std::string msg2 = ", ";
    std::string msg3 = "world!";
    std::cout << catenate(msg1, msg2, msg3) << '\n';
    return 0;
}
```

改用 `const std::string&` 後，三個維度一次達標：
- **大小**：每個參數只傳 8 bytes 參考位址，零物件複製、零堆積配置。
- **用途**：呼叫端看簽章就知道三個參數都是純輸入，且 `msg3` 不必再取址 `&msg3`。
- **安全性**：任何寫入 `b` 或 `c` 的筆誤都會被編譯器立刻擋下，且參考不需判空。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch11/code/m086-bad-params.cpp`](code/m086-bad-params.cpp) 與 [`notes/ch11/code/m086-good-params.cpp`](code/m086-good-params.cpp)）。

**1. 錯誤版（Listing 11.9）：編譯 0 警告，卻靜默竄改 `msg2` 並將整個 `msg3` 覆寫為 `"z"`**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch11/code/m086-bad-params.cpp -o /tmp/m086-bad && /tmp/m086-bad
Before: msg1="Hello", msg2=", ", msg3="world!"
Result: Hello- z
After:  msg1="Hello", msg2="- ", msg3="z"
```

**2. 正確版（`const std::string&` vs `std::string_view` 堆積配置計數，以及 `const` 回傳值抑制 move 實測）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch11/code/m086-good-params.cpp -o /tmp/m086-good && /tmp/m086-good
sizeof(int)              = 4 bytes
sizeof(std::string*)     = 8 bytes
sizeof(std::string_view) = 16 bytes
sizeof(std::string)      = 32 bytes

[const std::string&] Hello, world!
[std::string_view]   Hello, world!

len_by_value(std::string)       -> len=49, heap allocs=1
len_by_cref(std::string)        -> len=49, heap allocs=0
len_by_sv(std::string)          -> len=49, heap allocs=0
len_by_cref(const char*)        -> len=53, heap allocs=1
len_by_sv(const char*)          -> len=53, heap allocs=0

assign from const std::string   -> heap allocs=2
assign from std::string         -> heap allocs=1
```

實測數據清楚顯示三個重點：
- 傳遞超 SSO 長度的 `std::string`：`std::string` 傳值多花 1 次堆積配置，而 `const std::string&` 與 `std::string_view` 皆為 **0 次**。
- 傳遞超 SSO 長度的 C 字串字面值（`const char*`）：`const std::string&` 會隱式建構暫時 `std::string` 觸發 **1 次堆積配置**，但 C++17 `std::string_view` 仍然是 **0 次**！
- 回傳 `const std::string` 並指派給既有變數 `target` 時，因為回傳值是 `const` 無法綁定右值參考 `std::string&&`，退化成深複製（2 次堆積配置）；移除回傳型別的 `const` 後只需 1 次！

### 4.5 筆者補充：C++17 `std::string_view`、不要回傳 `const` 值，與原書勘誤

*(筆者補充)* 以下四點是將原書觀念升級到 Modern C++ 時務必留意的細節：

1. **唯讀字串參數在 C++17 起首選 `std::string_view`（且直接傳值！）**：`std::string_view` 只包含 `{const char* ptr, std::size_t len}` 共 16 bytes（在 x86-64 System V ABI 下直接透過兩個暫存器傳遞，比 `const std::string_view&` 還少一次間接解參考）。它不擁有記憶體，傳 `std::string`、`"literal"` 或子字串皆零配置。唯需注意兩點：**不保證以 `'\0'` 結尾**（若要轉交 C API 如 `fopen` 就不能直接用 `.data()`），且**不可把 `std::string_view` 存成比底層字串活得更久的成員或回傳值**（否則懸置）。
2. **不要把「按值回傳」的型別標成 `const`**（如原書 `Listing 11.9`/`11.10` 的 `const std::string catenate(...)`）：在 C++98 時代偶爾有人這麼寫以防 `catenate(...) = "foo"`，但自 C++11 引入移動語意後，按值回傳 `const T` 會讓呼叫端執行 `target = catenate(...)` 時**無法觸發 move assignment**（上面的實測已證實多出 1 次 heap allocation）。現代 C++ 一律回傳非 `const` 的 `std::string`。
3. **Sink 參數的例外（C++11）**：如果函式內部本來就打算「取得並保存」一份該物件（例如建構子或 setter 要把字串存入成員變數），在 Modern C++ 中可以傳值接收 `std::string name` 再 `std::move(name)` 進成員——左值多 1 次複製＋1 次低廉 move，右值則是 0 複製＋2 次 move，只需寫一個函式即可兼顧兩者。
4. **原書小註記／勘誤**：
   - 原書 `Listing 11.9` 與 `Listing 11.10` 均省略 `#include <iostream>` 與 `#include <string>`（本機範例已補齊）。
   - `Listing 11.9` 的 `c[0] = 'z';` 因 `c` 是 `std::string*`，實測會覆寫整個 `msg3` 為 `"z"`（而非僅改第一個字元）；原書未點明此指標索引陷阱，反而讓這段錯誤示範更具警惕性。
   - `Listing 11.10` 中 callout `❶` 出現兩次，第二次被誤標在 `combined += c;`（應為前一行被註解掉的 `// c[0] = 'z';`）；`Solution` 正文 `"positively effecting performance"` 應為 `"affecting"`。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 傳值（pass by value） | 將引數複製一份交給函式參數，安全不影響原資料，但大型物件會有複製與解構開銷 |
| 唯讀參考（`const T&`） | 以參考傳遞位址免除複製，同時由編譯器強制禁止透過該參考修改原物件 |
| 小型字串最佳化（SSO） | `std::string` 將短字串直接存在物件內部緩衝區、不配置堆積記憶體的常見實作技術（libstdc++ 門檻為 15 字元） |
| `std::string_view` | C++17 引入的非擁有（non-owning）唯讀字串視圖，僅含指標與長度（16 bytes），適合直接傳值 |
| 就地修改參數（in-out parameter） | 以非 `const` 參考或指標傳入、預期函式同時讀取並直接更新呼叫端物件的參數 |

---

## 6. 重點整理

**原書 Recommendations**
- 以物件**大小**衡量傳遞效能：從呼叫點複製到函式的位元組數（及複製建構／解構成本）是基本經驗法則；有疑慮時務必實際量測。
- 釐清參數的**用途**：它是純輸入（input only）、輸入兼輸出（input/output），還是純輸出（output only）？函式到底應不應該修改呼叫端的資料？
- 確保資料的**安全性**：唯有明確需要修改呼叫端資料時才允許非 `const` 傳址；其餘情況一律標上 **`const`**。

**筆者實務補充**
- 記住現代 C++ 唯讀輸入參數口訣：**內建／小型別傳值 `T`，大型物件傳 `const T&`，唯讀字串（C++17+）傳值 `std::string_view`**；另外**別在按值回傳的型別前加 `const`**，以免拖累移動語意。

- **See also**：
  - [Mistake 1：Failing to use move semantics](../ch02/m001-failing-to-use-move-semantics.md)（移動語意如何避免不必要的深複製）
  - [Mistake 85：Using output parameters](m085-using-output-parameters.md)（為何應盡量避免用參數充當輸出）
- **所以呢**：選對了每個參數的型別，就能確保資料安全又高效地進到函式裡；但當呼叫函式時一次傳入多個引數，且引數之間暗藏副作用（例如 `++loc`），C++ 到底先算左邊還是先算右邊？下一篇 [Mistake 87](m087-depending-on-parameter-evaluation-order.md) 就要用 `g++` 與 `clang++` 現場實測給你看。
