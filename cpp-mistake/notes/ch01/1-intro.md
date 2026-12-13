# 第 1 章 導論：能力越強，責任越大（C++: With great power comes great responsibility）

> 原書：Ch1 §1.1–§1.5（導論，不屬於任何 Part）｜分類：理論篇（介紹正確性／可讀性／有效性／效能四種分類）｜最低標準：—

C++ 程式碼常常一寫就是十年、上百萬行，裡面混著 C++98、C++11、C++20 各個年代的寫法，大多數人也沒有機會整份重寫。這一章告訴你：這本書挑了 100 個常見錯誤，每個錯誤都用四把尺來量（正確性、可讀性、有效性、效能），而且會依「認出來 → 搞懂 → 修好 → 學起來」四步走。讀完這篇，你就知道後面 100 篇在講什麼、為什麼這樣排。

---

## 1. 基本概念

> "Each mistake is analyzed according to four prioritized characteristics that involve development and execution." — Ch1 §1.2

| 分類 | 在問什麼 | 原書的經驗法則（rule of thumb） | 本筆記裡的例子 |
| --- | --- | --- | --- |
| 正確性（correctness） | 結果對不對？有沒有未定義行為（UB）？ | 精準解決問題，不帶來不想要的副作用 | [M33](../ch05/m033-using-c-style-strings.md) 少配 1 個位元組 |
| 可讀性（readability） | 別人看得懂你的意圖嗎？ | 程式是寫給下一個開發者看的（編譯器不在乎） | [M29](../ch05/m029-accessing-disk-files-using-file.md) 一堆否定判斷 |
| 有效性（effectiveness） | 有沒有用對語言功能、省下開發時間？ | 用對的功能做它該做的事 | [M27](../ch05/m027-depending-on-macros.md) 巨集換成 `constexpr` |
| 效能（performance） | 演算法、資料結構跟硬體配合得好不好？ | 了解各種做法的成本，用 profiler 找瓶頸 | [M33](../ch05/m033-using-c-style-strings.md) `strlen` 讓迴圈變 O(n²) |

- 四個分類**有先後**（prioritized）：先求對，再求好讀、好寫，最後才是快。
- **未定義行為（UB）**：標準沒規定結果的操作。可能當掉、可能「剛好能動」，編譯器也可以把它整段最佳化掉。原書說要「不計代價避免」。
- 每篇 Mistake 都照固定格式寫：開頭一句講影響哪些分類 → **Problem** → **Analysis** → **Solution** → **Recommendations**（多半附 **See also**）。本筆記的 4.1～4.3 就是對應前三段。

---

## 2. 錯誤長什麼樣（全景）

![四種分類和出現次數](figs/1-categories.png)

*(筆者補充)* 數一數 100 個 Mistake 開頭那段標了哪些分類：有效性 70 次、可讀性 64 次、正確性 62 次、效能只有 23 次。這本書的重點不是「讓程式變快」，而是「讓程式寫對、寫清楚、用對工具」。（數法：在 `book-txt/` 每個 Mistake 標題後的第一段找這四個英文字，一篇可以算好幾個。Mistake 45 開頭沒寫分類。）

![全書地圖](figs/1-book-map.png)

全書**倒著講**：先講 Modern C++（C++11 以後），再講過渡期（從 C 帶來的習慣），最後講 C++98／03 的經典問題。原因是作者認為現代寫法對所有人都有用，所以放前面。

### 2.1 這些錯誤從哪裡來（§1.4）

```text
錯誤的來源（§1.4）
├── 類別設計（class design）           語言幾乎不限制你怎麼定義新型別
├── 程式實作（program implementation）  一般性的設計、實作問題
├── 函式庫問題（library problems）      不懂函式庫或模板該怎麼用
├── Modern C++                          有更好的新功能，卻沒用上
├── 舊標準和舊用法（old standards）     在新功能出現前寫的程式碼
└── 經驗流失、教學過時                  老手離開；教科書還在教 premodern 寫法
```

---

## 3. 概念關係樹

入口：手上有一份會動、但很舊的 C++ 程式碼

```text
舊程式碼 ->
    技術債（technical debt）累積：舊寫法和新寫法混在一起              ## 4.1
    沒機會整份重寫 -> 找「重複出現的錯誤模式」，一次修一類
        例：把編譯器警告全部印出來，挑一種警告整份修掉               ## 4.1
            先跟團隊講好、一次不要修太多、每次都要測試
        或：反正要改這個檔案，就順便修檔案裡的其他問題
    每個錯誤用四把尺量：正確性 > 可讀性 > 有效性 > 效能                ## 4.2
    學習四步：認出來 -> 搞懂為什麼 -> 修好 -> 變成自己的直覺           ## 4.3
    錯誤分成六種來源（2.1）；全書依年代倒著排                          ## 4.4
```

---

## 4. 詳細分析

### 4.1 §1.1 錯誤從哪來、怎麼一次修一類（Listing 1.1）

> "Rather than choosing an either/or approach, where old code is largely fixed or neglected, the closest approach to the ideal is discovering and resolving frequently appearing patterns." — Ch1 §1.1

原書的例子：把整個產品的編譯輸出拿來看，會發現同一種警告一直出現，例如 `-Waddress`。Listing 1.1 用一個小程式示範三種會觸發 `-Waddress` 的寫法：

```cpp
// 原書 Listing 1.1（⚠ 錯誤示範；註解是筆者加的）
int cleanup() {
    return 0;
}
int main() {
    // 少了 ()：只是取函式位址，沒有呼叫
    cleanup;
    // 函式位址永遠不是 0，!(…) 永遠是 false
    if (!(cleanup)) {
        …
    }
    const char* message = "Hello, world";
    // 比的是兩個指標，不是字串內容
    if (message == “Hello, world”) {
        …
    }
    return 0;
}
```

> "Proceed with caution, restraint, and adequate testing." — Ch1 §1.1.1

> 📝 **筆者註記**：
> - 原書正文說這個例子在「Mistake 57」，但 Mistake 57 是 virtual destructor。講編譯器警告的是 **[Mistake 100](../ch12/m100-ignoring-compiler-warnings.md)（Ignoring compiler warnings）**。
> - Listing 1.1 第三個 `if` 用了彎引號 `“Hello, world”`，照抄會編譯錯誤（`extended character “ is not valid in an identifier`），要改成一般的 `"`。`…` 也要自己補上內容。
> - 原書說 `message == "Hello, world"`「always false」。其實結果是**未指定（unspecified）**的：同樣內容的字串字面值可能共用同一塊記憶體。本機 g++ 和 clang 都讓它們共用，所以比較結果是 **true**（4.4）。g++ 自己的警告也寫的是「results in unspecified behavior」。要比內容，用 `strcmp` 或 `std::string`。

### 4.2 §1.2 一個錯誤的解剖：四種分類

> "One important category of mistakes is correctness, which measures whether the code solves its intended problem without errors." — Ch1 §1.2.1

> "The rule of thumb is to write the code for another developer’s consumption (the compiler does not care), express yourself so that someone else understands your thought process clearly and quickly, and conform to any mandatory style guidelines." — Ch1 §1.2.2

> "A rule of thumb is to use the correct feature for its intended purpose." — Ch1 §1.2.3

> "Profiling tools should be used to discover actual bottlenecks and hotspots." — Ch1 §1.2.4

- 原書特別說每個 Mistake「stands alone」：為了好講，把每個錯誤單獨拿出來，代價是看不到它對其他程式碼的連鎖影響。
- 有些錯誤會在好幾章重複出現，因為 C++ 的功能很少只影響一小塊。

### 4.3 §1.3 從錯誤中學習：四個步驟

> "Awareness is the first step toward better programming." — Ch1 §1.3.1

| 小節 | 步驟 | 重點 |
| --- | --- | --- |
| §1.3.1 | 認出來（noticing） | 模式辨識：見過一次，下次就認得 |
| §1.3.2 | 搞懂（understanding） | 以前的最佳實務，今天可能已經不是最好的 |
| §1.3.3 | 修好（fixing） | 不懂為什麼就修，跟「訓練過的猴子」沒兩樣 |
| §1.3.4 | 學起來（learning） | 像上健身房：不針對某項運動，但什麼都變強；之後也能在 code review 幫別人 |

> "Without the accompanying recognition and understanding of why the mistake is a problem, we are little more than mechanical units modifying source code (hypothetically, a monkey could be trained to do the same)." — Ch1 §1.3.3

本筆記每篇的段落剛好對應這四步：「2. 錯誤長什麼樣」是認出來，「4.2 Analysis」是搞懂，「4.3 Solution」和「3. 判斷與修正流程」是修好，「6. 重點整理」是學起來。

### 4.4 §1.4–§1.5 錯誤的來源和全書組織

> "Consider this list as my top 100; a different author would correctly have chosen another top 100." — Ch1 §1.4

> "The book is laid out in reverse chronological order, where modern C++ problems are dealt with first." — Ch1 §1.5

- 六種來源見 2.1。原書特別點名「教學過時」：有些最新的 C++ 教科書，給的建議還是 premodern 的。
- 原書的程式碼**多半是 C++98／03 風格**，作者用 g++ 11.3.0（Ubuntu 22.04 LTS，WSL 2）；作者自己工作的程式碼大部分也只能用到 C++03。

*(筆者補充)* 本筆記的環境跟原書很接近：g++ 11.4、clang 14、Ubuntu 22.04，編譯一律用 `-std=c++20 -Wall -Wextra`。g++ 11 的 libstdc++ 沒有 `std::format`，第 4 章的 [Mistake 20](../ch04/m020-not-using-new-formatting-functionality.md) 改用 clang 14＋libc++（`scripts/cxx_format.sh`）。

#### 實測

*(筆者補充)* `notes/ch01/code/1-listing-1-1.cpp`（Listing 1.1，彎引號改成 `"`，`…` 換成印一行字；`-DFIXED` 加上修正版）：

```text
$ g++ -std=c++20 -Wall -Wextra 1-listing-1-1.cpp -o x && ./x       # g++ 11.4，-O0／-O2 都一樣
11:5: warning: statement is a reference, not call, to function ‘cleanup’ [-Waddress]
11:5: warning: statement has no effect [-Wunused-value]
13:11: warning: the address of ‘int cleanup()’ will never be NULL [-Waddress]
17:17: warning: comparison with string literal results in unspecified behavior [-Waddress]
message == "Hello, world" 成立

$ clang++ -std=c++20 -Wall -Wextra 1-listing-1-1.cpp -o x && ./x   # clang 14
13:11: warning: address of function 'cleanup' will always evaluate to 'true' [-Wpointer-bool-conversion]
17:17: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead) [-Wstring-compare]
11:5: warning: expression result unused [-Wunused-value]
message == "Hello, world" 成立
```

1. **三個寫法 g++ 都抓到了**，但要開 `-Wall`：只寫 `g++ -std=c++20 1-listing-1-1.cpp`，**一個警告都沒有**。原書說「把編譯輸出拿來研究」，前提是警告有打開。
2. `cleanup;` 那行 `cleanup()` 沒被呼叫；`if (!(cleanup))` 永遠不成立：兩個都沒印出東西。
3. **字串比較是 true**：`message == "Hello, world"` 印出「成立」，因為 g++／clang 把同一個檔案裡相同的字面值合併成一份（加 `-fno-merge-constants` 也一樣）。換一個編譯器、或字串來自不同檔案，就可能變成 false。這正是「unspecified」的意思：不能依賴它。
4. 修正版（`-DFIXED`）：`cleanup()`、`if (!cleanup())`、`std::strcmp(message, "Hello, world") == 0` 都照預期執行。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 技術債（technical debt） | 過去的權宜做法累積下來，讓之後的修改越來越難 |
| 未定義行為（undefined behavior，UB） | 標準不規定結果；編譯器可以任意處理 |
| 未指定行為（unspecified behavior） | 標準允許幾種結果，但不要求實作說明選哪種 |
| `-Waddress` | g++ 對「可疑的位址用法」的警告，包含在 `-Wall` 裡 |
| premodern C++ | C++11 以前（C++98、C++03）的 C++ |
| profiler | 量測程式時間花在哪裡的工具（例如 `perf`） |

---

## 6. 重點整理

**原書 Summary**
- 了解常見 C++ 錯誤背後的原因。
- 在現有、正在運作的程式碼裡認出這些錯誤。
- 從正確性、可讀性、有效性、效能四個角度分析程式碼。
- 知道在哪裡、怎麼修改程式碼來解決這些錯誤。
- 寫出避開這些錯誤、適當使用現代寫法的程式碼。
- 把學到的問題和解法教給別人。

**筆者實務補充**
- 原書的四個分類裡，效能出現得最少（23 次），有效性最多（70 次）：這本書主要在教「寫對、寫清楚、用對工具」。
- 修舊程式碼的實用做法：把 `-Wall -Wextra` 打開，挑一種警告整份修掉；一次不要修太多，每次都測試。
- 原書的程式碼有不少小錯（引號、漏 `#include`、說法跟實測不同），本筆記每篇都實際編譯執行，差異寫在 📝 筆者註記，彙整在 [README](../../README.md) 文末。俗話：書上的程式碼也是人寫的。

- **See also**：[Mistake 100](../ch12/m100-ignoring-compiler-warnings.md)（忽略編譯器警告，§1.1.1 的例子在這裡）。
- **所以呢**：下一篇 [Mistake 1](../ch02/m001-failing-to-use-move-semantics.md) 開始 Part 1 Modern C++：沒有用移動語意（move semantics）。
