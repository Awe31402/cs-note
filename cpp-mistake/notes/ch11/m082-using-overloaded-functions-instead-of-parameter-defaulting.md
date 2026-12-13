# Mistake 82：用多載函式取代預設參數（Using overloaded functions instead of parameter defaulting）

> 原書：Ch11 §11.2（Part 3 Classic (premodern) C++ ／ 第 11 章 Functions and coding）｜分類：可讀性／有效性（readability & effectiveness）｜最低標準：C++98

為了支援呼叫端傳入不同數量的引數，許多人會把同一段邏輯複製貼上、寫出 2 參數、3 參數、4 參數等多個多載函式（overloaded functions）。這麼做不只讓程式碼繁瑣重複、永遠不知道該寫到幾個參數才算夠，只要其中一個版本漏改或打錯字，更會在不知不覺中製造出行為不一致的隱藏 bug。

---

## 1. 基本概念

- **函式多載（function overloading）**：C++ 允許在同一個作用域內定義多個同名函式，只要它們的參數列在**參數型別（types）**、**參數數量（number）**或**型別順序（order of types）**上彼此區分即可（單純回傳型別不同不能構成多載）。相較於 C 語言被迫取不同函式名（如 `sum2`、`sum3`），多載能維持一致的操作語意。
- **預設參數（defaulted parameters / default arguments）**：在函式宣告的參數列尾端（由右向左連續）提供預設值，例如 `int sum(int a, int b, int c = 0, int d = 0)`。當呼叫端省略尾端引數時，編譯器會在編譯期於呼叫點自動補上預設值，無額外執行期成本。
- **什麼時候該用多載、什麼時候該用預設參數（四種常見情境比較）** *(筆者補充)*：

| 情境特徵 | 建議手法 | 理由 |
| --- | --- | --- |
| 相同運算邏輯、參數個數遞增、存在自然預設值（如加法的 `0`、倍率的 `1`） | **預設參數**（本篇主角） | 單一實作來源、消除重複、維護容易 |
| 支援**任意數量**同質引數（如 2 個、5 個、10 個連加） | **可變參數樣板**（variadic template，C++11/17，見 Mistake 18） | 徹底突破固定參數上限，編譯期展開零開銷 |
| 相同語意但**參數型別不同**（如 `print(int)` vs `print(const std::string&)`） | **函式多載**（或函式樣板） | 型別不同無法靠單一預設值取代 |
| 旗標參數改變成**截然不同的行為**（如 `bool isReverse = false` 切換兩種邏輯） | **拆成兩個不同名稱的函式** | 避開原書警告的「香蕉皮陷阱」，維持單一職責 |

> "Overloaded functions use the same name, which maintains the semantics of the operation." — Ch11 §11.2 Mistake 82 / Problem

---

## 2. 錯誤長什麼樣（全景）

![Mistake 82：多載函式重複實作 vs 預設參數單一定義](figs/m082-overload-vs-default.png)

- **辨識特徵（code smell）**：
  - 檔案裡連續出現多組同名函式，簽章只是逐一多出一個同型別參數（例如 `f(a, b)`、`f(a, b, c)`、`f(a, b, c, d)`），而且函式主體幾乎一模一樣，只是把新參數接在同樣的運算後面。
  - 或者出現多個短多載函式，其主體只是把固定常數補上後再轉呼另一個最長的多載（例如 `int sum(int a, int b) { return sum(a, b, 0, 0); }`），其實就是手動重造預設參數。
  - 編譯器警告：這類寫法語法完全合法，`-Wall -Wextra` **不會**發出任何警告，必須靠 code review 主動識別。
- **出事層級**：**維護期（maintenance）與可讀性（readability）**（程式碼膨脹、擴充上限不明、多處副本同步修改時容易漏改或筆誤而引發邏輯分歧）。

### 2.1 相關語言規則地圖

```text
C++98  default arguments（預設參數）      ---- 須由右向左連續指定；僅在宣告寫一次，不可在定義重複寫（本篇核心）
C++98  function overloading resolution   ---- 預設參數與多載混用極易產生呼叫歧義（ambiguous call）
C++98  virtual function + default args   ---- 預設參數採「靜態繫結」，衍生類別改寫預設值會踩大雷（筆者補充）
C++11/17 variadic templates / fold expr  ---- 支援任意個數參數的現代 C++ 方案（詳見 Mistake 18）
```

---

## 3. 判斷與修正流程

入口：在 code review 看到一組參數數量遞增的同名多載函式，或正打算為既有函式新增一個可選參數。

```text
看到多個同名多載函式，或想讓函式支援可選參數 ->
    各版本的核心演算法與行為語意完全一致嗎？
        不一致（靠布林旗標或模式參數大幅切換行為）->
            不要塞進預設參數（避免「香蕉皮陷阱」），拆成兩個清楚命名的函式      ## 4.3
        一致 ->
            差異是「參數型別不同」還是「參數個數不同」？
                型別不同 -> 保留函式多載或改用 function template                   ## 4.1
                個數不同 ->
                    需要支援「任意不固定個數」嗎？
                        需要 -> 改用 C++11/17 variadic template + fold expression  ## 4.4 / 4.5
                        不需要（上限明確且有自然預設值）->
                            合併為單一函式並由右向左提供預設參數                   ## 4.2 / 4.3
                            檢查：是否同時保留會與預設參數撞車的舊多載？
                                是 -> 移除多餘多載以免編譯期 ambiguous call        ## 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：用多個多載函式應付不同參數數量（Listing 11.1）

> "The following code overloads three functions that perform the same operation on different parameters. This approach is tedious and unending (exactly when does one have the proper set of functions?)." — Ch11 §11.2 Mistake 82 / Problem

原書 `Listing 11.1` 為了讓 `sum()` 能夠接受 2、3 或 4 個整數引數，寫了三個幾乎長得一模一樣的多載函式：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 11.1，補上 #include <iostream> 以便編譯）
#include <iostream>

// 三個多載做的都是同一件事：把所有參數加總
int sum(int a, int b) { return a + b; }
int sum(int a, int b, int c) { return a + b + c; }
int sum(int a, int b, int c, int d) { return a + b + c + d; }

int main() {
    std::cout << sum(3, 4) << '\n';
    std::cout << sum(3, 4, 5) << '\n';
    std::cout << sum(3, 4, 6, 7) << '\n';
    return 0;
}
```

如果明天需求改成需要加 5 個數，開發者就得再複製貼上一個五參數版本——這種做法沒有明確盡頭，也平白拉長了需要閱讀與維護的介面清單。

### 4.2 Analysis：重複實作的隱性維護成本

> "These functions do precisely what is expected but duplicate code and become tiresome to write after the first few. While unlikely, typographical errors within the code body could cause differing behavior between the functions." — Ch11 §11.2 Mistake 82 / Analysis

這組多載函式在功能上雖然完全正確，卻違反了軟體工程最核心的去重複原則（DRY, Don't Repeat Yourself）：
1. **寫起來繁瑣、讀起來冗長**：讀者必須逐一確認三個 `sum()` 的實作裡沒有藏著特殊邏輯，才能放心相信它們只是單純參數數量不同。
2. **多份副本暗藏分歧風險**：一旦演算法比單純加法更複雜（例如加上溢位檢查、取模或捨入規則），日後修改時只要漏掉其中一個多載，或不小心在某一行打錯字（例如把 `+ c` 誤打成 `+ b`），就會導致「傳 3 個參數正常、傳 4 個參數算錯」的詭異行為。

### 4.3 Solution：合併為單一函式並加上預設參數（Listing 11.2）

> "Using defaulted parameters is a much better approach that maximizes typing effectiveness, reading comprehension, and possibly correctness. Some functions lend themselves poorly to this approach because there may be no sensible default values." — Ch11 §11.2 Mistake 82 / Solution

因為加法具有天然且無副作用的單位元素 `0`，我們完全可以把三個多載整併成單一函式，讓 `c` 與 `d` 預設為 `0`：

```cpp
// 正確寫法（節錄自原書 Listing 11.2，補上 #include <iostream>）
#include <iostream>

// 單一函式搭配預設參數：傳 2、3、4 個引數都能共用唯一實作
int sum(int a, int b, int c = 0, int d = 0) { return a + b + c + d; }

int main() {
    std::cout << sum(3, 4) << '\n';
    std::cout << sum(3, 4, 5) << '\n';
    std::cout << sum(3, 4, 6, 7) << '\n';
    return 0;
}
```

同時，原書在 Solution 尾端提出了一個非常生動的警告——**切勿踩上「香蕉皮（banana peel）」**：不要把預設參數當成萬能開關，塞入一個像 `bool flag = false` 的參數讓函式在 `false` 時做 A 行為、`true` 時卻做截然不同的 B 行為。預設參數只該用於「存在自然合理的預設值、函式本質行為不變」的單純情境；若行為本身已經分叉，就應該拆成兩個獨立函式（呼應後文的 Mistake 90）。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch11/code/m082-overloaded-sum.cpp`](code/m082-overloaded-sum.cpp) 與 [`notes/ch11/code/m082-default-param-sum.cpp`](code/m082-default-param-sum.cpp)）。其中修正版除了實測原書 `Listing 11.2` 外，也呼應原書 *See also*（Mistake 18）補上 C++17 可變參數樣板（variadic template）搭配折疊運算式（fold expression）的現代做法：

**1. 錯誤示範版（Listing 11.1：三個重複多載）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch11/code/m082-overloaded-sum.cpp -o /tmp/m082-bad && /tmp/m082-bad
7
12
20
```

**2. 正確示範版（Listing 11.2 預設參數 ＋ C++17 variadic template 延伸）**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch11/code/m082-default-param-sum.cpp -o /tmp/m082-good && /tmp/m082-good
=== 1. 原書 Listing 11.2：預設參數 ===
7
12
20
=== 2. Modern C++17 延伸：variadic template（任意個數）===
7
12
20
21
```

兩者對 `sum(3, 4)`、`sum(3, 4, 5)`、`sum(3, 4, 6, 7)` 的執行結果完全一致（`7`、`12`、`20`），0 編譯器警告、0 sanitizer 錯誤，而預設參數版本只維護唯一一份函式定義；當參數上限不再固定（例如 6 個以上）時，`sumAll(1, 2, 3, 4, 5, 6)` 則示範了現代 C++17 折疊運算式 `(0 + ... + args)` 如何一步到位支援任意引數數量。

### 4.5 筆者補充：C++ 預設參數的四條實戰雷區與原書勘誤

*(筆者補充)* 在大型 C++ 專案中使用預設參數時，除了原書提醒的「不要用預設參數大幅切換行為」之外，還要留意四條 C++ 語言規則：

1. **預設參數必須由右向左連續排列**：`int f(int a, int b = 0, int c)` 是編譯錯誤；呼叫端省略的引數也只能從最右邊開始省略。
2. **標頭檔宣告與 `.cpp` 定義不可重複寫預設值**：依 C++ 標準 `[dcl.fct.default]`，同一個翻譯單元內不能對同一個參數重複指定預設值（即使數值一樣也不行）。標準慣例是**把預設值只寫在 `.h` 標頭檔的函式宣告中**，`.cpp` 定義處不寫預設值（可加註解 `/* = 0 */` 方便閱讀）。
3. **不要把預設參數與同名多載混用出歧義**：如果同時宣告了 `int sum(int a, int b)` 與 `int sum(int a, int b, int c = 0)`，呼叫 `sum(3, 4)` 時兩個版本都完全匹配，編譯器會直接報 `call of overloaded 'sum(int, int)' is ambiguous`。
4. **切勿在衍生類別覆寫 `virtual` 函式的預設參數值**：C++ 裡虛擬函式是動態派發（dynamic dispatch），但**預設參數是靜態繫結（static binding，依指標／參考的靜態型別決定）**。透過 `Base*` 呼叫 `Derived` 的虛擬函式時，跑的是 `Derived` 的函式體、填入的卻是 `Base` 的預設參數——這是經典地雷（C++ Core Guidelines / Effective C++ Item 37）。
5. **原書小註記**：原書 `Listing 11.1` 與 `Listing 11.2` 皆省略了 `#include <iostream>`（本機範例已補齊）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 函式多載（function overloading） | 在同一作用域宣告多個同名、但參數列（數量、型別或順序）互異的函式 |
| 預設參數（defaulted parameters / default arguments） | 於函式宣告參數列尾端預先指定的預設引數值，呼叫端省略時由編譯器自動補入 |
| 多載歧義（ambiguous overload） | 呼叫點有多個候選多載同樣匹配（常因多載與預設參數混用引起），導致編譯失敗 |
| 可變參數樣板（variadic template） | C++11 起支援接受任意數量樣板參數（`typename... Args`）的泛型機制，可取代固定上限的預設參數 |
| 折疊運算式（fold expression） | C++17 語法（如 `(0 + ... + args)`），可簡潔地對參數包中的所有引數套用二元運算子 |

---

## 6. 重點整理

**原書 Recommendations**
- 保持函式簡單單純，以便能自然地套用預設參數（parameter defaulting），消除同邏輯多載造成的重複程式碼。
- **絕不要**用預設參數（尤其是布林開關）去大幅改變函式的行為——避免踩上把多種不相關行為塞進單一函式的「香蕉皮陷阱」。

**筆者實務補充**
- 預設參數只寫在標頭檔宣告中，且避免與同名多載混用或出現在可覆寫的 `virtual` 函式上；若需要支援不固定上限的同質引數，優先改用 C++11/17 可變參數樣板與折疊運算式。

- **See also**：
  - [Mistake 18：Not using variadic templates](../ch04/m018-not-using-variadic-templates.md)（原書指定參考：以現代 C++ 可變參數樣板取代預設參數）
  - [Mistake 90：Overly responsible functions](m090-overly-responsible-functions.md)（避免以布林旗標讓單一函式承擔多重行為）
- **所以呢**：把函式介面精簡成單一實作後，下一個問題是——**當呼叫端傳入非法數值（例如除數為 `0`）時，如何在開發期第一時間抓出隱藏的契約違反？** 下一篇 **Mistake 83** 將介紹最簡單卻最常被拖延的防線：**斷言（assertions）**。
