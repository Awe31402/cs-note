# Mistake 37：過度使用 `std::endl`（Overusing endl）

> 原書：Ch6 §6.2（Part 2 Transitional C++ ／ 第 6 章 Better premodern C++）｜分類：效能（performance）｜最低標準：C++98

許多 C++ 教材習慣在每行 `std::cout` 結尾加上 `std::endl`，讓人誤以為它只是「換行」的同義詞。其實 `std::endl` 同時會**強制清空輸出緩衝區（flush）**，把原本可以整批送出的 I/O 拆成一行一次系統呼叫（system call）；遇到大量寫檔或重導輸出時，效能會直接掉數十倍。

---

## 1. 基本概念

- **I/O 緩衝（buffering）**：作業系統與 C++ 標準函式庫會先將零碎的輸出資料暫存在使用者空間（user space）的記憶體緩衝區（`streambuf`，libstdc++ 預設約 8 KiB），等累積滿整塊後再透過單一次 `write()` 系統呼叫送給核心，以大幅攤平進出核心的上下文切換（context switch）成本。
- **`std::endl` 的真實定義**：等價於 `os.put(os.widen('\n')); os.flush();`——也就是「輸出換行字元**再加上強制 flush**」。
- **`'\n'` 與 `std::flush` 分離**：單純換行只需要寫入字元 `'\n'`；只有在確實需要立刻把資料推到終端機、管線（pipe）或磁碟時（例如進度列、當機前的診斷日誌），才顯式使用 `std::flush` 或 `std::endl`。
- **`std::cerr` vs `std::clog` vs `std::cout`** *(筆者補充)*：

| 串流物件 | 預設輸出目標 | 緩衝行為 | 與 `std::cin` 綁定（tie） | 典型用途 |
| --- | --- | --- | --- | --- |
| `std::cout` | `stdout` | 全緩衝（接檔／pipe）或行緩衝（接終端機） | 有（讀 `cin` 前自動 flush `cout`） | 一般標準輸出 |
| `std::cerr` | `stderr` | 預設不緩衝（`unitbuf`，每次輸出即 flush） | 無（但寫 `cerr` 前會先 flush `cout`） | 緊急錯誤訊息、當機前診斷 |
| `std::clog` | `stderr` | 有緩衝（與 `cout` 類似） | 無 | 大量日誌輸出 |
| `std::ofstream` | 磁碟檔案 | 全緩衝（約 8 KiB） | 無 | 寫入大量文字／資料檔 |

> "The simple problem is that std::endl outputs the end-of-line character and flushes the output buffer. Fewer I/O operations equate to greater throughput." — Ch6 §6.2 Mistake 37 / Analysis

---

## 2. 錯誤長什麼樣（全景）

![Mistake 37：std::endl vs '\n' — 緩衝區與系統呼叫次數差異](figs/m037-buffer-flush.png)

- **辨識特徵（code smell）**：
  - 在緊密迴圈（`for` / `while`）裡對 `std::cout` 或 `std::ofstream` 每一行都接 `<< std::endl;`。
  - 在記錄大量日誌、匯出 CSV／報表時，每筆資料結尾都寫 `std::endl`，導致磁碟 I/O 與 CPU 系統時間（sys time）暴增。
  - 編譯器不會給任何警告，輸出內容也完全一致；唯有透過效能剖析或 `strace -e write -c` 觀察系統呼叫次數，才會發現 `write()` 被瘋狂呼叫十萬次。
- **出事層級**：**執行期效能（runtime performance）**（靜默拖慢 I/O 吞吐量，完全沒有編譯或執行期錯誤提示）。

### 2.1 相關語言規則地圖

```text
C++98  std::endl = '\n' + flush()          ---- 每行強制 flush，破壞緩衝區批處理（本篇核心）
C++98  '\n' + 最後一次 std::endl / flush   ---- 讓 streambuf 累積滿再批次寫出
C++98  std::cerr (std::unitbuf)            ---- 確實需要無緩衝輸出時改用 std::cerr
C++98  std::ios::sync_with_stdio(false)    ---- 解除與 C stdio 同步可進一步加速大量 cout（筆者補充）
```

---

## 3. 判斷與修正流程

入口：在 code review 看到程式碼使用 `<< std::endl`。

```text
看到 << std::endl ->
    這一行在迴圈內，或屬於連續大量輸出？
        是 -> 立刻改成 << '\n'（交給 streambuf 自動整批寫出）            ## 4.1 / 4.3
            全部輸出完畢後需要確保立刻落盤或顯示？
                是 -> 只在迴圈外的最後一行用 std::endl 或 std::flush     ## 4.3
                否 -> 串流物件解構（或 main 結束）時會自動 flush         ## 4.3
    這條訊息是緊急錯誤／崩潰前必須立刻看到的診斷資訊？
        是 -> 改寫到 std::cerr（預設不緩衝）＋ '\n'                      ## 4.3 / 4.5
    單純只需要換行？
        是 -> 一律用 '\n'，把「換行」與「flush」的意圖分開               ## 4.2 / 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：在迴圈中毫無節制地呼叫 `std::endl`（Listing 6.3）

> "The code in the following listing is straightforward; the loop iterates one thousand times, outputting the loop control variable’s value each time. Finally, the termination message is output—simple, right?" — Ch6 §6.2 Mistake 37 / Problem

⚠ 錯誤示範（節錄自原書 `Listing 6.3`，補上 `#include <iostream>`）：

```cpp
#include <iostream>

int main() {
    for (int i = 0; i < 1000; ++i)
        // ⚠ 每次迴圈只輸出幾個位元組，卻強迫立即 flush 整個緩衝區
        std::cout << i << std::endl;
    std::cout << "finished!" << std::endl;
    return 0;
}
```

程式執行結果完全正確，但這正是它容易被忽略的原因——1,000 行在互動式終端機上看不出差異，一旦放大到十萬行寫檔或伺服器高頻寫 log，效能雪崩就出現了。

### 4.2 Analysis：強制清空緩衝區抵銷了作業系統的批次最佳化

> "Using std::endl precludes this buffering optimization, since it flushes the buffer regardless of the amount of data it contains. On several systems, various optimizations offset this stark difference for terminal output but not file output, so consider a slightly more nuanced understanding of this analysis." — Ch6 §6.2 Mistake 37 / Analysis

關鍵差異在**緩衝策略**：
- 輸出到互動式終端機（TTY）時，C/C++ 串流通常是**行緩衝（line-buffered）**，本來遇到 `'\n'` 就會 flush，所以很多人自己在終端機試跑幾百行，覺得 `std::endl` 跟 `'\n'` 沒差。
- 一旦輸出重導到**檔案**或**管線（pipe）**，或是直接寫 `std::ofstream`，串流是**全緩衝（fully buffered）**——8 KiB 緩衝區能一次裝下約 1,400 行再發一次系統呼叫。此時每行寫 `std::endl`，就會強迫把 1 次系統呼叫拆成 1,400 次，白白耗費大量 kernel 切換成本。

### 4.3 Solution：迴圈內改用 `'\n'`，必要時才在最後 flush（Listing 6.4）

> "If you change std::endl to '\n', the buffering works as expected. Remember that in some cases, partially filled buffers should be flushed to complete an I/O operation." — Ch6 §6.2 Mistake 37 / Solution

修正極其單純：把迴圈裡的 `std::endl` 換成 `'\n'`，只在全部結束（或確實需要立即刷出）的那一行才用 `std::endl`（節錄自原書 `Listing 6.4`）：

```cpp
#include <iostream>

int main() {
    for (int i = 0; i < 1000; ++i)
        // 只寫入緩衝區，等緩衝區滿了再整批送給作業系統
        std::cout << i << '\n';
    // 全部寫完再 flush 一次（若隨後立即結束程式，ofstream/cout 解構也會自動 flush）
    std::cout << "finished!" << std::endl;
    return 0;
}
```

### 4.4 實測（本機編譯執行）

以下以本機 `g++ 11.4.0` 編譯執行 [`notes/ch06/code/m037-endl-benchmark.cpp`](code/m037-endl-benchmark.cpp)，比較寫入 100,000 行到 `/tmp/` 暫存檔的耗時（兩個輸出檔案內容與大小 `588,900 bytes` 完全相同）：

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch06/code/m037-endl-benchmark.cpp -o /tmp/m037-bench && /tmp/m037-bench
寫入行數：   100000 行（含結尾 finished!）
std::endl：  72.43 ms（檔案大小 588900 bytes）
'\n' 緩衝：  2.55 ms（檔案大小 588900 bytes）
速度倍數：   28.42x
```

僅把迴圈中的 `std::endl` 改成 `'\n'`，吞吐量立刻提升約 **28–29 倍**（`72.43 ms` → `2.55 ms`）；在 Linux 上以 `strace -e write,writev -c` 觀察，系統呼叫次數會從超過十萬次驟降到七十餘次（差距超過一千倍）。

### 4.5 筆者補充：何時根本不用手動 flush，何時真的該 flush

*(筆者補充)* 現代 C++（如 C++ Core Guidelines `SL.io.50`）甚至建議全面避免 `std::endl`：
1. **真的要 flush 時寫 `'\n' << std::flush`**：把「換行」和「清空緩衝區」兩個動作拆開，閱讀者一眼就能看出「這裡是刻意要 flush，不是順手打的換行」。
2. **讀取 `std::cin` 前不必手動 flush `std::cout`**：C++ 標準規定 `std::cin.tie()` 預設綁定 `&std::cout`，所以印出提示訊息後馬上 `std::cin >> x;` 時，系統會自動先 flush `std::cout`。
3. **檔案流離開作用域會自動 flush**：`std::ofstream` 解構時會自動清空緩衝區並關檔，除非需要在程式長時間執行中途即時讓其他程序看到寫入內容（如 `tail -f` 追蹤日誌），否則最後連 `std::endl` 都可以省。
4. **原書小註記**：`Listing 6.3` 與 `Listing 6.4` 省略了 `#include <iostream>`。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| `std::endl` | 串流操縱器（manipulator），等同於寫入 `'\n'` 後再呼叫 `flush()` |
| 緩衝區清空（buffer flush） | 將使用者空間緩衝區中尚未滿載的資料立刻強制寫入底層作業系統／裝置 |
| 全緩衝／行緩衝（fully / line buffered） | 前者滿塊才寫出（檔案／pipe），後者遇換行即寫出（互動式終端機） |
| 系統呼叫（system call） | 應用程式請求作業系統核心執行 I/O（如 `write`/`writev`）的介面，每次呼叫皆有進出核心開銷 |
| `std::cerr` | 預設不緩衝（`unitbuf`）的標準錯誤串流，適合輸出不應延遲的錯誤訊息 |

---

## 6. 重點整理

**原書 Recommendations**
- 在所有可行之處將 `std::endl` 改成 `'\n'`，避免不必要的緩衝區清空。
- 只有在確實需要立即把資料刷出緩衝區時才使用 `std::endl`。
- 連續輸出大量資料時，除最後一筆可用 `std::endl` 外，其餘一律使用 `'\n'`。
- 若資料本來就不應該被緩衝（例如錯誤診斷），考慮改用 `std::cerr`。

**筆者實務補充**
- 若真的需要清空緩衝區，明確寫 `<< '\n' << std::flush` 比 `std::endl` 更能傳達意圖；寫檔時少一個 `std::endl`，速度輕鬆快上數十倍。

- **See also**：
  - [Mistake 36：Input and output using scanf and printf](m036-input-and-output-using-scanf-and-printf.md)（C++ 串流取代 `scanf`/`printf` 的型別安全優勢）
- **所以呢**：善用 C++ 串流與緩衝後，下一個從 C 語言帶來的經典壞習慣出現在記憶體管理——下一篇 [Mistake 38](m038-dynamic-allocation-with-malloc-and-free.md) 要看為什麼在 C++ 裡繼續用 `malloc` 與 `free` 會直接跳過建構子與解構子。
