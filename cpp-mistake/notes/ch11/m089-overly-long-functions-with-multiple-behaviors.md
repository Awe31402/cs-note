# Mistake 89：把多種行為塞進過長的函式（Overly long functions with multiple behaviors）

> 原書：Ch11 §11.9（Part 3 Classic (premodern) C++ ／ 第 11 章 Functions and coding）｜分類：可讀性（readability）／可理解性（comprehensibility）｜最低標準：C++98

把好幾個接續執行的步驟全寫進同一個函式裡，短期看似省了幾個函式宣告，但隨著需求不斷往上堆疊，函式很快就會膨脹到無法一眼看懂、難以單獨測試，甚至因為做太多事而再也取不出準確的名稱。反過來說，如果只是把大函式拆成三個小函式、卻要呼叫端自己按順序一個個呼叫，又會把底層流程洩漏出去——正確解方是拆出小函式後，再由一個**編排函式（orchestrator function）**統一串接。

---

## 1. 基本概念

- **單一行為與可命名性（communicative naming）**：一個好函式應能在幾秒內看懂在做什麼，並用簡短精準的名字說清楚全部行為。如果一個函式得取名為 `compute_standard_deviation_after_removing_negative_values` 才算誠實，就代表它承載了太多行為。
- **老闆程式碼（boss code）與不微管理原則**：原書將高階呼叫端（如 `main()`）比喻為「老闆」——老闆只負責下達高階目標並提供必要資料，不該「微管理（micromanage）」底層每個子步驟的先後順序。
- **編排函式（orchestrator function）**：本身不包含繁複的演算法或迴圈細節，只負責按正確順序呼叫數個單一行為的小函式並傳遞中間結果，讓高階呼叫端維持簡潔且穩定。
- **處理多步驟邏輯的四種組織方式比較** *(筆者補充：整理原書分析與實務重構)*：

| 組織方式 | 函式名稱能否名實相符 | 呼叫端是否須知道步驟順序 | 子步驟能否獨立測試／複用 | 評價 |
| --- | --- | --- | --- | --- |
| 單體長函式（Listing 11.15） | 否（常隱藏前置清理等副作用） | 不必 | 不能（邏輯全黏在同一個作用域） | ⚠ 反模式：越改越肥、難以維護 |
| 只拆小函式、由呼叫端串接（微管理老闆） | 是 | **必須**（每處呼叫端都要照順序呼叫） | 能 | ⚠ 錯誤拆分：流程細節外洩、呼叫點重複 |
| 小函式 ＋ 編排函式（Listing 11.16） | 是（子函式各司其職，編排層讀起來像目錄） | 不必（介面不變） | 能（每個子函式各自獨立） | ✓ 原書推薦正解 |
| 資料管線／範本組合（如 C++20 Ranges） | 是（每階段皆有語意明確的轉換子） | 依場景由編排層包裝 | 能 | ✓ 現代 C++ 進階延伸（適合串流轉換） |

> "The most significant effect of this mistake is on readability (comprehensibility). Putting a small amount of code in each function can negatively affect effectiveness. Still, an argument can be made that a developer is more productive in the long term by writing short functions." — Ch11 §11.9 Mistake 89

---

## 2. 錯誤長什麼樣（全景）

![長函式三種結構比較：單體巨獸 vs 微管理老闆 vs 編排函式](figs/m089-three-designs.png)

- **辨識特徵（code smell）**：
  - 函式內出現多個彼此接續的 `for` 迴圈或明顯以空白行隔開的「段落」（第一段清理資料、第二段算平均、第三段算標準差），甚至還需要加註解標示 `// Step 1 ...`、`// Step 2 ...` 才讀得下去。
  - 區域變數在函式後半段被重複清空再用（如 `Listing 11.15` 裡先用 `sum` 算平均，後面再把 `sum = 0.0;` 重設來算平方差）。
  - 函式名稱只描述最後一個動作（`std_dev`），卻悄悄藏了資料過濾等未說明的前置行為。
  - **編譯器警告**：長函式本身沒有專屬語法警告；不過原書 `Listing 11.15` 內三處 `for (int i = 0; i < values.size(); ++i)` 在開啟 `-Wall -Wextra` 時皆會觸發 `-Wsign-compare`（有號 `int` 與無號 `size_t` 比較）。
- **出事層級**：**維護期（maintainability）與測試期（testability）**——短期看似能跑，但只要需求追加、邊界條件出錯或需要單獨複用其中一段邏輯（例如別處也想算 `arith_mean`），就只能複製貼上或硬在巨型函式裡繼續塞程式碼。

### 2.1 相關語言規則地圖

```text
C++98  function decomposition / orchestrator    ---- 拆成單一行為小函式並以編排層串接（本篇核心）
C++98  inline / NRVO                            ---- 拆成小函式回傳 vector 幾乎無額外複製成本
C++11  range-based for (for (double v : vals))  ---- 取代手寫索引，同時消滅 -Wsign-compare 警告
C++11  <numeric> / <algorithm>                  ---- 可用 std::accumulate / std::copy_if 進一步簡化
```

---

## 3. 判斷與修正流程

入口：在 code review 看到一個函式超過一頁、需要空白行分段才能讀懂，或名字無法完整概括它做的所有事情。

```text
檢視該函式內部是否包含兩個以上獨立、可單獨命名的行為階段？
    否 -> 維持單一簡短函式，確認名稱清楚
    是 -> 這些階段是「接續合作的管線步驟」（先清理 -> 算平均 -> 算標準差）嗎？
        是 -> 將每個階段抽成獨立小函式（各自取精準名稱，可單獨測試）      ## 4.1 / 4.2
            是否直接讓 main() / 呼叫端依序呼叫這三個小函式？
                不要 -> 避免呼叫端變成「微管理老闆」、洩漏步驟順序         ## 4.3
                改做 -> 保留或新增一個編排函式（orchestrator）封裝串接順序 ## 4.3 / 4.4
                    確認每個子函式的前置條件（如 empty / size < 2 防呆）  ## 4.4 / 4.5
        否（同函式靠 bool 旗標在多條行為間二選一）-> 見 Mistake 90 直接拆分  ## 6. 重點整理
```

![編排函式呼叫時序圖（Listing 11.16）](figs/m089-orchestrator-seq.png)

---

## 4. 詳細分析

### 4.1 Problem：一個 `std_dev` 暗藏三個不同行為（Listing 11.15）

> "The code flows logically from top to bottom; however, the function could be more easily grasped at one glance. Worse, the function’s name of std_dev does not communicate that data cleansing would be involved. This misnaming easily tricks the reader into thinking that only the standard deviation is being computed." — Ch11 §11.9 Mistake 89 / Problem

原書 `Listing 11.15` 展示了一個看似「由上而下很順暢」、實則暗藏三段獨立行為的函式：先偷偷移除負數、再算算術平均，最後才算標準差：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 11.15，補上標頭檔以便編譯）
#include <cmath>
#include <iostream>
#include <vector>

double std_dev(const std::vector<double>& values) {
    // ⚠ 行為 1：暗中過濾負數（函式名稱 std_dev 完全沒透露！）
    std::vector<double> new_values;
    for (int i = 0; i < values.size(); ++i)
        if (values[i] >= 0)
            new_values.push_back(values[i]);

    // ⚠ 行為 2：計算算術平均數
    double sum = 0.0;
    for (int i = 0; i < new_values.size(); ++i)
        sum += new_values[i];
    double mean = sum / new_values.size();

    // 行為 3：只有最後這段才符合函式名稱 std_dev
    sum = 0.0;
    for (int i = 0; i < new_values.size(); ++i)
        sum += std::pow(new_values[i] - mean, 2);
    return std::sqrt(sum / (new_values.size() - 1));
}
```

如果未來再追加「移除極端離群值」「記錄被剔除的筆數」等需求，開發者很容易順手繼續往這個函式裡塞，幾次迭代下來就變成原書作者親身經歷的 1,200 行無人敢動的巨型函式。

### 4.2 Analysis：邏輯相連不等於應該寫在同一個函式裡

> "This function has three distinct behaviors. (Refer to the See Also section for another mistake that addresses a related problem from this viewpoint.) These behaviors flow logically; each must be done to arrive at the answer. It is easy to assume that since these behaviors are required, they can or should be written one after the other." — Ch11 §11.9 Mistake 89 / Analysis

「這三個步驟必須一起完成才能算出結果」，是最常見、也最具誤導性的合併理由：
1. **可讀性惡化**：讀者不能只掃一眼高階步驟，必須逐行讀完所有迴圈與變數重用（`sum` 被重設兩次）才能反推意圖。
2. **可測試性（testability）喪失**：想針對「負數清理」或「算術平均」寫獨立單元測試時無從下手，只能透過整個 `std_dev()` 黑箱間接驗證。
3. **重用困難**：專案另一處也需要計算 `arith_mean` 時，因為邏輯被焊死在 `std_dev()` 裡面，開發者往往被迫再重寫一遍。

### 4.3 Solution：拆出三個小函式 ＋ 一個編排函式（Listing 11.16）

> "The correct solution is to write the three functions that contain the needed functionality and add a fourth that orchestrates them. The following code exhibits this approach. The boss code calls the std_dev function as before without knowing the details necessary to compute the result." — Ch11 §11.9 Mistake 89 / Solution

原書強調不要犯「把三個子函式直接丟給 `main()` 自己按順序呼叫」的微管理錯誤，而是拆出 `cleanse()`、`arith_mean()`、`std_deviation()` 三個各司其職的小函式，再用 `std_dev()` 作為**編排函式（orchestrator）**將它們串起來：

```cpp
// 正確示範（改寫自原書 Listing 11.16，改用範圍迴圈消除 -Wsign-compare）
std::vector<double> cleanse(const std::vector<double>& values) {
    std::vector<double> good;
    for (double v : values)
        if (v >= 0.0)
            good.push_back(v);
    return good;
}

double arith_mean(const std::vector<double>& values) {
    double sum = 0.0;
    for (double v : values)
        sum += v;
    return sum / static_cast<double>(values.size());
}

double std_deviation(const std::vector<double>& values, double mean) {
    double sum = 0.0;
    for (double v : values)
        sum += std::pow(v - mean, 2);
    return std::sqrt(sum / static_cast<double>(values.size() - 1));
}

// 編排函式（orchestrator）：三行就讀完高階流程，呼叫端（boss code）介面完全不動
double std_dev(const std::vector<double>& values) {
    std::vector<double> new_values = cleanse(values);
    double mean = arith_mean(new_values);
    return std_deviation(new_values, mean);
}
```

拆完之後，讀 `std_dev()` 就像讀目錄一樣清楚：第一步 `cleanse`、第二步 `arith_mean`、第三步 `std_deviation`。高階呼叫端 `main()` 一行都不用改，既不暴露底層細節，又能讓每個小函式獨立測試與複用。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch11/code/m089-long-function.cpp`](code/m089-long-function.cpp) 與 [`notes/ch11/code/m089-orchestrator.cpp`](code/m089-orchestrator.cpp)）。

**1. 錯誤版（原書 `Listing 11.15`）：可執行，但原書手寫 `int i < values.size()` 觸發 3 條 `-Wsign-compare` 警告**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch11/code/m089-long-function.cpp -o /tmp/m089-bad && /tmp/m089-bad
notes/ch11/code/m089-long-function.cpp: In function ‘double std_dev(const std::vector<double>&)’:
notes/ch11/code/m089-long-function.cpp:11:23: warning: comparison of integer expressions of different signedness: ‘int’ and ‘std::vector<double>::size_type’ {aka ‘long unsigned int’} [-Wsign-compare]
   11 |     for (int i = 0; i < values.size(); ++i)
      |                     ~~^~~~~~~~~~~~~~~
notes/ch11/code/m089-long-function.cpp:17:23: warning: comparison of integer expressions of different signedness: ‘int’ and ‘std::vector<double>::size_type’ {aka ‘long unsigned int’} [-Wsign-compare]
   17 |     for (int i = 0; i < new_values.size(); ++i)
      |                     ~~^~~~~~~~~~~~~~~~~~~
notes/ch11/code/m089-long-function.cpp:23:23: warning: comparison of integer expressions of different signedness: ‘int’ and ‘std::vector<double>::size_type’ {aka ‘long unsigned int’} [-Wsign-compare]
   23 |     for (int i = 0; i < new_values.size(); ++i)
      |                     ~~^~~~~~~~~~~~~~~~~~~
standard deviation is 0.299325
```

**2. 修正版（`Listing 11.16` 編排函式 ＋ 範圍迴圈 ＋ 邊界檢查 + ASan／UBSan）：0 警告、結果一致且子函式可獨立驗證與防呆**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch11/code/m089-orchestrator.cpp -o /tmp/m089-good && /tmp/m089-good
standard deviation is 0.299325
[獨立驗證] cleaned.size()=2, mean=2.92993, std_deviation=0.299325
[邊界攔截] 樣本標準差需要至少 2 筆有效資料
```

### 4.5 筆者補充：邊界防呆、效能迷思與原書勘誤

*(筆者補充)* 實務上拆分長函式時，常會遇到以下三個延伸問題與原書小細節：

1. **別忽略原書範例的除以零與無號數下溢邊界**：在 `Listing 11.15`／`11.16` 中，如果輸入的 `values` 全都是負數（`cleanse` 回傳空向量），`arith_mean` 會除以 `0` 產生 `nan`，而 `std_deviation` 的 `values.size() - 1` 更會因為 `std::size_t` 無號下溢變成極大值；即使只剩 1 筆有效資料，樣本標準差分母 `n - 1` 也是 `0`。拆成小函式後，在 `arith_mean`（檢查 `empty()`）與 `std_deviation`（檢查 `size() < 2`）各自守住前置條件（precondition），反而比塞在巨型函式裡更容易防呆（見 [`m089-orchestrator.cpp`](code/m089-orchestrator.cpp)）。
2. **「拆成小函式回傳 `std::vector` 會不會變慢？」**：在 C++11 之後幾乎不必擔心——具名回傳值最佳化（NRVO，見 Mistake 63）與移動語意（move semantics，見 Mistake 1）會消除 `cleanse()` 回傳 `std::vector<double>` 的深拷貝成本，編譯器也極擅長把短小函式內聯（inline）。只有效能剖析（profiling）真正證實瓶頸時，才需要做單趟演算法（如 Welford's algorithm）最佳化。
3. **原書小註記／勘誤**：
   - 原書 `Listing 11.15` 與 `Listing 11.16` 省略了 `#include <iostream>`、`#include <vector>` 與 `#include <cmath>`，且所有迴圈均使用 `for (int i = 0; i < values.size(); ++i)`，開啟 `-Wall -Wextra` 會觸發 `-Wsign-compare`（建議改用 C++11 範圍迴圈，呼應 Mistake 6）。
   - 原書本節 **Recommendations** 第 4 條寫道 `"some will turn several parameters into a parameter object—excellent!"`——此句內容顯然是從前一篇 **Mistake 88**（參數物件）遺留過來；套用到 Mistake 89 對應的 IDE 自動重構手法應為 **Extract Function（萃取函式）**。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 編排函式（orchestrator function） | 不含細部演算法，專責按正確順序協調多個單一行為子函式的高階函式 |
| 老闆程式碼（boss code） | 原書用語，指高階呼叫端（如 `main()`），只下達指令與傳遞資料、不微管理底層實作細節 |
| 單一行為／職責（single behavior / responsibility） | 每個函式只做一件清楚定義、可簡潔命名的事，便於閱讀、複用與測試 |
| 可測試性（testability） | 程式碼是否容易獨立撰寫自動化單元測試來驗證各個子行為的性質 |
| 萃取函式（Extract Function） | 常見 IDE 重構操作，將長函式中的一段獨立邏輯抽出成為具名子函式 |

---

## 6. 重點整理

**原書 Recommendations**
- 將過長的函式拆分成多個短小、一眼就能看懂的函式。
- 新增**編排函式（orchestrator function）**來協調這些拆出的小函式，避免高階呼叫端被迫微管理步驟順序。
- 為每個函式取能清楚描述其行為的名稱。
- 善用自動化重構工具（如 IDE 外掛）協助安全重構（註：原書此處舉例為把多參數轉成參數物件，實際對應本篇最常用的是 Extract Function）。

**筆者實務補充**
- 拆分後請一併檢查每個小函式的前置條件（例如空容器或分母為 `n - 1` 的邊界），並改用 C++11 範圍迴圈消除 `-Wsign-compare` 警告；靠編譯器的 NRVO 與 inline，不必為了假想效能而把所有邏輯硬擠在一個大函式裡。

- **See also**：
  - [Mistake 88：Passing excessive parameters](m088-passing-excessive-parameters.md)（透過參數物件縮減過長參數列）
  - [Mistake 90：Overly responsible functions](m090-overly-responsible-functions.md)（避免用布林旗標讓單一函式身兼多職）
  - [Mistake 97：Not using helper functions](../ch12/m097-not-using-helper-functions.md)（善用輔助函式消除重複與提升清晰度）
- **所以呢**：Mistake 89 解決的是把「先 A、再 B、後 C」這類循序步驟全塞在一起的長函式；但如果函式不長，卻塞了一個 `bool` 旗標讓它「一下做 A、一下做 B」身兼兩職，又會帶來什麼問題？下一篇 Mistake 90 馬上揭曉。
