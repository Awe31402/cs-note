# Mistake 22：寫不可攜的檔案系統程式碼（Writing nonportable filesystem code）

> 原書：Ch4 §4.5（Part 1 Modern C++ ／ 第 4 章 Better modern C++: Additional topics）｜分類：可讀性、有效性｜最低標準：C++17

「檔案不存在就建立、寫一行字」這麼簡單的事，Windows 要用 `GetFileAttributesW`、`CreateFileW`，Linux 要用 `access`、`open`，兩邊的函式、常數、錯誤回報方式都不一樣，只好寫兩份或塞滿 `#ifdef`。C++17 的 `std::filesystem` 提供一套跨平台的路徑和檔案操作。不過原書的範例本身有一個它自己也提到的問題：「先檢查、再建立」中間有空檔（TOCTOU），在那個空檔別人寫的資料會被清掉。

---

## 1. 基本概念

> "Modern C++17 has provided a standard set of functions that apply to a filesystem on any conforming platform." — Ch4 §4.5 Mistake 22 / Solution

| 要做的事 | Windows API | POSIX（Linux） | `std::filesystem`（C++17） |
| --- | --- | --- | --- |
| 檔案在不在 | `GetFileAttributesW` | `access(F_OK)`、`stat` | `fs::exists(p)` |
| 組路徑 | 手動接 `\` | 手動接 `/` | `dir / "sub" / "a.txt"` |
| 建多層目錄 | 一層一層 `CreateDirectoryW` | 一層一層 `mkdir` | `fs::create_directories(p)` |
| 檔案大小 | `GetFileSizeEx` | `stat().st_size` | `fs::file_size(p)` |
| 走訪目錄 | `FindFirstFileW`… | `opendir`／`readdir` | `fs::directory_iterator`、`recursive_directory_iterator` |
| 錯誤回報 | `GetLastError()` | `errno` | 丟 `fs::filesystem_error`，或傳 `std::error_code&` |

- **`fs::path`**：路徑物件，知道平台的分隔符號和編碼；可以拆出 `filename()`、`stem()`、`extension()`、`parent_path()`。
- **`namespace fs = std::filesystem;`**：命名空間**別名**，之後寫 `fs::exists` 就好。
- 讀寫檔案內容還是用 `<fstream>`，`std::filesystem` 管的是路徑、目錄、屬性。

---

## 2. 錯誤長什麼樣（全景）

![TOCTOU：檢查和使用之間有空檔](figs/m022-toctou.png)

上半是原書 Listing 4.12 的流程：先 `fs::exists` 確認不存在，再用 `std::ofstream` 開檔。兩步之間如果別人建了同名檔案，`ofstream` 會把它**清空**（預設開檔模式是截斷）。下半是筆者補充的做法：讓「檢查」和「建立」成為同一個不可分割的動作（POSIX `O_CREAT | O_EXCL`，C++23 `std::ios::noreplace`），已存在就失敗，不碰原檔。

**怎麼認出來**：
- `#ifdef _WIN32` … `#else` … `#endif` 包著兩套檔案操作。
- 字串手動接路徑：`dir + "/" + name`、`dir + "\\" + name`。
- `#include <windows.h>`、`<unistd.h>`、`<dirent.h>` 只為了檔案操作。

### 2.1 相關語言規則地圖

```text
C／POSIX  fopen、open、stat、opendir；Windows API 另一套
C++98     <fstream>：讀寫內容，但沒有目錄、屬性操作
C++17     <filesystem>：path、exists、create_directories、directory_iterator…   ---- 本篇主角
C++20     fs::path 的 u8string 改回傳 std::u8string
C++23     std::ios_base::noreplace：只建新檔（已存在就失敗）
```

---

## 3. 判斷與修正流程

入口：程式要碰檔案或目錄

```text
碰檔案／目錄 ->
    用了平台 API 或 #ifdef？-> 換成 std::filesystem + <fstream>            ## 4.3
    手動接路徑字串？-> fs::path 和 operator/                               ## 4.4
    「不存在才建立」？（重點關注）                                         ## 4.4
        exists() 再 ofstream -> 有 TOCTOU，別人的資料可能被清掉
        -> 只建新檔：C++23 std::ios::noreplace；之前用 POSIX O_CREAT|O_EXCL
           （Windows：CreateFileW 的 CREATE_NEW）
    錯誤處理？
        預期會失敗的（檔案可能不在）-> 傳 std::error_code&，不丟例外      ## 4.4
        不該失敗的 -> 讓 fs::filesystem_error 丟出來
```

---

## 4. 詳細分析

### 4.1 Problem：兩個平台兩份程式（Listing 4.10、4.11）

> "While writing the functionality for either system is simple enough, writing it for both is complex." — Ch4 §4.5 Mistake 22 / Problem

```cpp
// 原書 Listing 4.11：Linux 版（節錄，註解是筆者加的）
#include <unistd.h>
#include <fcntl.h>
void createFileIfNotExists(const std::string& filename) {
    // check
    if (access(filename.c_str(), F_OK) == -1) {
        // use：沒有 O_EXCL，同樣有 TOCTOU
        int fd = open(filename.c_str(), O_CREAT | O_WRONLY, S_IRUSR
            | S_IWUSR | S_IRGRP |S_IROTH);
        if (fd != -1) {
            std::cout << "File created: " << filename << std::endl;
            const char* content = "Hello, world!\n";
            write(fd, content, strlen(content));
            close(fd);
        } else
            std::cerr << "Error creating file: " << filename << std::endl;
    } else
        std::cout << "File already exists: " << filename << std::endl;
}
```

Windows 版（Listing 4.10）改用 `GetFileAttributesW`、`CreateFileW`、`WriteFile`，連字串都要轉成 `std::wstring`。

> 📝 **筆者註記**：Listing 4.10 有兩個小問題（本機是 Linux，沒有實測）：`std::wstring(filename.begin(), filename.end())` 是逐 byte 轉換，非 ASCII 的檔名（例如中文）會壞掉；寫進檔案的是 `wchar_t` 的原始 bytes（UTF-16），跟 Linux 版寫出的 ASCII 內容**不一樣**。兩份「功能相同」的程式其實產生不同的檔案，正好說明分開維護的風險。另外 ❷ 的 `CREATE_NEW` 本身就是「已存在就失敗」，前面的 `GetFileAttributesW` 檢查是多餘的。

### 4.2 Analysis：`#ifdef` 或分檔，都是額外負擔

> "The main problem is that cross-platform code rarely exists for platform-specific operations, such as filesystem manipulation." — Ch4 §4.5 Mistake 22 / Analysis

### 4.3 Solution：`std::filesystem`（Listing 4.12）

> "This solution removes the need for conditional compilation using preprocessor directives or multiple source files to isolate the platform-specific code." — Ch4 §4.5 Mistake 22 / Solution

```cpp
// 原書 Listing 4.12（節錄，註解是筆者加的）
namespace fs = std::filesystem;
void createFileIfNotExists(const std::string& filename) {
    fs::path filePath = filename;
    // time of check
    if (fs::exists(filePath)) {
        std::cout << "File already exists: " << filePath << std::endl;
        return;
    }
    // time of use：預設模式會截斷已存在的檔案
    std::ofstream file(filePath);
    if (!file) {
        std::cerr << "Error creating file: " << filePath << std::endl;
        return;
    }
    // ⚠ 跟上面的 !file 重複：開檔失敗時 !file 已經成立
    if (!file.is_open()) {
        std::cerr << "File cannot be opened: " << filePath << std::endl;
        return;
    }
    std::cout << "File created: " << filePath << std::endl;
    file << "Hello, world!\n";
}
```

> "The problem is that another thread could have deleted, updated, or otherwise affected the file’s characteristics between the time of checking (TOC) and the time of use (TOU)." — Ch4 §4.5 Mistake 22 / Solution

> 📝 **筆者註記**：
> - 原書說這個範例「只適用單執行緒」。TOCTOU 不只是執行緒問題：**別的行程**（另一個程式、另一個使用者、攻擊者）也能在空檔裡動手，單執行緒程式一樣中招。這是經典的安全漏洞類型（CWE-367）。
> - 原書稱 `namespace fs = std::filesystem;` 為「directive」，它是命名空間**別名**（namespace alias）；`using namespace` 才是 directive（Mistake 12）。

### 4.4 實測

*(筆者補充)* `notes/ch04/code/m022-filesystem.cpp`，只在指定的實驗目錄裡建檔：

```text
$ g++ -std=c++20 -Wall -Wextra m022-filesystem.cpp -o x && ./x <dir>      # g++ 11.4
File created: "<dir>/m022-demo/example_file.txt"
File already exists: "<dir>/m022-demo/example_file.txt"
race.txt 現在的內容：Hello, world!（IMPORTANT DATA 不見了）
createNewFile: "new.txt" 建好了，寫了 14 bytes
createNewFile: "new.txt" → File exists
filename="report.tar.gz" stem="report.tar" extension=".gz" parent 是 sub？1
直接印 path 會加引號："report.tar.gz"；用 .string()：report.tar.gz
file_size(不存在, ec) → No such file or directory（回傳 -1）
file_size(不存在) 丟例外：filesystem error: cannot get file size: No such file or directory [<dir>/m022-demo/nope.txt]
  example_file.txt
  race.txt
  new.txt
  sub/
  sub/deeper/
```

1. **TOCTOU 模擬**：程式在「檢查不存在」和「`ofstream` 開檔」之間，自己插入一段「別人寫入 IMPORTANT DATA」，模擬另一個行程剛好在空檔動手。結果別人的資料被清空。真實的 race 很難穩定重現，所以這裡用依序執行來示範時間點。
2. **只建新檔**：`open(p, O_CREAT | O_EXCL | O_WRONLY, 0644)` 把檢查和建立合成一步，第二次呼叫得到 `EEXIST`（"File exists"）。C++23 可以寫 `std::ofstream(p, std::ios::noreplace)`；本機 libstdc++ 11 還沒有。
3. **印 `path` 會加引號**：`std::cout << path` 用的是 `std::quoted`，所以原書的輸出會是 `File created: "example_file.txt"`（帶引號）。不要引號就用 `.string()`。
4. **兩種錯誤處理**：不傳 `error_code` 就丟 `fs::filesystem_error`；傳了就不丟，回傳值是 `static_cast<uintmax_t>(-1)`，要看 `ec`。
5. **走訪順序**：`directory_iterator` 的順序由檔案系統決定，**不保證**排序；要排序自己收集起來再 `sort`。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| `std::filesystem` | C++17 的跨平台檔案系統函式庫，`<filesystem>` |
| `fs::path` | 路徑物件，處理分隔符號、編碼、拆解 |
| 命名空間別名（namespace alias） | `namespace fs = std::filesystem;` |
| TOCTOU | time of check to time of use：檢查和使用之間狀態被改變的競爭條件 |
| `O_EXCL` | POSIX `open` 旗標，配 `O_CREAT`：檔案已存在就失敗 |
| `std::ios::noreplace` | C++23 的開檔模式：只建新檔 |
| `std::error_code` | 不用例外回報錯誤的方式，`fs` 函式大多有這個多載 |
| 截斷（truncate） | 開檔時把原內容清空，`std::ofstream` 的預設行為 |

---

## 6. 重點整理

**原書 Recommendations**
- 檔案和目錄操作用新的 `std::filesystem`，現有程式碼能換就換。
- 存取檔案系統後記得檢查錯誤；程式碼變好寫了，錯誤還是會發生。

**筆者實務補充**
- `exists()` 再 `ofstream` 有 TOCTOU：空檔裡別人寫的檔案會被清空，不只是多執行緒的問題。只建新檔用 C++23 `std::ios::noreplace` 或 POSIX `O_CREAT | O_EXCL`。
- 路徑用 `fs::path` 和 `/` 組，不要手動接字串；印 `path` 會帶引號，要純字串用 `.string()`。
- 會失敗是正常情況的地方用 `std::error_code&` 多載，例外留給真正的意外。俗話：先看沒人再坐下，不如直接說「這位子我的」。

- **See also**：[Mistake 12](../ch03/m012-using-typedef.md)（`using namespace` 指示詞和命名空間別名的差別）、[Mistake 36](../ch06/m036-input-and-output-using-scanf-and-printf.md)（C 的輸入輸出）。原書本節沒有列 See also。
- **所以呢**：下一篇 [Mistake 23](m023-writing-excessive-standalone-functions.md) 談只用一次的小函式：寫成 lambda 放在用到的地方。
