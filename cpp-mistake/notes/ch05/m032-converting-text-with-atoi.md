# Mistake 32：用 atoi 轉換文字（Converting text with atoi）

> 原書：Ch5 §5.7（Part 2 Transitional C++ ／ 第 5 章 C idioms）｜分類：正確性為主，也影響可讀性、有效性｜最低標準：C++98（`istringstream`）；`std::stoi` 要 C++11；`std::from_chars` 要 C++17

`atoi("cat")` 回傳 0，`atoi("0")` 也回傳 0。你分不出使用者是打了 0，還是亂打一通。更糟的是 `atoi("99999999999")`：數字太大是未定義行為，本機回傳 `1215752191`，一個看起來很正常的數字。C++ 有三種會「回報錯誤」的轉法：`std::istringstream`（看 `fail()`）、`std::stoi`（丟例外）、`std::from_chars`（回傳錯誤碼）。但它們都會把 `"42abc"` 轉成 42，要自己檢查「整串都用完了沒」。

---

## 1. 基本概念

> "If the input is an empty string or no valid integer-type characters are found, the function quietly returns a 0 value." — Ch5 §5.7 Mistake 32 / Problem

| 方法 | 失敗時 | 前面的空白、`+` | 後面多出來的字 | 標準 |
| --- | --- | --- | --- | --- |
| `std::atoi(s)` | 回傳 0；太大是 UB | 接受 | 不管 | C |
| `std::strtol(s, &end, 10)` | 回傳 0／`LONG_MAX`，設 `errno` | 接受 | 用 `end` 看 | C |
| `std::istringstream >> v` | `fail()` 為 true | 接受 | 不管（要自己看 `eof()`） | C++98 |
| `std::stoi(s, &pos)` | 丟 `invalid_argument`／`out_of_range` | 接受 | 用 `pos` 看 | C++11 |
| `std::from_chars(b, e, v)` | `ec` 是 `invalid_argument`／`result_out_of_range` | **不接受** | 用 `ptr` 看 | C++17 |

- `from_chars` 不看 locale、不配置記憶體、不丟例外，是最快的一種，也最嚴格。
- `std::to_chars` 是反方向（數字 → 文字），取代 `sprintf`。

---

## 2. 錯誤長什麼樣（全景）

![四種轉法的結果](figs/m032-conversions.png)

`"cat"` 只有 `atoi` 分不出來；`"42abc"` 四種方法都轉成 42，只有檢查 `pos`／`ptr` 才知道後面還有字；`"99999999999"` 的 `atoi` 給了一個假數字。

**怎麼認出來**：
- `atoi`、`atol`、`atof` 出現在讀使用者輸入、設定檔、命令列參數的地方。
- `std::stoi` 外面只 `catch (std::invalid_argument&)`，沒有 `out_of_range`。
- 轉完沒檢查是不是「整串都是數字」。
- 轉完的值用來當陣列索引、大小、迴圈次數。

### 2.1 相關語言規則地圖

```text
C／C++98  atoi／atol／atof（失敗回 0）、strtol／strtod（有 end 指標和 errno）；istringstream
C++11     std::stoi／stol／stoll／stoul／stof／stod、std::to_string；串流失敗時把值設成 0
C++17     std::from_chars、std::to_chars（<charconv>，整數）
C++17     浮點數的 from_chars 在 libstdc++ 11 才有
C++23     from_chars／to_chars 變成 constexpr（整數）
```

---

## 3. 判斷與修正流程

入口：要把一段文字轉成數字

```text
文字 → 數字 ->
    不要用 atoi／atol／atof                                        ## 4.3
    需要例外？-> std::stoi(s, &pos)
        catch invalid_argument 和 out_of_range 兩個（重點關注）     ## 4.4
        檢查 pos == s.size()，不然 "42abc" 也會過
    不想要例外、要快？-> std::from_chars
        檢查 ec == std::errc{} 而且 ptr == 結尾                    ## 4.4
        前面的空白、"+" 要自己先處理
    已經在用串流？-> istringstream，看 fail()，再看有沒有剩下的字
    轉完的值有範圍嗎（年齡 0～150）？-> 再檢查一次
    之後要 +1、*2？-> 小心 INT_MAX 溢位                             ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：`atoi` 分不出 0 和錯誤（Listing 5.14）

> "What is missing is the essential knowledge of whether the returned 0 is valid (e.g., the 0 digit was entered) or invalid (e.g., cat was entered)." — Ch5 §5.7 Mistake 32 / Problem

```cpp
// 原書 Listing 5.14（註解是筆者加的）
int main() {
    std::cout << "Enter your age: ";
    std::string input;
    std::cin >> input;
    // "cat" 和 "0" 都得到 0
    int age = atoi(input.c_str());
    std::cout << "On your next birthday, you will be " << age + 1 << " years old\n";
    return 0;
}
```

### 4.2 Analysis：回傳 0 的意思不清楚

> "The fundamental problem with the atoi class of functions is that the 0 return value needs to be clarified." — Ch5 §5.7 Mistake 32 / Analysis

> 📝 **筆者註記**：原書只講了「0 分不清楚」。`atoi` 還有一個更危險的問題：**數字超出 `int` 範圍是未定義行為**，不會回傳 0。本機 `atoi("99999999999")` 得到 `1215752191`（4.4），程式會當它是正常的年齡繼續跑。C 標準建議改用 `strtol`。

### 4.3 Solution：`istringstream`、`stoi`、`from_chars`（Listing 5.15、5.16）

> "A benefit of this method is the ability to test the input string stream for a failure, which the atoi type functions do not provide." — Ch5 §5.7 Mistake 32 / Solution

```cpp
// 原書 Listing 5.15（節錄，註解是筆者加的）
    std::istringstream is(input);
    int age;
    is >> age;
    // 轉不出來才是 fail；"42abc" 不算 fail
    if (is.fail()) {
        std::cout << "Invalid input\n";
        return 1;
    }
```

```cpp
// 原書 Listing 5.16（節錄，註解是筆者加的）
    // C++11
    try {
        age = std::stoi(input);
    // 只抓 invalid_argument；數字太大丟 out_of_range，沒人接
    } catch (const std::invalid_argument& e) {
        std::cout << "stoi: Invalid input\n";
        return 1;
    }
    // C++17
    auto result = std::from_chars(input.data(), input.data() + input.size(), age);
    // 只看 ec，沒看 result.ptr 有沒有走到結尾
    if (result.ec != std::errc()) {
        std::cout << "from_chars: Invalid input\n";
        return 1;
    }
```

> 📝 **筆者註記**：
> - Listing 5.16 的 `stoi` 只 `catch` 了 `std::invalid_argument`。輸入 `99999999999` 會丟 `std::out_of_range`，沒有人接，程式直接 `terminate`（exit 134）（4.4）。
> - Listing 5.15、5.16 三種寫法都把 `"42abc"` 當成 42。要嚴格，`stoi` 要傳第二個參數 `&pos` 並檢查 `pos == input.size()`；`from_chars` 要檢查 `result.ptr == input.data() + input.size()`。
> - 同一個輸入，`stoi` 和 `from_chars` 的結果可能不一樣：`+5` 給 `stoi` 是 5，給 `from_chars` 是 `invalid_argument`。Listing 5.16 輸入 `+5` 時會先印「6 years old」，再印「from_chars: Invalid input」。

### 4.4 實測

*(筆者補充)* `notes/ch05/code/m032-atoi.cpp`，每個命令列參數用四種方法轉（`stream` 是 Listing 5.15 的做法，另外看有沒有剩下的字；`stoi` 抓兩種例外並看 `pos`；`from_chars` 看 `ec` 和 `ptr`）：

```text
$ g++ -std=c++20 -Wall -Wextra m032-atoi.cpp -o x                 # g++ 11.4，零警告
$ ./x "cat" "42abc" "99999999999" "+5" ""
"cat"
  atoi       : 0
  stream     : fail（v=0）
  stoi       : invalid_argument
  from_chars : invalid_argument
"42abc"
  atoi       : 42
  stream     : 42（後面還有字）
  stoi       : 42（只用了 2 字）
  from_chars : 42（ptr 沒到結尾）
"99999999999"
  atoi       : 1215752191
  stream     : fail（v=2147483647）
  stoi       : out_of_range（原書沒抓）
  from_chars : result_out_of_range
"+5"
  atoi       : 5
  stream     : 5
  stoi       : 5
  from_chars : invalid_argument
""
  atoi       : 0
  stream     : fail（v=-1）
  stoi       : invalid_argument
  from_chars : invalid_argument
```

1. **串流失敗時的值**：`"cat"` 失敗時 `v` 被設成 0；太大時被設成 `INT_MAX`（C++11 起的規則）；空字串連讀都沒讀，`v` 保持原來的 -1。所以不檢查 `fail()` 的話，`v` 可能是 0、`INT_MAX`，或根本沒初始化。
2. **原書 Listing 5.16 本身**（`m032-listing-5-16.cpp`，用 `echo 輸入 | ./x` 跑）：

```text
41           → 印兩次「42 years old」，exit 0
cat          → stoi: Invalid input，exit 1
+5           → 「6 years old」然後「from_chars: Invalid input」，exit 1
2147483647   → 「-2147483648 years old」兩次（age + 1 溢位）
99999999999  → terminate called after throwing an instance of 'std::out_of_range'  what():  stoi，exit 134
```

   `2147483647` 轉換成功，但 `age + 1` 有號整數溢位（UB），本機印出 `-2147483648`。轉換成功之後，值的範圍還是要檢查。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| `atoi` | C 函式，把字串轉 `int`，失敗回 0，太大是 UB |
| `std::istringstream` | 從 `std::string` 讀資料的串流，`<sstream>` |
| `std::stoi` | C++11，字串轉 `int`，失敗丟例外 |
| `std::from_chars` | C++17，`<charconv>`，不丟例外、不看 locale，回傳 `{ptr, ec}` |
| `std::errc` | 錯誤碼列舉，`std::errc{}` 表示沒有錯 |
| 有號整數溢位（signed overflow） | 有號整數算出超過範圍的值，是 UB |

---

## 6. 重點整理

**原書 Recommendations**
- 用輸入串流，這樣能檢查失敗。
- 盡量用會丟例外的函式，容易檢查。
- 能改的話，把 `atoi` 換成更聰明的 C++ 做法。
- 有現代 C++ 可用時，考慮 `std::stoi` 或 `std::from_chars`。

**筆者實務補充**
- `stoi` 要接 `invalid_argument` 和 `out_of_range` 兩種例外；原書範例漏了後者，大數字會讓程式直接結束。
- 四種方法都會把 `"42abc"` 轉成 42：嚴格的話檢查 `pos`／`ptr` 有沒有走到結尾。
- `from_chars` 不吃前面的空白和 `+`；轉成功後還要檢查範圍（年齡、索引、大小）。俗話：數字是使用者打的，就當它是壞人打的。

- **See also**：[Mistake 33](m033-using-c-style-strings.md)（C 字串）、[Mistake 36](../ch06/m036-input-and-output-using-scanf-and-printf.md)（`scanf`／`printf`）。原書本節沒有列 See also。
- **所以呢**：下一篇 [Mistake 33](m033-using-c-style-strings.md)：C 字串要自己算長度、自己配置記憶體，原書的範例就少配了一個位元組。
