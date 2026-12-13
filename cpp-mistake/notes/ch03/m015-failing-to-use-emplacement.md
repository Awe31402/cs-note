# Mistake 15：沒有用就地建構（Failing to use emplacement）

> 原書：Ch3 §3.6（Part 1 Modern C++ ／ 第 3 章 Better modern C++: General programming）｜分類：效能｜最低標準：C++11

`resources.push_back(Resource("resource 1"))` 先建一個暫時物件，再把它複製（或搬移）進 `vector` 的元素空間，然後丟掉暫時物件。`emplace_back("resource 1")` 只把建構子的參數交給 `vector`，讓它**直接在元素的位置建構**，少一次複製或搬移。不過有了搬移語意之後，差距沒有原書說的那麼大；而且 `emplace_back` 會呼叫 `explicit` 建構子，有時會偷偷做出你沒想要的東西。

---

## 1. 基本概念

> "Emplacement, on the other hand, lets the developer specify where an object is created." — Ch3 §3.6 Mistake 15 / Problem

| 呼叫 | 參數是 | 容器做的事 |
| --- | --- | --- |
| `v.push_back(obj)` | 已經存在的物件（左值） | 複製建構一份 |
| `v.push_back(T(args))` | 暫時物件（右值） | 搬移建構（沒有 move 時退回複製）＋解構暫時物件 |
| `v.emplace_back(args)` | **建構子的參數** | 在元素位置直接 `T(args)`，沒有暫時物件 |
| `v.emplace_back(obj)` | 已經存在的物件 | 一樣是複製，沒有比 `push_back` 好 |

其他容器也有對應的成員：`emplace`（`map`、`set`、在中間插入）、`emplace_front`（`deque`、`list`）、`try_emplace`（`map`，C++17）。

---

## 2. 錯誤長什麼樣（全景）

![push_back(Resource("r1")) 和 emplace_back("r1") 各做了幾件事](figs/m015-push-vs-emplace.png)

上半是 `push_back(Resource("r1"))`：建構暫時物件 → 搬移（或複製）到元素 → 解構暫時物件。下半是 `emplace_back("r1")`：參數直接轉交，在元素位置建構一次就好。

**怎麼認出來**：
- `v.push_back(T(…))`、`v.push_back(T{…})`：建了一個暫時物件只為了放進容器。
- `m.insert(std::make_pair(k, V(…)))`：同樣的模式，換成 `m.emplace(k, …)` 或 `m.try_emplace(k, …)`。

### 2.1 相關語言規則地圖

```text
C++11  emplace_back / emplace、完美轉送（perfect forwarding）、搬移語意   ---- 本篇主角
C++11  push_back(T&&)：右值版 push_back，暫時物件改用搬移               ---- Mistake 1
C++17  emplace_back 回傳新元素的參考；map::try_emplace
C++17  保證的複製省略（guaranteed copy elision）
```

---

## 3. 判斷與修正流程

入口：要把一個物件加進容器

```text
加一個元素 ->
    物件已經存在、之後還要用？
        是 -> push_back(obj)（複製），emplace 也一樣是複製              ## 4.4
        是，但之後不用了 -> push_back(std::move(obj))                   ## 4.4
    物件只是為了放進容器才建的？
        是 -> emplace_back(建構子參數)                                  ## 4.3
            參數會不會碰到 explicit 建構子？（重點關注）               ## 4.4
                例如 vector<vector<int>> 的 emplace_back(1000000)
                -> 這時用 push_back，讓編譯器幫你擋
    要加很多個、知道大概數量？
        是 -> 先 reserve，擴容時的搬移／複製往往比這一次省下的還多    ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：建一個、再複製一個（Listing 3.12）

> "Creating the object costs a constructor, and copying its contents into the container’s element costs another; if the copy assignment operator is used, it still costs about the equivalent of a constructor call." — Ch3 §3.6 Mistake 15 / Problem

```cpp
// 原書 Listing 3.12（節錄，註解是筆者加的）
class Resource {
private:
    std::string name;
    int instance;
    static int handle;
public:
    Resource(const std::string& n) : name(n), instance(++handle) {}
    int id() const { return instance; }
};
int Resource::handle = 0;
int main() {
    std::vector<Resource> resources;
    // 建一個暫時物件，再放進 vector
    resources.push_back(Resource("resource 1"));
    resources.push_back(Resource("resource 2"));
    // ⚠ int 跟 size_t 比較：-Wall 會警告 -Wsign-compare（Mistake 6 的題目）
    for (int i = 0; i < resources.size(); ++i)
        std::cout << resources[i].id() << '\n';
    return 0;
}
```

### 4.2 Analysis：兩步驟

> "To add the entity to the vector, the container is forced to do a copy or assignment to transfer the contents of the source object to the target container element." — Ch3 §3.6 Mistake 15 / Analysis

> 📝 **筆者註記**：這段描述的是 **C++03** 的情況。C++11 起 `push_back` 有右值版 `push_back(T&&)`，暫時物件會被**搬移**，不是複製；`Resource` 沒有自訂解構子或複製操作，編譯器會自動產生搬移建構子（Mistake 4）。`std::string` 的搬移只是交換幾個指標，比複製便宜得多。原書說「This approach is the only way」也只在 C++03 成立。

### 4.3 Solution：`emplace_back`（Listing 3.13）

> "Emplacement uses a single constructor to create the entity in the vector element’s location." — Ch3 §3.6 Mistake 15 / Solution

```cpp
// 原書 Listing 3.13（節錄，註解是筆者加的）
int main() {
    std::vector<Resource> resources;
    // 只傳建構子的參數，vector 在元素位置直接建構
    resources.emplace_back("resource 1");
    resources.emplace_back("resource 2");
    // ...
}
```

> 📝 **筆者註記**：原書說不可複製、不可指派的物件用 emplacement 時「the compiler will complain loudly」，所以「emplacement is only for some data types」。實際上 `vector` 擴容時需要元素**可搬移或可複製**（MoveInsertable），這個要求 `push_back` 和 `emplace_back` 一模一樣；只能搬移的型別（例如 `std::unique_ptr`）兩者都能用。`emplace_back` 並沒有比 `push_back` 更挑型別。

### 4.4 實測：到底省了多少

*(筆者補充)* 在 `Resource` 加上計數器，數每一次建構、複製、搬移：

```cpp
// notes/ch03/code/m015-emplace.cpp（節錄）
struct Resource {
    std::string name;
    static inline int ctor = 0, copy = 0, move = 0;
    Resource(const std::string& n) : name(n) { ++ctor; }
    Resource(const Resource& o) : name(o.name) { ++copy; }
    // -DNO_MOVE：拿掉搬移建構子，模擬 C++03 的類別
    Resource(Resource&& o) noexcept : name(std::move(o.name)) { ++move; }
};
```

```text
$ g++ -std=c++20 -Wall -Wextra m015-emplace.cpp -o x && ./x      # g++ 11.4
push_back(Resource(...)) ×2：建構 2、複製 0、搬移 2
emplace_back("...")     ×2：建構 2、複製 0、搬移 0
push_back(a) + emplace_back(a)：建構 1、複製 2、搬移 0
emplace_back ×5，沒有 reserve：建構 5、複製 0、搬移 7
vv.emplace_back(1000000) -> vv[0].size()=1000000

$ g++ -std=c++20 -DNO_MOVE m015-emplace.cpp -o x && ./x | head -4      # 沒有搬移建構子
push_back(Resource(...)) ×2：建構 2、複製 2、搬移 0
emplace_back("...")     ×2：建構 2、複製 0、搬移 0
push_back(a) + emplace_back(a)：建構 1、複製 2、搬移 0
emplace_back ×5，沒有 reserve：建構 5、複製 7、搬移 0
```

從實測看到四件事：

1. 有搬移時，`push_back(T(…))` 多的是**搬移**，不是複製。沒有搬移（`-DNO_MOVE`）時才是原書說的複製。
2. 傳一個**已經存在**的物件，`emplace_back(a)` 和 `push_back(a)` 一樣是複製，沒有好處。
3. **擴容**的代價更大：沒 `reserve` 時加 5 個元素，擴容搬了 7 次（容量 1→2→4→8）。知道數量就先 `reserve`。
4. **`explicit` 陷阱**：`emplace_back` 直接呼叫建構子，連 `explicit` 的也會用。`vv.emplace_back(1000000)` 默默建了一個有一百萬個 0 的 `vector`；`push_back(1000000)` 則會被編譯器擋下來：

```text
$ g++ -std=c++20 -DPUSH_EXPLICIT m015-emplace.cpp
error: no matching function for call to ‘std::vector<std::vector<int> >::push_back(int)’
```

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 就地建構（emplacement） | 在容器的元素位置直接呼叫建構子 |
| `emplace_back` | `vector`、`deque`、`list` 的就地建構成員函式 |
| 暫時物件（temporary） | `Resource("x")` 這種沒有名字、敘述結束就消失的物件 |
| 完美轉送（perfect forwarding） | 把參數原封不動（保留左值／右值）轉交給另一個函式，`emplace` 靠它實作 |
| `reserve` | 預先配置容量，避免之後擴容時搬移所有元素 |
| `explicit` 建構子 | 不允許隱含轉換的建構子，`push_back` 會擋、`emplace_back` 不會 |

---

## 6. 重點整理

**原書 Recommendations**
- 物件只為了放進容器、不會單獨使用時，考慮用就地建構。
- 容器裝指標（最好是智慧指標）有時比裝值更好。

**筆者實務補充**
- C++11 起 `push_back(T(…))` 是搬移，不是複製；`emplace_back` 省的是一次搬移（加一次解構）。物件已經存在時兩者一樣。
- 先 `reserve`：擴容搬移的次數常常比這裡省下的還多。
- `emplace_back` 會呼叫 `explicit` 建構子，型別安全比 `push_back` 差。俗話：在店裡直接組好，比在家組好再搬過去省事，但小心店員照你說的數字組了一百萬個。

- **See also**：[Mistake 1](../ch02/m001-failing-to-use-move-semantics.md)（搬移語意）、[Mistake 4](../ch02/m004-writing-simple-or-hiding-unwanted-supplied-class.md)（編譯器什麼時候自動產生搬移建構子）、[Mistake 42](../ch06/m042-adding-nonvalue-types-to-containers.md)（容器該裝值還是指標）。
- **所以呢**：`Resource` 只是一個名字加一個編號；這種小資料包要不要特地寫一個類別？下一篇 [Mistake 16](m016-failing-to-use-tuples.md) 說可以用 `std::tuple`。
