# Mistake 29：用 FILE 存取磁碟檔案（Accessing disk files using FILE）

> 原書：Ch5 §5.4（Part 2 Transitional C++ ／ 第 5 章 C idioms）｜分類：有效性、可讀性｜最低標準：C++98（`std::ifstream`、`std::getline`）

C 讀文字檔的老套路是 `fopen` → `while (!feof(file))` → `fgets(buffer, SIZE, file)`。它能動，但有三個麻煩：一堆「否定」判斷（`!file`、`!feof`、`!fgets`）讀起來很累；固定大小的 buffer 不管選多大都可能太小（一行要讀好幾次）或太大（浪費）；最後還得記得 `fclose`，原書的範例就忘了。C++ 的 `std::ifstream` 加 `std::getline` 用 `std::string` 裝一整行，多長都行，而且離開範圍時解構子自動關檔（RAII）。

---

## 1. 基本概念

> "These problems can be solved using a C++ std::ifstream object." — Ch5 §5.4 Mistake 29 / Solution

| C 寫法 | C++ 寫法 | 差別 |
| --- | --- | --- |
| `FILE* f = fopen(p, "r");` | `std::ifstream f(p);` | 建構子就開檔 |
| `if (!f)` | `if (!f)` 或 `if (f.fail())` | 一樣能檢查 |
| `fgets(buf, SIZE, f)` | `std::getline(f, line)` | `line` 是 `std::string`，自動長大 |
| `fclose(f);` | （不用寫） | 解構子自動關，見 [Mistake 77](../ch10/m077-failing-to-use-the-raii-pattern.md) |
| `fprintf(f, …)` | `std::ofstream f(p); f << …;` | 寫檔也一樣 |

- `fgets(buf, n, f)`：最多讀 `n-1` 個字元，遇到 `\n` 就停（`\n` 會放進 buffer），最後補 `'\0'`。
- `std::getline(in, s)`：讀到 `\n` 為止，**丟掉** `\n`，不管多長。
- **RAII**（Resource Acquisition Is Initialization）：建構時拿資源，解構時放資源。

---

## 2. 錯誤長什麼樣（全景）

![fgets 和 getline 每行讀幾次](figs/m029-fgets-vs-getline.png)

buffer 是 100 格時，98 個字元的行一次讀完；剛好 99 個字元的行要讀兩次（第二次只拿到 `\n`）；250 個字元要讀三次。`getline` 每一行都是一次。

**怎麼認出來**：
- `FILE*`、`fopen`、`fgets`、`fscanf`、`fprintf` 出現在 C++ 程式。
- `while (!feof(f))` 這種迴圈（`feof` 要「讀失敗之後」才會變 true）。
- `char buffer[100]`、`#define MAXLINE 256` 這種「希望每行不超過」的大小。
- 有 `fopen` 卻找不到配對的 `fclose`，或中途 `return` 時漏掉。

### 2.1 相關語言規則地圖

```text
C／C++98  FILE*、fopen／fgets／fclose；std::ifstream、std::ofstream、std::getline
C++11     fstream 可以 move；建構子直接收 std::string
C++17     std::filesystem::path 可以直接給 fstream；std::filesystem::exists、file_size
C++23     std::print 可以印到 FILE*；std::spanstream
```

---

## 3. 判斷與修正流程

入口：要讀一個文字檔

```text
讀文字檔 ->
    一行一行讀？-> std::ifstream + std::getline(file, line)       ## 4.3
    檢查開檔
        if (!file) 或 file.fail()；想知道原因 -> std::strerror(errno)（POSIX 上可用）  ## 4.4
    迴圈條件
        不要 while (!feof(f)) / while (!file.eof())
        -> while (std::getline(file, line))（讀成功才進迴圈）     ## 4.3
    要關檔？-> 讓 ifstream 離開範圍；不得不用 FILE* 時用 unique_ptr 包起來  ## 4.4
    Windows 產生的檔（\r\n）？（重點關注）-> getline 會留下 '\r'，自己去掉  ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：fopen、feof、fgets（Listing 5.7）

> "The code in the following listing shows a common approach that attempts to open the file; tests if this assumption is accurate; and, if so, proceeds to read the file line by line." — Ch5 §5.4 Mistake 29 / Problem

```cpp
// 原書 Listing 5.7（註解是筆者加的）
// 希望每行不超過 99 個字元
const int SIZE = 100;
int main() {
    FILE* file;
    file = fopen("data.txt", "r");
    // 第一個否定判斷
    if (!file) {
        std::cerr << "Error opening file\n";
        return 1;
    }
    char buffer[SIZE];
    // 第二個否定判斷
    while (!feof(file)) {
        // 第三個否定判斷；一行太長就分好幾次讀
        if (!fgets(buffer, SIZE, file))
            break;
        std::cout << buffer;
    }
    // 沒有 fclose(file)
    return 0;
}
```

### 4.2 Analysis：否定邏輯、猜不準的 buffer、沒關的檔案

> "Negative logic is always more cognitively expensive than positive logic." — Ch5 §5.4 Mistake 29 / Analysis

> "Finally, the FILE object remains open." — Ch5 §5.4 Mistake 29 / Analysis

> 📝 **筆者註記**：
> - Listing 5.7 的註解 ❶ 說「每行 99 個字元以下」。實測是 **98 個字元以下**才會一次讀完：100 格要留一格給 `'\0'`，換行符號 `\n` 也要佔一格。剛好 99 個字元的行，`\n` 會留到下一次 `fgets`（4.4）。原書正文「buffer 應該再大一格」講的就是這件事。
> - 雖然一行被切成好幾次讀，Listing 5.7 **印出來的結果還是對的**，因為它原樣印出每一段、沒有自己加換行。問題在於「一次 `fgets` = 一行」的假設：如果程式要逐行處理（例如數行數、解析欄位），長行就會出錯。
> - `while (!feof(file))` 本身是有名的錯誤寫法：`feof` 只有在「已經讀失敗」之後才會是 true。原書靠迴圈裡的 `if (!fgets(…)) break;` 才沒出事。

### 4.3 Solution：`std::ifstream` 加 `std::getline`（Listing 5.8）

> "The std::ifstream object goes out of scope at the end of the main function. This fact ensures the file will be closed." — Ch5 §5.4 Mistake 29 / Solution

```cpp
// 原書 Listing 5.8（註解是筆者加的）
int main() {
    std::ifstream file("data.txt");
    if (file.fail()) {
        std::cerr << "Error opening file\n";
        return 1;
    }
    // 一行多長，line 就多長
    std::string line;
    // 讀成功才進迴圈
    while (std::getline(file, line))
        std::cout << line << '\n';
    return 0;
}   // file 的解構子在這裡關檔
```

> 📝 **筆者註記**：原書說 Listing 5.8「There is no negative logic」，但 `if (file.fail())` 和 `if (!fgets(…))` 一樣是在問「失敗了嗎」。真正的改善是迴圈條件 `while (std::getline(file, line))`：讀成功才進去，不用 `feof`、不用 `break`。

### 4.4 實測

*(筆者補充)* `notes/ch05/code/m029-file.cpp`，用法 `./x fgets|getline|leak|raii 檔案`。`fgets` 模式跑原書 Listing 5.7 的迴圈，每次 `fgets` 印出長度；`getline` 模式跑 Listing 5.8 的迴圈。測試檔 `data.txt` 有四行：5、98、99、250 個字元。

```text
$ g++ -std=c++20 -Wall -Wextra m029-file.cpp -o x        # g++ 11.4，零警告
$ ./x fgets data.txt
fgets #1 [6] 有\n
fgets #2 [99] 有\n
fgets #3 [99] 沒\n
fgets #4 [1] 有\n          # 99 個字元那行的 \n
fgets #5 [99] 沒\n
fgets #6 [99] 沒\n
fgets #7 [53] 有\n
$ ./x getline data.txt
line #1 [5]
line #2 [98]
line #3 [99]
line #4 [250]
```

1. **沒關的檔案會用光**（`leak` 模式，每圈 `fopen` 不 `fclose`）：

```text
$ (ulimit -n 1024; ./x leak data.txt; ./x raii data.txt)
第 1022 次 fopen 失敗：Too many open files
5000 次都成功
```

   1024 個 fd 扣掉 stdin／stdout／stderr，第 1022 次就失敗。`ifstream` 版每圈結束自動關檔，5000 次都沒事。（本機預設 `ulimit -n` 是 1048576，所以要先調小才看得到。）

2. **Windows 換行**：`crlf.txt`（`one\r\ntwo\r\n`）用 `getline` 讀，每行是 4 個字元，**結尾留著 `\r`**。拿來比對字串時要先去掉。
3. **最後一行沒有 `\n`**：`fgets` 和 `getline` 都會讀到它（`[15] 沒\n`、`line #2 [15]`）。
4. **開檔失敗的原因**：`ifstream` 本身不說原因。在 Linux 上 `std::strerror(errno)` 一樣能拿到 `No such file or directory`，但標準沒保證 `ifstream` 會設 `errno`。
5. **不得不用 `FILE*` 時**（例如要交給 C 函式庫）：用 `std::unique_ptr<FILE, decltype(&fclose)> f(fopen(p, "r"), &fclose);`，一樣自動關。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| `FILE*` | C 標準函式庫的檔案指標，要自己 `fclose` |
| `std::ifstream`／`std::ofstream` | C++ 的輸入／輸出檔案串流，`<fstream>` |
| `std::getline` | 從串流讀一整行到 `std::string`，丟掉 `\n` |
| 否定邏輯（negative logic） | 用「不是／失敗了嗎」來寫條件，讀起來要多轉一次 |
| RAII | 資源跟著物件的生命週期：建構時拿、解構時放 |
| fd（file descriptor） | 作業系統給每個開著的檔案的編號，數量有上限（`ulimit -n`） |

---

## 6. 重點整理

**原書 Recommendations**
- 用 `std::ifstream`、`std::ofstream` 讀寫檔案，比較簡單。
- 能用正面邏輯就用正面邏輯。

**筆者實務補充**
- `fgets` 的 buffer 是 `SIZE` 時，一次只能讀完 `SIZE-2` 個字元的行；`getline` 沒有這個問題。
- 不要寫 `while (!feof(f))` 或 `while (!file.eof())`，把「讀」本身放進迴圈條件。
- `getline` 不會幫你去掉 Windows 的 `\r`；不得不用 `FILE*` 時用 `unique_ptr` 加 `fclose` 包起來。俗話：門開了要記得關，最好找個會自己關門的人。

- **See also**：[Mistake 77](../ch10/m077-failing-to-use-the-raii-pattern.md)（RAII）、[Mistake 36](../ch06/m036-input-and-output-using-scanf-and-printf.md)（`scanf`／`printf` 換成串流）。
- **所以呢**：下一篇 [Mistake 30](m030-using-integers-for-boolean-values.md)：用整數當布林值。
