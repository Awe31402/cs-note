# Mistake 92：在迴圈中錯誤使用 `continue` 關鍵字（Incorrectly using the continue keyword in loops）

> 原書：Ch12 §12.2（Part 3 Classic (premodern) C++ ／ 第 12 章 General coding）｜分類：正確性與有效性（correctness and effectiveness）｜最低標準：C++98

習慣了 `for` 迴圈之後，許多開發者會把同樣的肌肉記憶直接套用到 `while` 或 `do-while` 迴圈裡：在條件不符時呼叫 `continue`，卻忘了這兩種迴圈的更新語句（如 `--x`）寫在主體尾端。一旦執行 `continue`，控制流會直接略過更新區，讓迴圈控制變數永遠停在原地，瞬間釀成無窮迴圈。

---

## 1. 基本概念

- **迴圈的四個組成區塊**：原書指出，每一個迴圈在概念上都包含四個區段（部分可為空）：
  1. **初始化（initialization）**：設定迴圈控制變數與前置條件。
  2. **條件測試（continuation test）**：決定是否繼續進入下一輪迴圈主體。
  3. **主體（body）**：每輪要執行的核心工作。
  4. **更新（update）**：推進迴圈控制變數，使其逐步逼近終止條件。
- **三種迴圈與 `continue` 的跳轉差異**：關鍵不在語法長相，而在**更新區是否被語法本身納入 `continue` 的跳轉路徑**：

| 迴圈型態 | 四區語法位置 | 執行 `continue` 後的跳轉目標 | 更新區（如 `--x`）是否自動執行？ | 風險與建議 |
| --- | --- | --- | --- | --- |
| **`for` 迴圈** | `for (初始化; 條件; 更新) { 主體 }` | 直接跳至標頭的**更新區**，再測條件 | **會**（語言保證） | **最安全、原書首選**；變數作用域也受限於迴圈內 |
| **`while` 迴圈** | 初始化在外部；`while (條件) { 主體; 更新 }` | 直接跳回頂端 **`while (條件)`** | **不會**（若更新寫在 `continue` 後就會被跳過） | 極易寫成無窮迴圈；重複寫更新語句屬 code smell |
| **`do-while` 迴圈** | 初始化在外部；`do { 主體; 更新 } while (條件);` | 直接跳往底端 **`while (條件)`**（標準 `[stmt.cont]`） | **不會**（同樣跳過主體尾端的更新） | 與 `while` 相同容易漏更新；亦常誤解跳轉目標 |
| **範圍型 `for`（C++11）** | `for (auto& elem : range) { 主體 }` | 直接推進內部迭代器至下一個元素 | **會**（由編譯器自動產生迭代器遞增） | 走訪容器時最簡潔安全（見 Mistake 6） |

> "Every loop consists of four sections, some of which might be empty. Understanding these sections is necessary for designing a correct loop." — Ch12 §12.2 Mistake 92 / Problem

---

## 2. 錯誤長什麼樣（全景）

![continue 在 while、for 與 do-while 三種迴圈中的跳轉目標對照](figs/m092-continue-flow.png)

- **辨識特徵（code smell）**：
  - 在 `while` 或 `do-while` 迴圈主體中出現 `continue;`，而控制變數的遞增／遞減語句（如 `++i;`、`--x;`、`p = p->next;`）卻孤零零地放在迴圈最底端。
  - 在同一個 `while` 迴圈內為了修補 `continue`，把同一段更新邏輯複製貼上好幾份——只要日後有人再加一個早退分支卻漏抄更新，無窮迴圈立刻捲土重來。
  - **編譯器警告**：`g++ -Wall -Wextra` 對這類邏輯型無窮迴圈**完全不會發出任何警告**（語法完全合法）。
- **出事層級**：**執行期（runtime）**（CPU 滿載卡死、請求逾時或遭作業系統／watchdog 強制砍掉；若出現在少見的條件分支，甚至會在線上環境潛伏許久才爆發）。

### 2.1 相關語言規則地圖

```text
C++98  [stmt.cont]/1 continue 語句語意       ---- 控制流跳至最小外層迴圈主體尾端（本篇核心）
C++98  [stmt.for] for 迴圈等價展開           ---- 語法上將更新表達式放在主體尾端之後、條件判斷之前
C++11  range-based for                       ---- 自動推進迭代器，徹底消除手動更新遺漏問題
```

---

## 3. 判斷與修正流程

入口：在 code review 看到 `while` 或 `do-while` 迴圈內部出現 `continue;` 關鍵字。

```text
看到 while / do-while 迴圈內使用 continue; ->
    迴圈控制變數的更新動作（如 --x、++it、讀取下一筆）是否寫在 continue 之後？
        是 -> ⚠ 高度危險！continue 會跳過更新，造成無窮迴圈                 ## 4.1 / 4.2
            此迴圈能否改寫為 for 迴圈（或 C++11 range-based for）？
                能 -> 優先改寫為 for 迴圈，讓更新區集中於標頭並自動執行      ## 4.3 / 4.4
                不能（例如需由多個狀態決定步進）->
                    能否反轉 if 條件，徹底拿掉 continue 讓更新只寫一次？
                        能 -> 反轉條件（if (符合) { ... } --x;）             ## 4.4 / 4.5
                        不能 -> 務必在每一個 continue 前確實執行更新動作     ## 4.3
        否（更新動作在迴圈開頭、條件式內或 continue 之前已完成）->
            確認每個分支皆使迴圈朝終止條件推進，並檢視是否有重複更新的 code smell  ## 4.3 / 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：`while` 迴圈中的 `continue` 跳過 `--x`（Listing 12.3）

> "This code is an infinite loop and will execute until a frustrated user or the operating system stops it when it exhausts its time quota." — Ch12 §12.2 Mistake 92 / Problem

原書 `Listing 12.3` 想從 `10` 倒數到 `1`，印出所有能被 `3` 整除的數字。作者在 `while` 迴圈內用 `continue` 略過不被 `3` 整除的值，卻把 `--x;` 留在迴圈尾端：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 12.3，補上 #include <iostream>）
#include <iostream>

int main() {
    int x = 10;
    while (x > 0) {
        if (x % 3 != 0)
            continue; // ⚠ 直接跳回 while (x > 0)，完全跳過底下的 --x;
        std::cout << x << " is divisible by 3\n";
        --x;
    }
    return 0;
}
```

程式進入第一輪時 `x = 10`，`10 % 3 != 0` 為真，立刻執行 `continue` 回到 `while (x > 0)`——此時 `x` 還是 `10`，下一輪依然是 `10`，於是永遠卡死在第一輪。

### 4.2 Analysis：為什麼 `for` 可以、`while` 卻不行？

> "In a while or a do loop, the continue keyword causes control to flow to the top of the loop, either the continuation test or the do keyword. This slight variation is critical between these loops and the for loop." — Ch12 §12.2 Mistake 92 / Analysis

核心差異在於「更新區」是不是語法結構的一部分：
- 在 `for (init; cond; update) { body }` 中，`update` 是由編譯器認定的專屬區段。依 C++ 標準 `[stmt.for]` 與 `[stmt.cont]`，`continue` 跳到 `body` 結尾之後，**一定會先執行 `update`**，才回去評估 `cond`。
- 在 `while (cond) { body }` 中，語言本身完全不知道你把哪一行當成「更新區」——`--x;` 只是 `body` 裡的普通一行敘述。執行 `continue` 會立刻結束本輪 `body`、跳過剩餘所有敘述（包含 `--x;`），直接重新測試 `cond`。

*(註：原書此處順帶提到 `do-while` 的 `continue` 會跳回頂端 `do` 關鍵字，其實依 C++ 標準是跳往底端 `while (cond)`；詳見 §4.5 勘誤與 §4.4 實測驗證。)*

### 4.3 Solution：在 `continue` 前補齊更新，或直接改用 `for` 迴圈（Listing 12.4）

> "The for loop calls the update section immediately after the continue keyword executes. The while and do loops never call the update section when executing the continue keyword. This difference is critical for correctly understanding how to code these loops." — Ch12 §12.2 Mistake 92 / Solution

原書 `Listing 12.4` 首先展示了若維持 `while` 結構，就必須在 `continue` 之前補上 `--x;`：

```cpp
// 原書 Listing 12.4：在 continue 前補上更新區（可正確運作，但有重複更新的 code smell）
#include <iostream>

int main() {
    int x = 10;
    while (x > 0) {
        if (x % 3 != 0) {
            --x;      // 推進迴圈控制變數，避免無窮迴圈
            continue;
        }
        std::cout << x << " is divisible by 3\n";
        --x;          // 正常路徑尾端也要重複寫一次
    }
    return 0;
}
```

但原書在 Recommendations 也直言：**在 `while` 或 `do-while` 中被迫重複寫更新區本身就是一種 code smell**。只要改用 `for` 迴圈，不但 `continue` 會自動觸發 `--x`，更新邏輯只需維護一份，而且變數 `x` 的作用域也被妥善限制在迴圈內：

```cpp
// 推薦寫法：改用 for 迴圈，continue 會自動執行標頭中的 --x
for (int x = 10; x > 0; --x) {
    if (x % 3 != 0)
        continue;
    std::cout << x << " is divisible by 3\n";
}
```

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch12/code/m092-while-continue-bad.cpp`](code/m092-while-continue-bad.cpp) 與 [`notes/ch12/code/m092-loop-continue-fixed.cpp`](code/m092-loop-continue-fixed.cpp)）。

**1. 錯誤版（加入安全護欄避免卡死）：`x` 每一輪都卡在 `10`，編譯期 0 警告**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch12/code/m092-while-continue-bad.cpp -o /tmp/m092-bad && /tmp/m092-bad
[iter 1] x = 10 -> 執行 continue（跳過 --x，直接回到 while 條件！）
[iter 2] x = 10 -> 執行 continue（跳過 --x，直接回到 while 條件！）
[iter 3] x = 10 -> 執行 continue（跳過 --x，直接回到 while 條件！）
[iter 4] x = 10 -> 執行 continue（跳過 --x，直接回到 while 條件！）
[iter 5] x = 10 -> 執行 continue（跳過 --x，直接回到 while 條件！）
[iter 6] x = 10 -> 偵測到無窮迴圈（x 始終卡在 10），強制中止
```

**2. 修正版與 `do-while` 跳轉目標驗證：三種正確寫法皆輸出 `9、6、3`，並證實 `do-while` 的 `continue` 跳往底端 `while (cond)`**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch12/code/m092-loop-continue-fixed.cpp -o /tmp/m092-fixed && /tmp/m092-fixed
=== 1. 原書 Listing 12.4：while 中於 continue 前補上 --x ===
9 is divisible by 3
6 is divisible by 3
3 is divisible by 3

=== 2. 推薦寫法：改用 for 迴圈（continue 自動執行 --x）===
9 is divisible by 3
6 is divisible by 3
3 is divisible by 3

=== 3. 若堅持用 while：反轉條件避免 continue 與重複更新 ===
9 is divisible by 3
6 is divisible by 3
3 is divisible by 3

=== 4. 驗證 do-while 的 continue 跳往底端 while(cond) 而非頂端 do ===
do-while body run #1 -> continue
do-while exited cleanly after 1 run(s)
```

### 4.5 筆者補充：反轉條件消除重複更新與原書勘誤

*(筆者補充)* 以下兩點在實務寫迴圈與精確理解標準時非常有用：

1. **若必須用 `while`，反轉條件往往比「複製更新＋`continue`」更乾淨**：把 `if (x % 3 != 0) { --x; continue; }` 改寫成 `if (x % 3 == 0) { std::cout << ...; } --x;`（如 §4.4 第 3 段所示），不僅完全消除了 `continue`，也讓 `--x;` 維持單一真相來源（single point of update），日後擴充邏輯時不可能漏掉更新。
2. **原書技術勘誤與排版小註記**：
   - **`do-while` 的 `continue` 並非跳回頂端 `do` 關鍵字**：原書 `Analysis` 與 `Solution` 寫道在 `do` 迴圈中 `continue` 會把控制流帶回「top of the loop, either the continuation test or the do keyword」。依 C++ 標準 `[stmt.cont]/1`，`continue` 永遠是跳往最內層迴圈的**迴圈續行點（loop-continuation portion，即主體尾端）**；在 `do { ... } while (cond);` 中，該位置就是**底端的 `while (cond)` 條件判斷**，而非頂端的 `do`（若跳回 `do` 就會連終止條件都跳過）。上面 §4.4 第 4 段的 `do { ... continue; } while (false);` 實測跑完 1 輪即正常退出，正是最直接的證明。不過原書的核心警告依然成立：**寫在 `continue` 後面的 `--x;` 在 `do-while` 裡一樣會被跳過**。
   - `Listing 12.3` 與 `Listing 12.4` 省略 `#include <iostream>`；正文 `showing up..` 與 `continue keyword..` 各多印了一個句點。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| `continue` 關鍵字 | 提前結束本輪迴圈主體，將控制流轉移至最內層迴圈的續行點（`for` 的更新區、`while`/`do-while` 的條件判斷） |
| 迴圈控制變數（loop control variable） | 控制迴圈何時終止的關鍵變數（如本例的 `x`），每輪皆須朝終止條件推進 |
| 無窮迴圈（infinite loop） | 終止條件永遠無法達成而持續執行不停的迴圈 |
| 迴圈四區（four loop sections） | 構成迴圈的四個邏輯區段：初始化（initialization）、條件測試（continuation test）、主體（body）、更新（update） |

---

## 6. 重點整理

**原書 Recommendations**
- 在 `while` 與 `do-while` 迴圈中，執行 `continue` 之前務必先完成更新區的動作，確保控制變數持續逼近終止條件。
- 優先使用 `for` 迴圈，因為 `for` 的 `continue` 天生就會自動執行更新區；在 `while` 或 `do-while` 裡被迫重複撰寫更新區往往是設計欠佳的 code smell。

**筆者實務補充**
- 若因故必須使用 `while` 迴圈，可先檢視能否透過反轉 `if` 條件直接拿掉 `continue`，讓更新語句維持唯一一份；走訪容器則優先使用 C++11 的 range-based `for` 或標準演算法。

- **See also**：
  - [Mistake 6：Overusing index-based loops](../ch02/m006-overusing-index-based-loops.md)（用 range-based `for` 簡化走訪並避免手動更新索引）
  - [Mistake 43：Favoring indexes over iterators](../ch06/m043-favoring-indexes-over-iterators.md)（迭代器走訪與迴圈慣用語）
- **所以呢**：避開了迴圈控制流的無窮陷阱後，下一篇 Mistake 93 要檢視另一個在傳統 C++ 指標管理中潛伏最深的未定義行為——**`delete` 完動態物件卻忘了把指標置空，為什麼連 `if (ptr)` 檢查都救不了你？**
