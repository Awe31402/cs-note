# Mistake 90：職責過多的函式（Overly responsible functions）

> 原書：Ch11 §11.10（Part 3 Classic (premodern) C++ ／ 第 11 章 Functions and coding）｜分類：可讀性（readability）、有效性（effectiveness），並可能影響正確性（correctness）｜最低標準：C++98（lambda 搭配標準演算法為 C++11）

為了少寫一個 `for` 迴圈，把兩種不同行為塞進同一個函式裡，再用一個 `bool` 旗標在裡面 `if/else` 切換，看起來好像「避免了重複程式碼」，實則是軟體設計裡著名的反模式（旗標引數，flag argument）。呼叫端看到 `cleanse(values, false)` 完全摸不著頭緒，被迫跳進實作逐行追蹤，不只拖慢閱讀、增加傳錯旗標的風險，連測試與日後擴充都會加倍痛苦。

---

## 1. 基本概念

- **單一職責原則（Single Responsibility Principle, SRP）**：每個函式只應有一個明確、獨立的職責與語意。Mistake 89 討論的是把「依序執行的多段行為」混寫成超長函式；Mistake 90 則聚焦在把「互斥或分歧的多種行為」塞進同一函式並靠參數切換。
- **旗標引數（flag argument）與控制耦合（control coupling）**：透過傳入 `bool`（或魔術數字）來指示被呼叫函式走哪一條分支，等於強迫呼叫端介入函式的內部控制流程，也讓呼叫點失去自明性（self-documenting）。
- **重複「控制結構」vs 重複「領域知識」**：原書指出一個極關鍵的區別——兩個函式各自寫一個簡短的 `for` 迴圈只是重複**控制結構（control structure）**，幾乎沒有維護風險；反倒是為了消滅這幾行迴圈而把無關的業務判斷綁死在一起，才會製造出難以理解的錯誤抽象（wrong abstraction）。
- **處理「結構相似但判斷條件不同」的四種設計策略** *(筆者補充：整合原書解法、原書挑戰題與現代 C++)*：

| 設計策略 | 呼叫端長相 | 最低標準 | 可讀性／可測試性 | 適用時機 |
| --- | --- | --- | --- | --- |
| ⚠ 布林旗標合併（Listing 11.17） | `cleanse(values, false)` | C++98 | 差（呼叫點不透明、內部迴圈含多餘分支） | **應避免**（典型控制耦合反模式） |
| ✓ 拆成具名單一職責函式（Listing 11.18） | `filter_above(values)` / `filter_below(values)` | C++98 | 極佳（一眼看懂、獨立單測、零歧義） | 只有少數固定業務規則時（原書首選） |
| ✓ 函式樣板注入比較子（原書挑戰題） | `filter_by(values, std::greater<double>{}, 0.0)` | C++98 | 佳（共用骨架但不耦合特定規則，編譯期展開無分岐） | 篩選規則多變、需要泛用過濾工具時 |
| ✓ 標準演算法 ＋ lambda（Mistake 23） | `std::copy_if(..., [](double v){ return v > 0; })` | C++11 | 佳（直接復用標準庫，免自己重寫迴圈） | 現代 C++ 專案處理一次性或就地篩選條件 |

> "This mistake affects readability and effectiveness and may have a negative effect on correctness. Functions are the heart of programming reusable, readable code, but they can become burdensome if poorly programmed." — Ch11 §11.10 Mistake 90

---

## 2. 錯誤長什麼樣（全景）

![布林旗標控制耦合與單一職責拆分及樣板進階比較](figs/m090-flag-vs-split.png)

- **辨識特徵（code smell）**：
  - 函式簽章帶有一個或多個 `bool` 參數（例如 `bool less_than`、`bool is_reverse`、`bool include_header`），用來在函式內部做 `if (flag) { 行為 A } else { 行為 B }`。
  - 呼叫點出現赤裸的布林字面常數：`cleanse(values, false)`、`cleanse(values, true)`——只看這一行完全無法確定 `true` 和 `false` 各自代表什麼意思。
  - 函式名稱過於籠統（如 `cleanse`、`process`、`handle`），因為它要同時涵蓋兩件不同的事，無法取精準的名字。
  - **編譯器警告**：旗標參數本身不觸發編譯警告；但原書 `Listing 11.17` 與 `Listing 11.18` 的手寫迴圈 `for (int i = 0; i < values.size(); ++i)` 在 `-Wall -Wextra` 下皆會觸發 `-Wsign-compare`。
- **出事層級**：**維護期（maintainability）與執行期邏輯錯誤（runtime logic bug）**——新接手的開發者極易把 `true`/`false` 傳反，甚至誤解 `filter` 是「保留」還是「剔除」，導致靜默算出錯誤結果。

### 2.1 相關語言規則地圖

```text
C++98  single-responsibility functions          ---- 以獨立小函式取代 bool 旗標（本篇核心）
C++98  function templates + std::greater/less   ---- 原書挑戰題：以樣板注入比較子，零執行期分支
C++11  std::copy_if + lambda                    ---- 以標準庫演算法取代手寫篩選迴圈（呼應 Mistake 23）
C++20  std::views::filter (<ranges>)            ---- 惰性過濾視圖，免配置暫時容器（呼應 Mistake 21）
```

---

## 3. 判斷與修正流程

入口：在 code review 看到函式接受 `bool` 參數，且該旗標在函式體內用來切換不同的行為分支。

```text
檢查函式內的 bool 參數用途：
    純粹作為資料屬性傳入（例如 setEnabled(bool enabled)）->
        合理，維持原樣（若與其他同型別參數相鄰，考慮強型別或列舉）
    用來控制 if (flag) { 行為 A } else { 行為 B }（旗標引數）->         ## 4.1 / 4.2
        這幾個行為的數量固定且少（例如只過濾正數／負數）嗎？
            是 -> 容許重複簡單迴圈結構，直接拆成兩個清楚命名的獨立函式   ## 4.3 / 4.4
                （如 filter_above / filter_below，或更無歧義的 keep_positive）## 4.5
            否（未來有多種比較條件與門檻值）->
                以函式樣板接受比較子（std::greater / std::less）        ## 4.3 / 4.4
                或直接改用 std::copy_if 搭配 lambda（不需手寫迴圈）      ## 4.4 / 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：用一個 `bool` 旗標同時負責「正數過濾」與「負數過濾」（Listing 11.17）

> "The need for sanitizing data grew into two requirements: filter data below zero and filter data above zero. Since these behaviors are similar, a single function was written to do both. Calling the code requires passing a vector of values and a Boolean flag that determines which values are eliminated." — Ch11 §11.10 Mistake 90 / Problem

原書 `Listing 11.17` 示範了開發者為了「省事」把兩種過濾需求塞進同一個 `cleanse()` 函式的寫法：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 11.17，補上標頭檔以便編譯）
#include <iostream>
#include <vector>

// ⚠ 靠 bool less_than 在迴圈內部每次迭代都做分支切換
std::vector<double> cleanse(const std::vector<double>& values,
                            bool less_than) {
    std::vector<double> new_values;
    for (int i = 0; i < values.size(); ++i)
        if (less_than) {
            if (values[i] < 0)
                new_values.push_back(values[i]);
        } else
            if (values[i] > 0)
                new_values.push_back(values[i]);
    return new_values;
}

int main() {
    std::vector<double> values;
    values.push_back(3.14159);
    values.push_back(-1.23456);
    values.push_back(2.71828);
    values.push_back(-3.14159);

    // ⚠ 只看呼叫點，完全猜不到 false 與 true 各自保留哪些數值
    std::vector<double> above = cleanse(values, false);
    std::vector<double> below = cleanse(values, true);
    return 0;
}
```

### 4.2 Analysis：省了一行迴圈，賠上所有讀者的時間

> "While the operation is simple, it is evident that the function is completing two behaviors, switched by a flag. The developer may remember the subtleties of this behavior, but a new developer will have to spend time figuring out what a call like cleanse(values, false) means. This developer will have to find the source code for the function; read it; and, without meaningful comments (as this example shows), trace through the code until it is clear what is happening." — Ch11 §11.10 Mistake 90 / Analysis

這段寫法有三個明顯毛病：
1. **呼叫點不可讀**：看到 `cleanse(values, false)`，沒有人能不看實作就判斷 `false` 是指「不要剔除小於零（保留小於零）」還是「保留大於零」，心智反轉（雙重否定）非常容易看錯、傳錯。
2. **「去除重複」其實根本沒成功**：原本想靠合併減少重複，結果 `new_values.push_back(values[i]);` 還是在兩個分支裡各寫了一次，而且每個元素還多扛了一層 `if (less_than)` 判斷。
3. **擴充成本暴增**：如果哪天多出「保留等於零」或「保留某區間」的第三種需求，`bool` 立刻不夠用，被迫改成 `enum` 或第二個 `bool`，函式就此失控。

### 4.3 Solution：拆分為單一職責函式（Listing 11.18）與樣板挑戰題

> "The problem is often introduced when the control flow (control structure) between the filtering is identical. This situation leads developers to combine the varying parts (filtering functionality) into a general structure, often with duplicated parts. (Ouch! We were working on eliminating this duplication.) Introducing control flow paths selected by Boolean values is a sure sign of exerting effort to eliminate control flow duplication in separate functions by combining them into one function." — Ch11 §11.10 Mistake 90 / Solution

原書的解方乾脆俐落——**別害怕重複單純的 `for` 迴圈控制結構**，把兩個獨立目的拆成各自單一職責的短函式 `filter_above()` 與 `filter_below()`：

```cpp
// 正確示範（改寫自原書 Listing 11.18，改用範圍迴圈消除 -Wsign-compare）
std::vector<double> filter_above(const std::vector<double>& values) {
    std::vector<double> new_values;
    for (double v : values)
        if (v > 0.0)
            new_values.push_back(v);
    return new_values;
}

std::vector<double> filter_below(const std::vector<double>& values) {
    std::vector<double> new_values;
    for (double v : values)
        if (v < 0.0)
            new_values.push_back(v);
    return new_values;
}
```

拆開後，呼叫端變成 `filter_above(values)` 與 `filter_below(values)`，完全消滅莫名其妙的 `true`/`false` 引數；每個函式只有一條線性路徑，一眼就能讀懂也容易測試。

此外，原書在 Solution 結尾還出了一道**進階挑戰題**——若確實想消除迴圈重複、同時又保有高彈性與零執行期旗標負擔，可以改寫成接收比較子（如 `std::greater<double>`、`std::less<double>`）的函式樣板：

```cpp
// 原書 Solution 結尾挑戰題實作：以樣板參數注入比較規則
template <typename Compare>
std::vector<double> filter_by(const std::vector<double>& values,
                              Compare comp,
                              double threshold = 0.0) {
    std::vector<double> result;
    for (double v : values)
        if (comp(v, threshold))
            result.push_back(v);
    return result;
}
```

這樣一來，`filter_by` 的單一職責非常純粹（「依給定謂詞篩選容器」），具體的比較知識則由呼叫端明確傳入 `std::greater<double>{}` 或 `std::less<double>{}`，既無布林旗標的晦澀感，也不需在迴圈內做多餘的執行期分支。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch11/code/m090-flag-argument.cpp`](code/m090-flag-argument.cpp) 與 [`notes/ch11/code/m090-single-responsibility.cpp`](code/m090-single-responsibility.cpp)）。

**1. 錯誤版（原書 `Listing 11.17`）：可執行，但原書手寫 `int i < vec.size()` 觸發 3 條 `-Wsign-compare` 警告**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch11/code/m090-flag-argument.cpp -o /tmp/m090-bad && /tmp/m090-bad
notes/ch11/code/m090-flag-argument.cpp: In function ‘std::vector<double> cleanse(const std::vector<double>&, bool)’:
notes/ch11/code/m090-flag-argument.cpp:10:23: warning: comparison of integer expressions of different signedness: ‘int’ and ‘std::vector<double>::size_type’ {aka ‘long unsigned int’} [-Wsign-compare]
   10 |     for (int i = 0; i < values.size(); ++i)
      |                     ~~^~~~~~~~~~~~~~~
notes/ch11/code/m090-flag-argument.cpp: In function ‘int main()’:
notes/ch11/code/m090-flag-argument.cpp:29:23: warning: comparison of integer expressions of different signedness: ‘int’ and ‘std::vector<double>::size_type’ {aka ‘long unsigned int’} [-Wsign-compare]
   29 |     for (int i = 0; i < above.size(); ++i)
      |                     ~~^~~~~~~~~~~~~~
notes/ch11/code/m090-flag-argument.cpp:34:23: warning: comparison of integer expressions of different signedness: ‘int’ and ‘std::vector<double>::size_type’ {aka ‘long unsigned int’} [-Wsign-compare]
   34 |     for (int i = 0; i < below.size(); ++i)
      |                     ~~^~~~~~~~~~~~~~
3.14159 2.71828 
-1.23456 -3.14159 
```

**2. 修正版（`Listing 11.18` 拆分 ＋ 原書挑戰題樣板 ＋ C++11 `std::copy_if` + ASan／UBSan）：0 警告、三種寫法結果完全一致**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch11/code/m090-single-responsibility.cpp -o /tmp/m090-good && /tmp/m090-good
[Listing 11.18] filter_above: 3.14159 2.71828 
[Listing 11.18] filter_below: -1.23456 -3.14159 
[Template 挑戰] greater<double>: 3.14159 2.71828 
[Template 挑戰] less<double>   : -1.23456 -3.14159 
[C++11 copy_if] lambda > 0    : 3.14159 2.71828 
```

### 4.5 筆者補充：命名精準度、`0.0` 邊界與原書勘誤

*(筆者補充)* 實務上撰寫過濾函式時，有三點值得額外留意：

1. **小心英文動詞 `filter` 的語意雙關與 `0.0` 邊界**：英文 `filter_below` 在不同團隊裡有時被理解為「保留小於零」，有時卻被理解為「濾掉（移除）小於零」；原書 Problem 段落也出現用詞混雜（正文寫 *"which values are eliminated"*，實際程式碼 `less_than == true` 卻是**保留** `< 0` 的元素）。實務上命名為 `keep_positive`／`keep_negative`（或 `select_above_zero`／`select_below_zero`）更能徹底消滅誤會。此外請留意 `Listing 11.17` 與 `11.18` 對 **`0.0` 兩邊都不保留**（`v > 0` 與 `v < 0`），與 Mistake 89 的 `cleanse()`（`v >= 0`）定義略有不同，設計規格時務必把邊界值寫進函式文件或測試裡。
2. **現代 C++ 優先用標準庫 `<algorithm>` 或 `<ranges>`**：若只需要把符合條件的元素拷貝出來，C++11 已有 `std::copy_if` 搭配 lambda（見 [`m090-single-responsibility.cpp`](code/m090-single-responsibility.cpp)，呼應 Mistake 13 與 Mistake 23），C++20 更有 `std::views::filter` 可做零配置的惰性串流過濾。把單純的迴圈交給標準庫，就更不需要手寫萬能旗標函式了。
3. **原書小註記**：
   - 原書 `Listing 11.17` 與 `Listing 11.18` 皆省略了 `#include <iostream>` 與 `#include <vector>`，且手寫 `for (int i = 0; i < vec.size(); ++i)` 會在 `-Wall -Wextra` 下觸發 `-Wsign-compare` 警告（修正版已改用 C++11 範圍迴圈）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 單一職責（single responsibility） | 每個函式只專注完成一件明確定義的任務，不身兼多條分歧行為 |
| 旗標引數（flag argument） | 傳入 `bool` 或模式碼以在函式內部切換不同執行分支的反模式 |
| 控制耦合（control coupling） | 呼叫端藉由傳入控制旗標來決定被呼叫函式內部流程的緊密耦合現象 |
| 控制結構（control structure） | 迴圈（`for`/`while`）與條件分支等骨架程式碼；重複簡單骨架遠勝過把不相關業務知識強行耦合 |
| 函式物件／比較子（function object / comparator） | 如 `std::greater<T>`、`std::less<T>` 等可呼叫型別，可透過樣板參數在編譯期注入比較規則 |

---

## 6. 重點整理

**原書 Recommendations**
- 讓每個函式在職責上各自獨立，只承擔**一個**清楚闡述的目的。
- 不要害怕在不同函式間重複單純的控制結構（例如 `for` 迴圈）——在一個函式裡行得通的迴圈骨架，在另一個函式裡也同樣可靠。
- 不要過度執著於消除所有表層程式碼重複；真正該做的是把「領域知識」隔離在單一函式或一組協調良好的函式（通常是類別）裡。

**筆者實務補充**
- 在 code review 看到 `foo(x, true)`／`foo(x, false)` 時，優先思考能否拆成兩個具名函式；若條件真的需要高度泛化，請改用函式樣板傳入謂詞（`std::greater`／`std::less`）或直接採用 C++11 `std::copy_if` ＋ lambda，千萬別用 `bool` 旗標硬揉成一團。

- **See also**：
  - [Mistake 23：Writing excessive standalone functions](../ch04/m023-writing-excessive-standalone-functions.md)（運用現代 C++ lambda 取代瑣碎的一次性獨立函式）
  - [Mistake 89：Overly long functions with multiple behaviors](m089-overly-long-functions-with-multiple-behaviors.md)（將多步驟長函式拆成短小函式與編排函式）
- **所以呢**：到這裡我們把第 11 章「函式設計與參數使用」的核心陷阱全數走完——從參數預設、斷言、傳參型別、參數物件到單一職責拆分。下一章第 12 章（General coding）將把焦點轉向日常寫程式時最容易疏忽的運算與語法地雷，第一篇 [Mistake 91](../ch12/m091-improperly-handling-division-by-zero.md) 先來看**除以零的正確處理方式**。
