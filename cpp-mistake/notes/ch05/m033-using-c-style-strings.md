# Mistake 33：使用 C 式字串（Using C-style strings）

> 原書：Ch5 §5.8（Part 2 Transitional C++ ／ 第 5 章 C idioms）｜分類：可讀性、有效性，有時影響效能｜最低標準：C++98（`std::string`）；`std::string_view` 要 C++17

C 式字串是一個字元陣列，最後放一個 `'\0'` 當結尾。它不知道自己多長，每次問 `strlen` 都要從頭數一遍；要複製或串接，得自己算大小、自己 `new`、自己記得多留 1 個位元組給 `'\0'`、自己 `delete[]`。原書的範例把這些坑都踩了一遍：迴圈條件裡呼叫 `strlen`、`new` 少配 1 個位元組、修正版又去 `delete[]` 一個字串字面值。`std::string` 自己記得長度、自己管記憶體，這些問題全都沒有。

---

## 1. 基本概念

> "C-style strings are character arrays whose final character is a zero value, a sentinel value representing the end of the string." — Ch5 §5.8 Mistake 33

| 要做的事 | C 字串 | `std::string` |
| --- | --- | --- |
| 長度 | `strlen(s)`，每次 O(n) | `s.size()`，O(1) |
| 複製 | `new char[strlen(s) + 1]` ＋ `strcpy` | `std::string t = s;` |
| 串接 | 自己算大小 ＋ `strcpy` ＋ `strcat` | `a + b` |
| 釋放 | 自己 `delete[]`（而且只能對 `new[]` 來的） | 解構子自動處理 |
| 數某個字元 | 自己寫迴圈 | `std::ranges::count(s, 'l')` |
| 只讀、不複製 | `const char*` | `std::string_view`（C++17） |

- **哨兵值（sentinel）**：用一個特殊值標記結尾，這裡就是 `'\0'`。
- 要交給 C 函式時，用 `s.c_str()` 拿到 `const char*`。

---

## 2. 錯誤長什麼樣（全景）

![strlen 在迴圈條件裡的代價](figs/m033-strlen-loop.png)

`for (i = 0; i < strlen(s); ++i)` 每一圈都重新數一次長度，所以是 O(n²)。在 `-O2` 下 g++ 會把 `strlen` 搬出迴圈，看起來沒事；但只要迴圈裡寫了任何可能改到 `s` 的記憶體，編譯器就不敢搬，`-O2` 也一樣慢。

**怎麼認出來**：
- `char buf[N]`、`char* p = new char[…]`、`strcpy`、`strcat`、`sprintf`。
- `new char[strlen(a) + strlen(b)]`：少了 `+ 1`。
- `for (…; i < strlen(s); …)`。
- 函式回傳 `char*`，呼叫端不知道要不要 `delete[]`、該用 `delete` 還是 `free`。

### 2.1 相關語言規則地圖

```text
C／C++98  char[]、strlen／strcpy／strcat；std::string（c_str、size、+）
C++11     std::string 保證連續儲存、data() 結尾有 '\0'；std::to_string、std::stoi；move
C++17     std::string_view；std::size
C++20     starts_with／ends_with；std::ranges::count
C++23     contains；std::print
```

---

## 3. 判斷與修正流程

入口：程式碼裡有 `char*`／`char[]` 字串

```text
C 字串 ->
    要擁有、要修改、要串接？-> std::string                       ## 4.3
    只讀、當參數傳進來？-> const std::string& 或 std::string_view
    一定要用 C 字串（C API）？
        配置大小一定是 strlen + 1（重點關注）                   ## 4.4
        只對 new[] 來的指標 delete[]，不要 delete 字串字面值     ## 4.4
        交給 C API 時用 s.c_str()／s.data()
    迴圈條件裡有 strlen？-> 先存成變數；或改用 string.size()    ## 4.4
    想找問題？-> -fsanitize=address 抓溢位和錯誤的 delete       ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：數字元、串接字串（Listing 5.17）

> "It appears performant, clocking in as an O(n) solution." — Ch5 §5.8 Mistake 33 / Problem

```cpp
// 原書 Listing 5.17（註解是筆者加的）
int freq(const char* s, char k) {
    int count = 0;
    // 每一圈都呼叫 strlen
    for (int i = 0; i < strlen(s); ++i)
        if (s[i] == k)
            ++count;
    return count;
}
char* concat(const char* lhs, const char* rhs) {
    // 少了 '\0' 的 1 個位元組
    char* buffer = new char[strlen(lhs) + strlen(rhs)];
    strcpy(buffer, lhs);
    strcat(buffer, rhs);
    return buffer;
}
int main() {
    const char* msg = "Hello, world";
    char letter = 'l';
    std::cout << letter << " occurs " << freq(msg, letter) << " times\n";
    const char* msg2 = ", come on in!";
    // 回傳的記憶體沒有 delete[]
    std::cout << concat(msg, msg2) << '\n';
}
```

### 4.2 Analysis：O(n²)、少配一個位元組、記憶體沒還（Listing 5.18）

> "The loop must calculate the string’s length each iteration through the loop; that is, each execution of strlen is itself linear O(n), and it is done n times, resulting in a quadratic solution." — Ch5 §5.8 Mistake 33 / Analysis

```cpp
// 原書 Listing 5.18（註解是筆者加的）
int freq(const char* s, char k) {
    int count = 0;
    // 長度只算一次
    int len = strlen(s);
    for (int i = 0; i < len; ++i)
        if (s[i] == k)
            ++count;
    return count;
}
char* concat(const char* lhs, const char* rhs) {
    // 留了 '\0' 的位置
    char* buffer = new char[strlen(lhs) +
        strlen(rhs) + 1];
    strcpy(buffer, lhs);
    strcat(buffer, rhs);
    return buffer;
}
int main() {
    const char* msg = "Hello, world";
    char letter = 'l';
    std::cout << letter << " occurs " << freq(msg, letter) << " times\n";
    const char* msg2 = ", come on in!";
    std::cout << concat(msg, msg2) << '\n';
    // 錯：msg 是字串字面值，不是 new[] 來的
    delete [] msg;
}
```

> 📝 **筆者註記**：
> - **Listing 5.18 的 `delete [] msg;` 是錯的**。`msg` 指向字串字面值 `"Hello, world"`，它不是 `new[]` 配置的，`delete[]` 它是未定義行為。本機 g++ 編譯時就警告 `-Wfree-nonheap-object`，執行時 `free(): invalid pointer`、abort（exit 134）（4.4）。原書想釋放的應該是 `concat` 回傳的那塊記憶體，正確寫法是先存起來：`char* joined = concat(msg, msg2); std::cout << joined << '\n'; delete[] joined;`。這也剛好證明了原書的論點：C 字串的記憶體很容易管錯。
> - Listing 5.17 的 `concat` 少配 1 個位元組，一般執行**看起來完全正常**（印出 `Hello, world, come on in!`）。只有 ASan 抓得到：`heap-buffer-overflow`、`WRITE of size 14`，發生在 `strcat`。
> - 原書說「most compilers will detect this situation and move the strlen function outside the loop」。實測 g++ `-O2` 確實會搬，但 `-O0` 不會；而且只要迴圈裡寫了一個可能指向 `s` 的指標，`-O2` 也不搬（4.4）。

### 4.3 Solution：用 `std::string`（Listing 5.19）

> "The string determines its length at construction time and stores the result in an instance variable, so the length query is done in O(1) time." — Ch5 §5.8 Mistake 33 / Solution

```cpp
// 原書 Listing 5.19（註解是筆者加的）
int freq(const std::string& s, char k) {
    int count = 0;
    // length() 是 O(1)：string 自己記得
    for (int i = 0; i < s.length(); ++i)
        if (s[i] == k)
            ++count;
    return count;
}
std::string concat(const std::string& lhs, const std::string& rhs) {
    // 大小、'\0'、釋放都由 string 處理
    return lhs + rhs;
}
int main() {
    std::string msg = "Hello, world";
    char letter = 'l';
    std::cout << letter << " occurs " << freq(msg, letter) << " times\n";
    std::string msg2 = ", come on in!";
    std::cout << concat(msg, msg2) << '\n';
}
```

> 📝 **筆者註記**：`int i < s.length()` 一樣有 `-Wsign-compare` 警告。整個 `freq` 可以寫成一行 `return std::ranges::count(s, k);`；參數用 `std::string_view` 的話，傳 `"Hello"` 這種字面值也不會先建一個 `std::string`。

### 4.4 實測

*(筆者補充)* `notes/ch05/code/m033-listing-5-17.cpp`、`m033-listing-5-18.cpp`（原書程式，只加 `#include`）：

```text
$ g++ -std=c++20 -Wall -Wextra m033-listing-5-17.cpp -o x && ./x       # g++ 11.4
warning: comparison of integer expressions of different signedness: ‘int’ and ‘size_t’ … [-Wsign-compare]
l occurs 3 times
Hello, world, come on in!                       # 少配 1 byte，但看起來正常
$ g++ -std=c++20 -g -fsanitize=address m033-listing-5-17.cpp -o x && ./x
ERROR: AddressSanitizer: heap-buffer-overflow on address …
WRITE of size 14 at … thread T0
SUMMARY: AddressSanitizer: heap-buffer-overflow … in __interceptor_strcat

$ g++ -std=c++20 -Wall -Wextra m033-listing-5-18.cpp -o x && ./x
warning: ‘void operator delete [](void*)’ called on a pointer to an unallocated object ‘"Hello, world"’ [-Wfree-nonheap-object]
l occurs 3 times
Hello, world, come on in!
free(): invalid pointer
Aborted (core dumped)                           # exit 134
```

（前兩行在終端機上會先印出來。輸出導到管線或檔案時，`std::cout` 還沒 flush 就 abort，這兩行會不見。）

`m033-strlen-bench.cpp`：10 萬個字元的字串，四種 `freq`（函式都是 `noinline`，避免整個被算掉）：

```text
$ g++ -std=c++20 -O0 m033-strlen-bench.cpp -o x && ./x 100000
strlen 在條件裡       = 10000  73.4515 ms
strlen 在條件裡＋寫入 = 10000  72.4669 ms
strlen 搬到迴圈外     = 10000  0.050088 ms
std::count(string)    = 10000  0.499165 ms
$ g++ -std=c++20 -O2 m033-strlen-bench.cpp -o x && ./x 100000
strlen 在條件裡       = 10000  0.024677 ms
strlen 在條件裡＋寫入 = 10000  75.2051 ms
strlen 搬到迴圈外     = 10000  0.023444 ms
std::count(string)    = 10000  0.022734 ms
```

1. **真的是 O(n²)**：字串加倍到 20 萬，`-O0` 的「strlen 在條件裡」從 73 ms 變成 289 ms，`-O2` 的「＋寫入」從 75 ms 變成 290 ms，都是約 4 倍。
2. **`-O2` 不一定救得了**：「＋寫入」版本只是在迴圈裡多了 `++*hits`（`int*`），編譯器就不能確定 `hits` 沒有指向 `s` 的記憶體，只好每圈重算 `strlen`。原書說「do not trust the compiler to figure this out for all possibilities」，這就是一個例子。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| C 式字串（C-style string） | 以 `'\0'` 結尾的 `char` 陣列 |
| 字串字面值（string literal） | 程式裡的 `"Hello"`，放在唯讀區，不能改、不能 `delete` |
| `std::string` | C++ 字串類別，自己記長度、管記憶體 |
| `std::string_view` | C++17，指向一段字元的「唯讀視窗」，不擁有、不複製 |
| 別名（aliasing） | 兩個指標可能指到同一塊記憶體；編譯器因此不敢做某些最佳化 |
| ASan（AddressSanitizer） | `-fsanitize=address`，執行時抓越界、use-after-free、錯誤的 free |

---

## 6. 重點整理

**原書 Recommendations**
- 只要是一串字元，就學著用 C++ 的 `std::string`；它高度最佳化，也好用。
- 能拿掉 C 字串就拿掉，換成 `std::string`。
- `std::string` 自動處理動態記憶體，離開範圍時解構子會被呼叫。

**筆者實務補充**
- 原書 Listing 5.18 的 `delete [] msg;` 會讓程式 abort；要釋放的是 `concat` 的回傳值。
- 少配 1 個位元組時程式「看起來正常」，只有 ASan 抓得到：寫 C 字串程式碼一定要跑一次 `-fsanitize=address`。
- `strlen` 在迴圈條件裡，`-O2` 有時會幫你搬出去、有時不會，不要賭；只讀的參數用 `std::string_view`。俗話：自己數長度的字串，遲早會數錯。

- **See also**：[Mistake 43](../ch06/m043-favoring-indexes-over-iterators.md)（用迭代器代替索引）、[Mistake 79](../ch10/m079-mixing-new-and-delete-forms.md)（`new`／`delete` 配對）、[Mistake 32](m032-converting-text-with-atoi.md)（C 字串轉數字）。
- **所以呢**：下一篇 [Mistake 34](m034-calling-the-exit-function.md)：呼叫 `exit` 結束程式，區域物件的解構子不會跑。
