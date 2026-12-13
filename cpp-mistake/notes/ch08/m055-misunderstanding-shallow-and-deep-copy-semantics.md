# Mistake 55：誤解淺拷貝與深拷貝語意（Misunderstanding shallow and deep copy semantics）

> 原書：Ch8 §8.6（Part 3 Classic (premodern) C++ ／ 第 8 章 Maintaining the class invariant）｜分類：正確性（correctness）｜最低標準：C++98（移動語意與智慧指標改寫需 C++11）

當類別持有動態配置的記憶體指標，或像 socket、印表機控制代碼這類「只能由單一物件擁有」的獨佔資源時，若直接依賴編譯器預設的成員逐一複製（淺拷貝），來源與目標物件就會暗中共用同一份底層資源。這不僅會造成修改一個物件卻意外汙染另一個（指標別名），更會在解構時觸發雙重釋放（double free）等未定義行為，或讓獨佔端點被重複操作而徹底破壞類別不變式（class invariant）。

---

## 1. 基本概念

- **淺拷貝（shallow copy）**：逐一複製物件中每個成員的值。對基本數值型別來說這很自然，但若成員是**裸指標（raw pointer）**，只會複製指標儲存的記憶體位址，導致兩個物件指向同一塊 heap 記憶體；若成員是代表系統資源的**獨佔控制代碼（handle，如 `int socket`）**，則會讓兩個物件同時宣稱擁有同一個系統資源。
- **深拷貝（deep copy）**：針對動態配置的資源，在目標物件中重新配置一塊獨立記憶體，並把底層內容完整複製一份，使來源與目標物件的生命週期與狀態徹底獨立。
- **獨佔／唯一資源（exclusive / unique resource）**：從有限集合取得的資源（例如網路 socket、硬體裝置、檔案描述符、互斥鎖），同時間只能歸單一物件擁有。這類資源即使在型別上看起來只是普通的 `int`，也不能做淺拷貝；從來源移交給目標時，來源必須立刻喪失對該資源的存取權（設為明確的無效值）。
- **C++ 物件複製與資源擁有的五種策略**：

| 策略 | 做法 | 來源與目標的關係 | 適用資源類型 | 常見風險 |
| --- | --- | --- | --- | --- |
| 淺拷貝（shallow copy） | 編譯器預設逐成員複製 | 共用同一位址或同一 handle | 僅限純值型別、無所有權觀察指標 | 裸指標導致別名汙染與 double free；獨佔 handle 違背不變式 |
| 深拷貝（deep copy） | 目標重新配置空間並複製內容 | 完全獨立、各自釋放 | 可複製的動態資料（字串、緩衝區、訊息副本） | 複製成本較高；手寫裸指標易漏 self-assignment 或洩漏 |
| 所有權轉移（ownership transfer） | 轉移資源給目標，來源歸零為無效值 | 目標成為唯一擁有者，來源不再持有 | 獨佔資源（socket、file handle、`std::unique_ptr`） | 忘記清空來源會退化成共用；無效哨兵值不可與合法值衝突 |
| 共享所有權（shared ownership） | 透過參考計數共同管理（`std::shared_ptr`） | 合法共用，最後一個離開時才釋放 | 明確需要多方共享生命週期的 heap 物件 | 循環參考（cyclic reference）會導致記憶體洩漏 |
| 禁止複製（non-copyable） | 將 copy ctor 與 copy `operator=` 設為 `= delete` | 編譯期禁止複製，僅允許傳參考或移動 | 嚴格獨佔且不該被複製的系統資源類別 | 無法放進需要可複製元素的舊式操作（但可 `std::move`） |

> "Default copy constructors and copy assignment operators implement a member-by-member copy from source to target. If any member is a pointer, the source and target objects will point to the same memory, thus sharing it. While sharing may be the desired behavior, it often is not and causes significant problems." — Ch8 §8.6 Mistake 55

---

## 2. 錯誤長什麼樣（全景）

![淺拷貝（別名與資源衝突）vs 深拷貝（獨立複製）vs 所有權轉移（獨佔資源）](figs/m055-shallow-vs-deep.png)

- **辨識特徵（code smell）**：
  - 類別裡有裸指標（如 `T*`、`std::queue<Message*>`）或手寫的 `new` / `delete` 解構子，卻**沒自訂**（也沒 `= delete`）複製建構子與複製指定運算子（違反 Rule of Three，見 Mistake 47）。
  - 類別裡有代表獨佔資源的整數／控制代碼成員（如 `int socket;`、`int fd;`），但在 `operator=` 裡直接寫 `socket = o.socket;` 而沒有把來源設為無效值。
  - **編譯器警告**：對純粹的淺拷貝錯誤，編譯器通常**完全不會警告**（因為編譯器無從得知這個 `int` 或裸指標是否代表獨佔所有權）。只有在像原書 `Listing 8.11` 混用有號 `int` 與無號 `size_t` 時，`-Wall -Wextra` 才會發出 `-Wsign-compare` 警告。
  - **Sanitizer 訊息**：動態指標淺拷貝在開啟 `-fsanitize=address,undefined` 後，於物件離開作用域二次解構時會立即觸發 `ERROR: AddressSanitizer: heap-use-after-free`（呼叫二次解構子讀寫已釋放記憶體）或 `attempting double-free`；若改用裸指標佇列卻忘了 `delete`，LeakSanitizer 會報出 `Direct leak`。
- **出事層級**：**執行期（runtime）**（記憶體損毀、崩潰、靜默資料汙染、或獨佔端點重複操作／失效）。

### 2.1 相關語言規則地圖

```text
C++98  預設複製建構子／複製指定運算子      ---- 編譯器執行逐成員複製（淺拷貝），不理解指標或 handle 所有權
C++98  Rule of Three（解構＋複製建構＋複製指定）---- 手動管理資源時三者必須成套處理（Mistake 47）
C++11  Move Semantics（T&& / std::move）    ---- 獨佔資源轉移應以移動語意明確表達，而非偷改非 const copy 來源
C++11  std::unique_ptr / nullptr / = delete ---- RAII 自動管理動態資源，並在編譯期防堵誤用淺拷貝
```

---

## 3. 判斷與修正流程

入口：在 code review 看到一個類別含有指標成員、動態資源容器，或代表外部獨佔資源（socket、FD、裝置編號）的值型別成員。

```text
檢查該類別是否允許被複製（copy）或指定（assign）？
    成員全是普通值型別（不含所有權指標或獨佔資源）->
        沿用編譯器預設淺拷貝（Rule of Zero）即可                              ## 4.5
    成員含動態配置資源（裸指標 / new）->
        能不能改用 std::string / std::vector / std::unique_ptr？
            能 -> 優先用標準庫 RAII 容器或智慧指標取代裸指標（零洩漏）         ## 4.4 / 4.5
            不能 -> 必須自訂深拷貝（分配新記憶體、複製內容、處理自身指定）     ## 4.1 / 4.2 / 4.3
    成員含獨佔／唯一資源（如 socket、檔案控制代碼、硬體端點）->
        複製後兩物件可以共用嗎？
            絕對不行 -> 轉移所有權後，來源必須重設為明確的無效值（如 0 或 -1） ## 4.2 / 4.3
                並確認該無效值不會與合法值衝突，且不破壞類別不變式             ## 4.3 / 4.5
                C++11+：用 move assignment (T&&) 取代非 const copy operator=  ## 4.4 / 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：處理了動態訊息，卻把獨佔 `socket` 直接淺拷貝（Listing 8.11）

> "Nondynamically allocated resources might appear to be “just another” value. By default, these values are copied without reservation; however, unique resources must be carefully managed. When a unique resource is copied from one instance to another, it can no longer exist or be used by the source—the resource is transferred to the target." — Ch8 §8.6 Mistake 55 / Problem

動態指標的淺拷貝問題（兩個物件指向同一塊 heap 記憶體，導致別名與雙重釋放）較常被注意到；但原書 `Listing 8.11` 刻意點出一個更容易被忽略的盲點——**非動態配置的獨佔資源**。假設 `Channel` 管理一個訊息佇列與一個通訊端點 `int socket`，開發者想在端點異常時把 `one` 的訊息轉移到 `two`，卻直接在 `operator=` 中淺拷貝了 `socket`：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 8.11，補上標頭檔以便編譯）
#include <iostream>
#include <queue>
#include <string>

int createSocket() {
    // 僅作範例用途，模擬每次建立唯一的 socket 編號
    static int sock_num = 0;
    return ++sock_num;
}

class Message {
private:
    std::string payload;
public:
    Message(const std::string& msg) : payload(msg) {}
    const std::string& getMessage() const { return payload; }
};

class Channel {
private:
    std::queue<Message*> messages;
    int socket;
public:
    Channel(int sock) : socket(sock) {}
    void setMessage(std::string msg) { messages.push(new Message(msg)); }
    int getSocket() const { return socket; }
    std::string getMessage() {
        std::string msg = messages.front()->getMessage();
        messages.pop();
        return msg;
    }
    Channel& operator=(Channel& o) {
        for (int i = 0; i < messages.size(); ++i)
            messages.pop();
        for (int i = 0; i < o.messages.size(); ++i) {
            messages.push(o.messages.front());
            o.messages.pop();
        }
        // ⚠ 關鍵錯誤：獨佔資源 socket 被直接淺拷貝，one 與 two 共用同一個端點！
        socket = o.socket;
        return *this;
    }
};

int main() {
    Channel one(createSocket());
    Channel two(createSocket());
    two = one;
    std::cout << one.getSocket() << ' ' << two.getSocket() << '\n'; // 印出：1 1
}
```

程式印出 `1 1`，意味著 `one` 與 `two` 現在同時持有編號為 `1` 的同一個通訊端點，完全違背「每個通道對應不同獨佔端點」的類別不變式。

### 4.2 Analysis：為什麼「看起來只是 `int`」也會出大事

> "The socket resource is copied as is, leaving two objects sharing (neither owning) the resource. Since the socket is not a pointer, it is easy to overlook this fact and assume a straight copy is sufficient." — Ch8 §8.6 Mistake 55 / Analysis

> "Exclusive resources require an understanding of their copy behavior. The fact that the resource is exclusive means only one object at a time should own it. Transferring the resource from one object to another means the source must lose any reference to the resource." — Ch8 §8.6 Mistake 55 / Analysis

從本質上看，淺拷貝出問題的根源不是「型別是不是指標」，而是「**成員是否承載了獨佔所有權**」：
1. **對動態指標而言**：淺拷貝造成兩物件共享同一塊 heap 記憶體。改動其中一方會直接改壞另一方的資料（別名汙染），且解構時雙方各 `delete` 一次，立刻釀成 double free／heap-use-after-free（UB）。
2. **對獨佔值型別資源而言（如 `int socket`）**：雖然沒有指標語法，它仍是指向單一外部資源的識別碼。如果直接執行 `socket = o.socket;`：
   - 來源物件 `one` 仍保留原 `socket` 編號，後續任何誤操作（送資料、關閉連線）都會干擾甚至破壞目標物件 `two`。
   - 若此次轉移本來就是因為來源端點故障才要切換通道，直接拷貝原 `socket` 更會讓 `two` 繼承壞掉的端點，原本要解決的問題完全沒解掉。

### 4.3 Solution：深拷貝動態內容，並清空來源的獨佔資源（Listing 8.12）

> "The most straightforward approach is to ensure the exclusive resource variable is set to an invalid or default value, depending on the class invariant for the data member. A pointer should be nulled out (the specific method depends on your C++ version), and value type variables should have a clear and detectable zero value, meaning no resource is allocated." — Ch8 §8.6 Mistake 55 / Solution

原書 `Listing 8.12` 的修正重點有兩個：
1. **動態訊息不共享指標**：依來源訊息內容為目標建立獨立的 `Message` 實體（深拷貝）。
2. **獨佔端點不共享且清空來源**：替目標重新取得新的獨佔端點 `createSocket()`，同時將來源物件的 `o.socket` 設為代表「無有效資源」的哨兵值 `0`，防止來源再次誤用：

```cpp
// 原書 Listing 8.12 的核心修正（細節與記憶體洩漏勘誤請見 §4.5）
Channel& operator=(Channel& o) {
    for (int i = 0; i < o.messages.size(); ++i) {
        // 依內容建立新的 Message 實體，避免兩佇列共享同一指標
        messages.push(new Message(o.messages.front()->getMessage()));
        o.messages.pop();
    }
    socket = createSocket(); // 目標取得獨立的新端點
    o.socket = 0;            // 來源設為無效哨兵值，無法再被共用或誤用
    return *this;
}
```

執行 `two = one;` 後，輸出會變成 `0 3`：`one` 已明確標記為無有效端點（`0`），`two` 則獨佔全新端點（`3`），兩者不再衝突。

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行，涵蓋三個範例：
- [`notes/ch08/code/m055-shallow-alias.cpp`](code/m055-shallow-alias.cpp)（動態指標淺拷貝 → 別名汙染與 ASan 崩潰）
- [`notes/ch08/code/m055-channel-book.cpp`](code/m055-channel-book.cpp)（還原原書 `Listing 8.11` 並檢驗其所有問題）
- [`notes/ch08/code/m055-channel-fixed.cpp`](code/m055-channel-fixed.cpp)（深拷貝＋現代 C++ 移動語意完整修正版）

**1. 動態指標淺拷貝（ASan／UBSan）：同位址別名汙染，離開作用域立刻爆炸**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch08/code/m055-shallow-alias.cpp -o /tmp/m055-shallow && /tmp/m055-shallow
a 位址 = 0x503000000040, b 位址 = 0x503000000040
修改 b 後：a = Corrupted, b = Corrupted
~MessageBox() delete 0x503000000040
~MessageBox() delete 0x503000000040
=================================================================
==35370==ERROR: AddressSanitizer: heap-use-after-free on address 0x503000000040 at pc 0x560f403af49d bp 0x7ffe28b1b220 sp 0x7ffe28b1b210
READ of size 8 at 0x503000000040 thread T0
    #0 0x560f403af49c in std::__cxx11::basic_string<...>::_M_data() const /usr/include/c++/11/bits/basic_string.h:195
    ...
    #4 0x560f403ae3d0 in MessageBox::~MessageBox() notes/ch08/code/m055-shallow-alias.cpp:20
    #5 0x560f403adc74 in main notes/ch08/code/m055-shallow-alias.cpp:40
0x503000000040 is located 0 bytes inside of 32-byte region [0x503000000040,0x503000000060)
freed by thread T0 here:
    #0 0x7fcd8b2b724f in operator delete(void*, unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:172
    #1 0x560f403ae3dd in MessageBox::~MessageBox() notes/ch08/code/m055-shallow-alias.cpp:20
SUMMARY: AddressSanitizer: heap-use-after-free ...
```

可以看到 `a` 與 `b` 指向同一塊 `0x503000000040`；改了 `b` 就順手把 `a` 改成 `Corrupted`，最後 `~b()` 先釋放該物件，`~a()` 再次 `delete` 同位址時在 `~std::string()` 讀取已釋放記憶體，被 ASan 當場攔下。

**2. 原書 `Listing 8.11` 實測（ASan／LSan）：不只 `socket` 被共用，連迴圈與記憶體都藏了坑**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch08/code/m055-channel-book.cpp -o /tmp/m055-book-asan && /tmp/m055-book-asan
notes/ch08/code/m055-channel-book.cpp: In member function ‘Channel& Channel::operator=(Channel&)’:
notes/ch08/code/m055-channel-book.cpp:38:27: warning: comparison of integer expressions of different signedness: ‘int’ and ‘std::queue<Message*>::size_type’ {aka ‘long unsigned int’} [-Wsign-compare]
notes/ch08/code/m055-channel-book.cpp:41:27: warning: comparison of integer expressions of different signedness: ‘int’ and ‘std::queue<Message*>::size_type’ {aka ‘long unsigned int’} [-Wsign-compare]
one.socket = 1, two.socket = 1
one.pending = 2, two.pending = 2

=================================================================
==35382==ERROR: LeakSanitizer: detected memory leaks
...
SUMMARY: AddressSanitizer: 128 byte(s) leaked in 4 allocation(s).
```

除了原書想展示的 `one.socket = 1, two.socket = 1` 之外，實測還意外抓出兩個隱藏 bug：`one` 原本塞了 4 則訊息，轉移後竟然只搬了 2 則（`one.pending = 2, two.pending = 2`），且全部 4 個 `Message` 物件（128 bytes）都洩漏了！（詳見 §4.5 勘誤分析。）

**3. 現代 C++ 完整修正版（深拷貝 + `std::unique_ptr` + `std::move` + ASan／UBSan）：0 警告、0 洩漏**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch08/code/m055-channel-fixed.cpp -o /tmp/m055-fixed && /tmp/m055-fixed
=== 1. 深拷貝（獨立動態記憶體，互不干擾） ===
a 位址 != b 位址？ 是
a = Hello, b = Updated
=== 2. 獨佔資源轉移（std::move，清空來源端點，零洩漏） ===
one.socket = 0, two.socket = 3
one.pending = 0, two.pending = 4
two 依序取出：M1, M2, M3, M4
```

### 4.5 筆者補充：現代 C++ 移動語意、無效哨兵值與原書 Listing 勘誤

*(筆者補充)* 實務撰寫與閱讀原書本節時，有三個非常值得釐清的重點：

1. **用移動語意（C++11）取代會偷改來源的 `operator=(Channel& o)`**：
   - 原書也提到這個操作「本質上是移動（`"This is essentially a move operation"`）」。在 C++98 時代沒有右值參考，只能寫成吃非 `const` 左值參考的 `operator=(Channel& o)`（就像早年已被廢棄的 `std::auto_ptr`），結果呼叫端寫 `two = one;` 看起來像複製，背地裡卻把 `one` 掏空了，極易誤導讀者。
   - 在 C++11 之後，應該把所有權轉移明確寫成 `Channel& operator=(Channel&& o) noexcept`，並將 `Channel(const Channel&)` 與 `operator=(const Channel&)` 設為 `= delete`（或真正實作不改動來源的 `const` 深拷貝），搭配 `std::unique_ptr<Message>` 自動管理動態記憶體，就能同時消滅裸指標洩漏與誤用淺拷貝。
2. **挑「無效哨兵值」務必核對作業系統語意**：
   - 原書在範例中選用 `0` 代表無效 socket（因為模擬函式 `createSocket()` 從 `1` 開始遞增），並在 Recommendations 提醒：**若 `0` 本身是合法值，就必須改選別的無效值**。
   - 這在 Linux／POSIX 系統程式設計裡格外重要——檔案描述符（file descriptor）與 socket FD 的合法值從 `0` 開始（`0` 是 `stdin`），因此真實系統程式碼一律使用 **`-1`**（而非 `0`）作為無效 FD 哨兵值！
3. **原書 `Listing 8.11`／`8.12` 與 `Analysis` 勘誤註記**：
   - **缺標頭檔與漏大括號**：`Listing 8.11` 與 `Listing 8.12` 省略 `#include <iostream>`、`#include <queue>`、`#include <string>`；`Listing 8.12` 末尾的 `main()` 亦漏印結尾右大括號 `}`。
   - **邊 `pop()` 邊遞增 `i` 只會處理一半佇列**：兩段 listing 都寫了 `for (int i = 0; i < o.messages.size(); ++i) { ... o.messages.pop(); }`。每次 `pop()` 都會讓 `size()` 減 1，同時 `i` 加 1，因此若有 4 筆訊息，迴圈只跑 2 次就結束（如 §4.4 實測所見 `one.pending = 2, two.pending = 2`），且會觸發 `-Wsign-compare`。正確寫法應為 `while (!o.messages.empty())`。
   - **`std::queue<Message*>::pop()` 不會 `delete` 指標所指物件**：原書 `Analysis` 誤稱 `pop()` 會呼叫元素的解構子導致指標變懸置（dangling pointer），但該佇列存放的元素型別是裸指標 `Message*`（內建型別解構是空操作），不會呼叫 `~Message()`；實際上 `Listing 8.11` 是在直接轉移裸指標，而 `Listing 8.12`、`getMessage()` 與整個 `Channel`（缺少解構子）都漏了 `delete`，造成所有 `new Message(...)` 記憶體洩漏（LSan 實測 4 筆全漏）。此外 `Listing 8.12` 亦未先清空目標原本的 `messages` 佇列，且兩版皆未檢查自我指定（`if (this == &o) return *this;`）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 淺拷貝（shallow copy） | 逐成員複製物件內容；若含指標或資源 handle，來源與目標會共享同一底層資源 |
| 深拷貝（deep copy） | 為目標配置獨立記憶體並複製底層資料內容，使來源與目標完全互不干擾 |
| 指標別名（pointer aliasing） | 兩個以上指標指向同一塊記憶體位址，透過任一指標修改都會影響另一方 |
| 雙重釋放（double free） | 對同一塊動態配置記憶體執行兩次 `delete`／`free`，屬於嚴重未定義行為（UB） |
| 獨佔／唯一資源（exclusive / unique resource） | 同一時間只能由單一物件擁有的資源（如 socket、檔案描述符、印表機鎖） |
| 無效哨兵值（invalid sentinel / zero value） | 用來標記「目前未持有資源」的特定值（指標為 `nullptr`，POSIX FD 常為 `-1`） |
| 所有權轉移（ownership transfer） | 將資源擁有權從來源物件移交給目標物件，並清除來源的存取能力 |

---

## 6. 重點整理

**原書 Recommendations**
- 確實管理動態配置的資源（深拷貝或安全移交），避免在多個物件實例之間意外共享。
- 轉移獨佔／唯一資源時，必須將所有權從來源移到目標，並把來源的對應成員歸零為無效值；指標在現代 C++ 一律使用 `nullptr`（避免 C 慣例 `NULL` 的型別尺寸落差）。
- 確認指派給值型別成員的「無效零值」不會破壞類別不變式；如果 `0` 本身是合法值，必須另選其他不會衝突的值代表無效狀態。

**筆者實務補充**
- 在 C++11 以上，盡可能以 `std::unique_ptr` 與標準容器取代裸指標 `new`/`delete`（Rule of Zero），並用移動指定運算子 `operator=(T&&)` 取代會偷改來源的非 `const` 複製指定運算子。
- 開發與 CI 測試階段務必開啟 `-Wall -Wextra -fsanitize=address,undefined`，把淺拷貝造成的 `heap-use-after-free`／`double-free` 與漏 `delete` 的記憶體洩漏一網打盡。

- **See also**：
  - [Mistake 54：Mistaking operator= and copy constructor semantics](m054-mistaking-operator-and-copy-constructor-semantics.md)（混淆初始化與指定的語意，及動態指標的複製處理）
  - [Mistake 1：Failing to use move semantics](../ch02/m001-failing-to-use-move-semantics.md)（以 C++11 移動語意正確表達資源轉移）
  - [Mistake 8：Not using unique_ptrs for exclusive ownership](../ch02/m008-not-using-uniqueptrs-for-exclusive-ownership.md)（用 `std::unique_ptr` 管理獨佔動態資源）
  - [Mistake 47：Failing to code the big 3](../ch07/m047-failing-to-code-the-big-3.md)（手動管理資源時為何必須成套實作 Big 3）
  - [Mistake 65：Forgetting to handle self-assignment](../ch09/m065-forgetting-to-handle-self-assignment.md)（自訂指定運算子時防止自身指定出錯）
- **所以呢**：搞懂單一類別內「該深拷貝還是轉移所有權」之後，當類別進入繼承階層時還會遇到另一個靜默地雷——下一篇 Mistake 56 要看的是：**衍生類別自己寫了 `operator=`，卻忘了呼叫基底類別的 `operator=`，物件會變成什麼樣子？**
