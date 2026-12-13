# Mistake 25：自己寫字串比對程式（Writing pattern-matching code）

> 原書：Ch4 §4.8（Part 1 Modern C++ ／ 第 4 章 Better modern C++: Additional topics）｜分類：有效性、正確性（對可讀性是負面的）｜最低標準：C++11

要檢查一個字串像不像 email，手寫的版本用 `find('@')`、`find('.')` 一步步檢查，很快就變得又長又漏洞百出。C++11 的 `<regex>` 讓你用一行**正規表示式**描述整個格式。不過原書的 regex 範例本身打錯字、編譯不過，而且用的 `regex_search` 只要字串**某一段**符合就算過，`"hi prof@nu.edu !!"` 也是合法 email。另外，libstdc++ 的 `std::regex` 遇到很長的輸入會把堆疊用光、直接當掉。

---

## 1. 基本概念

> "Regular expressions are designed to match textual patterns. Their language is complex and takes effort to learn, but developers find that effort well worth the price." — Ch4 §4.8 Mistake 25 / Solution

| 函式 | 意思 | `"hi prof@nu.edu !!"` |
| --- | --- | --- |
| `std::regex_match(s, re)` | **整個**字串都要符合 | 不符合 |
| `std::regex_search(s, re)` | 字串裡**某一段**符合就好 | 符合 |
| `std::regex_replace(s, re, fmt)` | 把符合的部分換掉 | — |
| `std::smatch m` | 存比對結果，`m[1]`、`m[2]` 是括號抓到的部分 | — |

| 常用語法 | 意思 |
| --- | --- |
| `[a-zA-Z0-9._%+-]` | 方括號裡任一個字元 |
| `+`、`*`、`{2,}` | 一次以上、零次以上、兩次以上 |
| `\.` | 字面上的點（沒跳脫的 `.` 是「任意字元」） |
| `( … )` | 分組，比對後可以取出 |
| `R"( … )"` | **原始字串**（raw string）：裡面的 `\` 不用再跳脫 |

---

## 2. 錯誤長什麼樣（全景）

![同一組 email 測資：手寫比對、regex_search、regex_match](figs/m025-email-tests.png)

同一組測資跑三種檢查。手寫版（Listing 4.18）除了前兩個正常地址，其他全部放過。原書的 `regex_search`（Listing 4.19，修正打字錯誤後）擋下了 TLD 太短的情況，但有空白、兩個 `@`、前後有雜字、結尾換行都照樣通過（紅色列），因為它只要求字串裡**有一段**長得像 email。換成 `regex_match` 才是「整串都要符合」。

**怎麼認出來**：
- 一連串 `find`、`substr`、`isalpha`、`if (pos == npos) return false;`。
- 每一個 `if` 旁邊都要寫註解說明在檢查什麼。

### 2.1 相關語言規則地圖

```text
C／POSIX  regcomp／regexec（<regex.h>）
C++11     <regex>：std::regex、regex_match、regex_search、regex_replace；原始字串 R"(…)"   ---- 本篇主角
C++17     std::string_view（regex 函式不直接支援，要轉成迭代器）
第三方    RE2、CTRE（編譯期 regex）、Boost.Regex：效能和安全性通常比 std::regex 好
```

---

## 3. 判斷與修正流程

入口：要檢查或拆解一段文字的格式

```text
檢查文字格式 ->
    格式有點複雜（多個部分、字元集合限制）？
        是 -> 正規表示式                                                 ## 4.3
            「整個字串」要符合？（重點關注）                              ## 4.4
                -> regex_match，不是 regex_search
            regex 物件建一次重複用（static 或 const 全域），不要每次呼叫都建   ## 4.4
            輸入長度沒有上限（使用者、網路）？
                -> 先檢查長度；libstdc++ 的 std::regex 輸入太長會堆疊溢位  ## 4.4
            需要效能？-> RE2、CTRE 等第三方
        很簡單（例如「以 .txt 結尾」）-> ends_with()、find() 就夠了
    正式驗證 email？-> 寄確認信；regex 只能擋明顯的錯
```

---

## 4. 詳細分析

### 4.1 Problem：手寫比對（Listing 4.18）

> "Code that analyzes the data for correct format, contents, or similar is challenging in all but the most straightforward cases." — Ch4 §4.8 Mistake 25 / Problem

```cpp
// 原書 Listing 4.18（註解是筆者加的）
bool isValidEmail(const std::string& e) {
    // 找 @
    size_t pos_at = e.find('@');
    if (pos_at == std::string::npos)  // no '@' found
        return false;
    if (pos_at == 0)  // no first word
        return false;
    // 找 @ 後面的第一個 .
    size_t pos_period = e.find('.', pos_at);
    if (pos_period == std::string::npos)  // no '.' found
        return false;
    if (pos_at + 1 >= pos_period)  // no middle word
        return false;
    // 只檢查「第一個點」是不是最後一個字元
    if (pos_period == e.length() - 1)  // no last word
        return false;
    return true;
}
```

原書標題就說了「with bugs」。實測（2. 的表格）：空白、第二個 `@`、`a@b.c.`（結尾的點不是第一個點，所以沒被檢查到）全部通過。

### 4.2 Analysis：越補越長，註解也會過時

> "Comments have the nasty habit of becoming stale or wrong after the first maintenance of the code." — Ch4 §4.8 Mistake 25 / Analysis

### 4.3 Solution：正規表示式（Listing 4.19）

> "This parser pattern is more precise than the code in listing 4.17 because it ensures that the top-level domain has at least two letters" — Ch4 §4.8 Mistake 25 / Solution

```cpp
// 原書 Listing 4.19（原樣，註解是筆者加的）
bool isValidEmail(const std::string& e) {
    // ⚠ [CA}+ 應為 ]+；整行也少了一個 )
    std::regex pattern(
        R"([a-zA-Z0-9._%+-][CA}+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,})";
    // ⚠ search：字串裡有一段符合就算過
    return std::regex_search(e, pattern);
}
```

```text
$ g++ -std=c++20 m025-listing-4-19.cpp      # 原樣編譯
error: expected ‘)’ before ‘;’ token
```

> 📝 **筆者註記（原書勘誤）**：
> - pattern 裡的 `[CA}+` 是打字錯誤，應為 `]+`（使用者名稱「一個以上」的允許字元）；`std::regex pattern(` 的右括號也少了，原樣編譯不過。修正後是 `R"([a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,})"`。
> - 正文說「more precise than the code in listing 4.17」，應為 Listing **4.18**（4.17 是上一篇的常數範例）。
> - 原書說 regex「Usually, they are implemented by a state machine」。理論上是如此，但 libstdc++ 的 `std::regex` 實作是**遞迴回溯**，這正是 4.4 長輸入會當掉的原因。

原書另外示範了原始字串的好處：比對兩個反斜線，一般字串要寫 `"\\\\"`，原始字串寫 `R"(\\)"` 就好。

### 4.4 實測：match vs search、建一次、長輸入

*(筆者補充)* `notes/ch04/code/m025-email.cpp`（`-O2`）：

```text
輸入                手寫  search  match
"prof@nu.edu"         1     1       1
"a@b.c"               1     0       0
"a b@c.com"           1     1       0
"a@b@c.com"           1     1       0
"hi prof@nu.edu !!"   1     1       0
"a@b.com\n"           1     1       0
"a@b..com"            1     1       1
...
user=prof domain=nu tld=edu
20000 次：每次建 regex 706 ms，建一次 3 ms，手寫 0 µs（60000）
```

1. **`regex_match` vs `regex_search`**：驗證格式要用 `regex_match`。`regex_search` 連 `"a@b.com\n"`（結尾帶換行，常見於讀檔沒去掉換行）都放過。
2. **`a@b..com` 三種都放過**：pattern 的網域部分允許 `.`，連續兩個點也算。regex 也只是照你寫的規則比，規則本身要測過。
3. **regex 建一次就好**：`std::regex` 的建構會把 pattern 編譯成內部結構，很貴。原書每次呼叫 `isValidEmail` 都建一次；實測 2 萬次是 706 ms，建一次重複用只要 3 ms，差了 200 多倍。手寫比對快到量不出來（編譯器可能把迴圈優化掉了）。
4. **長輸入會當掉**（`m025-long-input.cpp`，預設 8 MB 堆疊）：

```text
$ g++ -std=c++20 -O2 m025-long-input.cpp -o x
$ ./x 10000
username 10000 個字元：match=1
$ ./x 100000
Segmentation fault (core dumped)          ← exit 139
```

使用者名稱 10 萬個 `a` 就讓程式當掉。如果輸入來自網路，這就是一個阻斷服務（DoS）漏洞。驗證前先限制長度（email 最長 254 個字元），或改用不回溯的函式庫（RE2）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 正規表示式（regular expression） | 描述文字格式的小語言 |
| `std::regex_match` | 整個字串符合才算 |
| `std::regex_search` | 字串中有一段符合就算 |
| 原始字串（raw string literal） | `R"( … )"`，裡面的反斜線照字面，不用跳脫 |
| 回溯（backtracking） | 比對失敗時退回去試別的可能；libstdc++ 用遞迴實作 |
| TLD（top-level domain） | 頂級網域，`.edu`、`.tw` |
| DoS（denial of service） | 讓服務無法正常運作的攻擊，例如讓程式當掉 |

---

## 6. 重點整理

**原書 Recommendations**
- 值得花力氣學正規表示式；手寫的文字比對很難確保正確。
- 正規表示式表達力強但難讀難寫，要用各種你想得到的資料徹底測試。

**筆者實務補充**
- 驗證「整個字串」用 `regex_match`；原書的 `regex_search` 讓前後有雜字、結尾換行都通過。原書的 pattern 還有 `[CA}+` 打字錯誤，原樣編譯不過。
- `std::regex` 物件建一次重複用（實測快 200 多倍）。
- libstdc++ 的 `std::regex` 對長輸入會堆疊溢位（10 萬字元就當掉），外來輸入先限制長度。俗話：門口裝了掃描器，也要先限制行李尺寸。

- **See also**：[Mistake 22](m022-writing-nonportable-filesystem-code.md)（外部輸入要檢查錯誤）、[Mistake 21](m021-not-using-ranges-with-containers.md)。原書本節沒有列 See also。
- **所以呢**：第 4 章到這裡結束，Part 1「Modern C++」也結束了。下一章 [Mistake 26](../ch05/m026-always-declaring-variables-at-the-top-of.md) 進入 Part 2「Transitional C++」，從變數宣告的位置談起。
