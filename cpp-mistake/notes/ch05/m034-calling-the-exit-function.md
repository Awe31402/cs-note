# Mistake 34：呼叫 exit 函式（Calling the exit function）

> 原書：Ch5 §5.9（Part 2 Transitional C++ ／ 第 5 章 C idioms）｜分類：正確性｜最低標準：C++98；`std::quick_exit` 要 C++11

C 程式遇到嚴重錯誤時常寫 `exit(-1)`。在 C++ 裡，`exit` 會跑全域和 `static` 物件的解構子，但**不會跑任何區域物件的解構子**。如果某個區域物件拿著資料庫連線、暫存檔、鎖檔，它就不會被還回去。原書的解法是丟例外，再在 `main` 外層 `catch (...) { throw; }`。實測這樣區域物件會清掉，但程式最後還是 `std::terminate` → abort，全域物件和 `atexit` 反而沒跑。最乾淨的做法是：丟例外，在 `main` 接住，`return` 一個錯誤碼。

---

## 1. 基本概念

> "The exit call forces the program to terminate immediately." — Ch5 §5.9 Mistake 34 / Analysis

| 結束方式 | 區域物件 | `static`／全域物件 | `atexit` | stdio flush |
| --- | --- | --- | --- | --- |
| `return` 離開 `main` | 跑 | 跑 | 跑 | 會 |
| `std::exit(n)` | **不跑** | 跑 | 跑 | 會 |
| 例外被接住後 `return` | 跑 | 跑 | 跑 | 會 |
| 例外沒人接 → `std::terminate` | 由實作決定（g++ 不跑） | 不跑 | 不跑 | 不一定 |
| `std::quick_exit(n)` | 不跑 | 不跑 | 只跑 `at_quick_exit` | 不保證 |
| `std::abort()` | 不跑 | 不跑 | 不跑 | 不保證 |

- **堆疊展開（stack unwinding）**：例外往外傳時，一層一層呼叫沿路區域物件的解構子。
- **作業系統會回收的**：記憶體、檔案描述元（fd）、socket。**不會回收的**：資料庫裡的交易狀態、暫存檔、鎖檔、遠端服務的工作階段、還沒寫完的檔案內容。

---

## 2. 錯誤長什麼樣（全景）

![六種結束方式各清掉什麼](figs/m034-exit-paths.png)

`exit` 跳過區域物件；原書 Listing 5.21 的 `catch (...) { throw; }` 清掉了區域物件，卻跳過全域物件和 `atexit`，最後還 abort。只有綠色那列「接住後 `return`」三樣都清乾淨。

**怎麼認出來**：
- 函式深處的 `exit(1)`、`exit(-1)`、`_exit`、`abort()`。
- 錯誤處理函式（`fatal()`、`die()`）裡面呼叫 `exit`。
- `main` 裡 `catch (...) { throw; }`，或完全沒有 `try`。
- 程式「有時候」留下暫存檔、鎖檔、沒關的資料庫連線。

### 2.1 相關語言規則地圖

```text
C／C++98  exit、abort、atexit；例外沒人接時是否展開堆疊由實作決定
C++11     std::quick_exit、std::at_quick_exit；std::exception_ptr、std::nested_exception
C++17     std::uncaught_exceptions
C++23     std::unreachable（不是結束程式，是告訴編譯器「不會到這裡」）
```

---

## 3. 判斷與修正流程

入口：程式遇到「不能再繼續」的錯誤

```text
不能繼續 ->
    在 main 以外的函式？
        丟例外（自訂型別，帶訊息）                           ## 4.3
        不要 exit                                            ## 4.4
    main 怎麼接？（重點關注）
        catch 具體的例外 + catch (const std::exception&) + 最後 catch (...)
        印訊息後 return 錯誤碼；不要 throw;                  ## 4.4
    真的要立刻停（資料已經壞了、繼續會更糟）？
        std::abort()：留 core dump 給除錯用
    有不能靠 OS 回收的資源（暫存檔、鎖、交易）？
        一定要用 RAII 物件管理，而且要保證它的解構子會跑
```

---

## 4. 詳細分析

### 4.1 Problem：發薪程式遇到離職員工就 `exit`（Listing 5.20）

> "The program must crash immediately during payroll processing if a terminated employee is discovered." — Ch5 §5.9 Mistake 34 / Problem

```cpp
// 原書 Listing 5.20（註解是筆者加的）
class Connection {
private:
    int conn;
public:
    Connection(const std::string& name) : conn(0) {
        conn = 1;  // assume: database connection resource is returned
    }
    ~Connection() {
        if (conn)
            conn = 0;  // assume: destroys database connection resource
        std::cerr << "Connection destroyed\n";
    }
};
struct Employee {
    bool isTerminated() { return true; }
    double computePay() { return 42.0; }
};
int main() {
    Connection c("payroll");
    Employee emp;
    if (emp.isTerminated())
        // c 的解構子不會跑
        exit(-1);
    std::cout << emp.computePay() << '\n';
    return 0;
}
```

### 4.2 Analysis：`exit` 不跑區域物件的解構子

> "Connection objects will not be cleaned up, since their destructors cannot run." — Ch5 §5.9 Mistake 34 / Analysis

> 📝 **筆者註記**：`exit` 並不是「什麼都不清」：全域物件、`static` 物件的解構子和 `atexit` 註冊的函式都會跑，`stdout` 也會 flush（4.4）。漏掉的只有**區域物件**，偏偏 RAII 物件大多是區域物件。另外 `exit(-1)` 在 Linux 上變成 exit code 255（只取低 8 位元）；要可攜，用 `EXIT_FAILURE`。

### 4.3 Solution：丟例外，外層接住（Listing 5.21）

> "First, do not use the exit call; instead, throw an exception. Second, wrap the outermost code in a general try/catch block whose exception action is to rethrow the exception." — Ch5 §5.9 Mistake 34 / Solution

```cpp
// 原書 Listing 5.21（節錄，Connection、Employee 同上；註解是筆者加的）
struct TerminatedEmployee {
    std::string message;
    TerminatedEmployee(const std::string& msg) : message(msg) {}
};
int main() {
    try {
        Connection c("payroll");
        Employee emp;
        if (emp.isTerminated())
            // 丟出去時 c 的解構子會跑
            throw TerminatedEmployee("Employee was terminated");
        std::cout << emp.computePay() << '\n';
    } catch (...) {
        // 再丟出去：沒人接 → std::terminate → abort
        throw;
    }
    return 0;
}
```

> 📝 **筆者註記**：
> - Listing 5.21 確實讓 `Connection` 的解構子跑了，因為例外先被 `catch (...)` 接住，堆疊已經展開到 `try` 外面。但接著的 `throw;` 沒有人接，程式呼叫 `std::terminate()` → `abort()`：印出 `terminate called after throwing an instance of 'TerminatedEmployee'`，exit code 134，還會產生 core dump。全域物件、`static` 物件和 `atexit` 都**不會**跑（4.4）。這跟原書自己說的「ensure that the exit is coded so that all destructors are called before exiting」不一致。
> - 如果拿掉 `try`／`catch`，讓例外直接飛出 `main`，g++ **連區域物件的解構子都不跑**（標準允許實作在找不到 handler 時不展開堆疊）。所以「外層一定要有 `try`」這點原書是對的。
> - 比較好的寫法是 `catch` 之後印訊息、`return 1;`（或 `EXIT_FAILURE`）。這樣三種清理都會發生，也不會留下 core dump。

### 4.4 實測

*(筆者補充)* `notes/ch05/code/m034-exit.cpp`：一個全域 `Noisy`、一個 `main` 裡的 `static Noisy`、一個 `atexit` 函式，`process()` 裡有一個區域 `Noisy("Connection（區域）")`。用 `-DMODE_…` 選結束方式，解構子都印到 `stderr`：

```text
$ g++ -std=c++20 -Wall -Wextra -DMODE_EXIT m034-exit.cpp -o x && ./x       # g++ 11.4，零警告
  ~main 裡的 static
  atexit 處理函式
  ~全域物件
exit=255                                  # 沒有 ~Connection

-DMODE_RETHROW（原書 Listing 5.21 的做法）
  ~Connection（區域）
terminate called after throwing an instance of 'TerminatedEmployee'
exit=134                                  # 沒有 static、atexit、全域

-DMODE_UNCAUGHT（throw，main 裡沒有 try）
terminate called after throwing an instance of 'TerminatedEmployee'
exit=134                                  # 什麼都沒清

-DMODE_RETURN（筆者建議：catch 後 return 1）
  ~Connection（區域）
  錯誤：Employee was terminated
  ~main 裡的 static
  atexit 處理函式
  ~全域物件
exit=1

-DMODE_QUICK（std::quick_exit(2)）
  at_quick_exit 處理函式
exit=2

-DMODE_ABORT（std::abort()）
exit=134
```

1. **stdout 的最後一行**：程式一開始 `std::cout << "stdout 還沒 flush 的一行"`（沒換行）。`UNCAUGHT` 和 `ABORT` 這行**不見了**；其他模式都有印出來。（`RETHROW`、`QUICK` 能印出來，是因為之前有東西寫到 `std::cerr`，而 `cerr` 每次寫入前都會先 flush `cout`。）
2. 注意 exit code：`exit(-1)` 是 255；abort 是 134（128 + SIGABRT 的 6）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| `std::exit` | 結束程式：跑 `atexit` 和全域／`static` 解構子，不跑區域解構子 |
| `std::terminate` | 例外沒人接（或其他致命情況）時呼叫，預設會 `abort` |
| `std::abort` | 立刻送 SIGABRT 結束，什麼都不清，通常留下 core dump |
| 堆疊展開（stack unwinding） | 例外往外傳時，依序呼叫沿路區域物件的解構子 |
| `atexit` | 註冊一個在正常結束（`return`／`exit`）時呼叫的函式 |
| exit code | 程式結束時交給作業系統的數字，Linux 只看低 8 位元 |

---

## 6. 重點整理

**原書 Recommendations**
- 避免呼叫 `exit`。
- 丟例外，在外層（籠統或具體地）接住再丟出去，讓解構子有機會跑。
- 能改多少就改多少；通常不會有機會大改整份程式碼。

**筆者實務補充**
- `exit` 會清全域和 `static`，就是不清區域物件；RAII 物件大多是區域的，所以會漏。
- 原書的 `catch (...) { throw; }` 最後還是 abort：全域物件、`atexit` 都不跑，還會留 core dump。改成接住後 `return EXIT_FAILURE;`。
- 例外完全飛出 `main` 時，g++ 不展開堆疊；`main` 一定要有最外層的 `try`。俗話：要走可以，先把桌子收乾淨。

- **See also**：[Mistake 74](../ch10/m074-not-throwing-exceptions-from-constructors.md)（動態資源）、[Mistake 75](../ch10/m075-throwing-exceptions-from-destructors.md)（沒清資源就結束的危險）、[Mistake 76](../ch10/m076-allowing-resource-leaks-when-using-exceptions.md)（其他資源洩漏）、[Mistake 77](../ch10/m077-failing-to-use-the-raii-pattern.md)（RAII）。
- **所以呢**：下一篇 [Mistake 35](m035-preferring-arrays-to-vectors.md)：第 5 章最後一篇，用陣列而不用 `vector`。
