# Mistake 9：共享的資源沒有用 `shared_ptr`（Not using shared_ptrs for shared ownership）

> 原書：Ch2 §2.9（Part 1 Modern C++ ／ 第 2 章 Better modern C++: Classes and types）｜分類：正確性、有效性｜最低標準：C++11

雙向串列、圖這類資料結構，一個節點同時被好幾個指標指著。用 raw pointer 寫的話，「誰該 delete」要在每個刪除點、解構子裡自己想清楚，漏一個就洩漏、多一個就重複釋放。`std::shared_ptr` 用參考計數自動決定「最後一個主人離開時才釋放」，但它比 `unique_ptr` 貴，而且**互相指的時候會永遠釋放不掉**，要用 `weak_ptr` 打破。

---

## 1. 基本概念

> "The std::shared_ptr manages the resource by keeping track of the count of references held to the resource. The count increases for each copy or assignment and decreases for each shared pointer that goes out of scope. When the count reaches zero, the resource is deleted." — Ch2 §2.9 Mistake 9 / Solution

| 工具 | 算不算主人 | 本機大小 | 取值前要做什麼 | 用途 |
| --- | --- | --- | --- | --- |
| `T*` | 看不出來 | 8 bytes | 確定它還活著（沒辦法查） | 只觀察、不擁有 |
| `std::unique_ptr<T>` | 唯一的主人 | 8 bytes | — | 獨佔（Mistake 8） |
| `std::shared_ptr<T>` | 主人之一，計數 +1 | **16 bytes**（物件指標＋控制區塊指標） | — | 共享 |
| `std::weak_ptr<T>` | **不是**主人，不計數 | 16 bytes | `lock()` 換成 `shared_ptr`，失敗得到空的 | 打破循環、快取 |

> "A weak pointer works like a shared pointer, except it does not share ownership of the resource. This type of pointer must be converted to a std::shared_ptr before dereferencing." — Ch2 §2.9 Mistake 9 / Solution

---

## 2. 錯誤長什麼樣（全景）

![Listing 2.18：Deque 解構後，三個 Node 互相抓著](figs/m009-cycle.png)

這張圖是本篇最重要的發現 *(筆者實測，見 4.4)*：原書用來示範「正確做法」的 Listing 2.18，`prev` 和 `next` **都是** `shared_ptr`，相鄰兩個節點互相抓著對方。`Deque` 解構時只放掉了 `front`、`back`，但每個節點的計數還被鄰居撐著，**一個都不會被釋放**。

原書其實有提到循環參考的風險，但說的是「Listing 2.18 很容易被改成會出問題的雙向串列」——它本身就已經是了。

**怎麼認出來**：

| 特徵 | 例子 | 問題 |
| --- | --- | --- |
| 一個 `new` 出來的節點被好幾個 raw pointer 指著，刪除散在各處 | Listing 2.17 的 `pop_front`、`pop_back`、`~Deque` | 漏刪就洩漏 |
| 兩個方向都用 `shared_ptr` | `shared_ptr<Node> prev, next;` | 循環參考，永不釋放 |
| 父子互指都用 `shared_ptr` | `parent` 和 `children` 都是 `shared_ptr` | 同上 |
| 明明只有一個主人卻用 `shared_ptr` | 只因為「比較安全」 | 白付計數成本 |

### 2.1 相關語言規則地圖

```text
C++11  shared_ptr、weak_ptr、make_shared   ---- 本篇主角
C++11  shared_ptr 的計數是原子操作         ---- 多執行緒安全，但每次複製都有成本
C++17  shared_ptr<T[]>                      ---- 共享陣列
C++20  make_shared<T[]>、atomic<shared_ptr>
```

---

## 3. 判斷與修正流程

入口：一個動態配置的物件被好幾個地方指著

```text
同一個物件被好幾個指標指著 ->
    真的有好幾個「主人」嗎？（任何一個都可能是最後離開的）
        沒有，主人只有一個 -> unique_ptr，其他地方用 raw pointer 或參考觀察  ## Mistake 8
        有 -> shared_ptr，用 make_shared 建立                                ## 4.3
            這些 shared_ptr 之間會不會繞一圈指回自己？（重點關注）             ## 4.4
                會（雙向串列、父子互指、觀察者）-> 其中一個方向改 weak_ptr
                    用 weak_ptr 之前 -> lock()，檢查結果不是空的
    其實標準函式庫已經有了？-> std::deque、std::list，不要自己寫             ## 4.3
```

---

## 4. 詳細分析

### 4.1 Problem：raw pointer 寫的雙向佇列（Listing 2.17）

> "These dynamic resources are best managed using RAII, but knowing when and who should delete the resource is complicated when multiple references to an entity are necessary." — Ch2 §2.9 Mistake 9 / Problem

原書 Listing 2.17 用 raw pointer 實作一個 deque，節選刪除相關的部分（註解是筆者加的）：

```cpp
class Deque {
private:
    Node* front;
    Node* back;
public:
    // 一定要寫：把剩下的節點一個一個 delete
    ~Deque() {
        while (front != NULL) {
            Node* temp = front;
            front = front->next;
            delete temp;
        }
    }
    void pop_front() {
        if (front != NULL) {
            // 這時有兩個指標指著同一個節點：temp 和 front
            Node* temp = front;
            front = front->next;
            if (front != NULL)
                front->prev = NULL;
            else
                back = NULL;
            // 每個刪除點都要自己記得 delete
            delete temp;
        }
    }
    // pop_back、push_front、push_back 同理
};
```

原書說這段程式「works well enough」，筆者用 ASan 跑原書的 `main`（push 一個、pop 一個）也確實乾淨。問題不在現在錯，而在**每個刪除點都要寫對**，加上例外之後更難（見 Mistake 76）。

### 4.2 Analysis：同時要解兩個問題

> "The destructor and these individual deletion points are a cognitive burden because the developer must solve two problems. First, the deque must be designed and coded correctly. Second, resource management is mandated as support for the deque." — Ch2 §2.9 Mistake 9 / Analysis

寫 deque 的人應該專心在「節點怎麼接」，結果一半心力花在「什麼時候 delete」。把資源管理交給智慧指標，就只剩一個問題要解。

### 4.3 Solution：`shared_ptr` ＋ `make_shared`（Listing 2.18）

> "Bittersweet is the actual flavor. The std::unique_ptr is cheap and should be used for any resource that does not need sharing. The std::shared_ptr is not cheap and should be used only when sharing is required." — Ch2 §2.9 Mistake 9 / Solution

```cpp
// 原書 Listing 2.18（節錄，註解是筆者加的）
class Node {
public:
    Node(int value) : data(value) {}
    int data;
    // shared_ptr 預設就是 nullptr，不用自己初始化
    std::shared_ptr<Node> prev;
    std::shared_ptr<Node> next;
};
class Deque {
    std::shared_ptr<Node> front;
    std::shared_ptr<Node> back;
public:
    void push_back(int value) {
        // make_shared：物件和計數器一次配置
        std::shared_ptr<Node> newNode = std::make_shared<Node>(value);
        ...
    }
    void pop_front() {
        if (front != nullptr) {
            // 不用 delete：front 換人之後，舊節點計數歸零就自動釋放
            front = front->next;
            if (front != nullptr)
                front->prev = nullptr;
            else
                back = nullptr;
        }
    }
    // 沒有解構子
};
```

解構子和所有 `delete` 都不見了。`pop_front` 裡把 `front->prev` 設成 `nullptr` 剛好切斷了被移除節點的循環，所以**彈出**的節點會被釋放；問題出在**沒彈出、留在佇列裡**的節點（4.4）。

原書最後也提醒：標準函式庫已經有 `std::deque`，這段程式只是示範，實務上不要自己寫。

> 📝 **筆者註記（原書勘誤）**：Listing 2.18 的 `pop_front` 結尾多了一個排版殘留的 `#B`，原樣編譯會失敗；正文的 `std::weak_pointer` 應為 `std::weak_ptr`。

### 4.4 實測：Listing 2.18 一個節點都不會釋放

*(筆者補充)* 用一個 `alive` 計數器數還活著的節點，push 3 個，讓 `Deque` 離開範圍：

```cpp
// notes/ch02/code/m009-shared-deque.cpp（節錄）
namespace fixed {
struct Node {
    int data;
    // 往回指的方向改成 weak_ptr：不算主人，不增加計數
    std::weak_ptr<Node> prev;
    std::shared_ptr<Node> next;
};
// 要用 prev 時：先 lock() 換成 shared_ptr，失敗會得到空的
// if (auto p = back->prev.lock()) return p->data;
}
```

```text
$ g++ -std=c++20 -Wall -Wextra -g -fsanitize=address m009-shared-deque.cpp -o d
$ ASAN_OPTIONS=detect_leaks=0 ./d          # g++ 11.4；先關掉洩漏偵測，看程式自己的輸出
sizeof(Node*)=8 sizeof(unique_ptr)=8 sizeof(shared_ptr)=16 sizeof(weak_ptr)=16
[原書] front.use_count()=2，Deque 解構前 alive=3
[原書] Deque 解構後 alive=3  ← 應該是 0
[修正] front.use_count()=1，back->prev.lock()->data=2
[修正] Deque 解構後 alive=0

$ ./d                                      # 打開洩漏偵測
==37931==ERROR: LeakSanitizer: detected memory leaks
Indirect leak of 56 byte(s) in 1 object(s) allocated from:     （×3，每個是 make_shared 的節點＋控制區塊）
SUMMARY: AddressSanitizer: 168 byte(s) leaked in 3 allocation(s).
```

- `front.use_count()=2`：第一個節點除了 `front`，還被第二個節點的 `prev` 抓著。`front` 放手後計數只降到 1，永遠到不了 0。
- 修正版 `front.use_count()=1`：`weak_ptr` 不計數，`Deque` 一解構，節點從頭開始一個接一個釋放。

修正版還有一個陷阱：釋放是**遞迴**的（節點 1 的解構釋放 `next`，觸發節點 2 的解構……）。串列太長會把堆疊用完：

```text
$ g++ -std=c++20 -O2 m009-shared-deque.cpp -o d2      # 堆疊上限 8 MB（ulimit -s 8192）
$ ./d2 100000     → [修正] 100000 個節點解構完成
$ ./d2 1000000    → Segmentation fault (core dumped)，exit 139
```

很長的串列要在 `Deque` 的解構子裡用迴圈一個一個斷開 `next`，或者直接用 `std::deque`。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 共享所有權（shared ownership） | 好幾個主人共用一份資源，最後一個離開時才釋放 |
| 參考計數（reference count） | `shared_ptr` 記錄「目前有幾個主人」的數字，`use_count()` 可查 |
| 控制區塊（control block） | 存放參考計數等資訊的那塊記憶體 |
| `std::make_shared` | 一次配置物件＋控制區塊，比 `shared_ptr<T>(new T)` 少一次配置 |
| 循環參考（circular reference） | `shared_ptr` 繞一圈指回自己，計數永遠不會歸零 |
| `std::weak_ptr` | 觀察 `shared_ptr` 管理的物件但不計數；用 `lock()` 取得 |
| 間接洩漏（indirect leak） | LSan 用語：洩漏的記憶體只被其他洩漏的記憶體指著 |

---

## 6. 重點整理

**原書 Recommendations**
- 智慧指標讓你不用自己管動態資源，可以專心在要解的問題上。
- 動態資源需要好幾個參考時用 `shared_ptr`；循環參考要用 `weak_ptr` 打破。
- `weak_ptr` 要先轉成 `shared_ptr` 才能取值。
- 大部分情況優先用 `unique_ptr`。

**筆者實務補充**
- 原書的 Listing 2.18 本身就是循環參考：`Deque` 解構後 3 個節點全部洩漏。雙向結構一定是「一個方向 `shared_ptr`、另一個方向 `weak_ptr`」。
- `shared_ptr` 本機是 16 bytes（`unique_ptr` 的兩倍），計數用原子操作更新。俗話：大家一起養的貓，要有人記得最後一個走的關燈；互相等對方先走，燈就永遠亮著。

- **See also**：[Mistake 8](m008-not-using-uniqueptrs-for-exclusive-ownership.md)（`unique_ptr`）、[Mistake 78](../ch10/m078-using-raw-pointers-to-resources.md)（為什麼要用智慧指標）、[Mistake 76](../ch10/m076-allowing-resource-leaks-when-using-exceptions.md)（例外與資源洩漏）。
- **所以呢**：第 2 章講完了類別和型別的現代寫法；下一章 [Mistake 10](../ch03/m010-failing-to-use-if-with-initialization.md) 進入一般寫法，從 `if` 也能帶初始化開始。
