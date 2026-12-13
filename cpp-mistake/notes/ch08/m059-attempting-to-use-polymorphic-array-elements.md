# Mistake 59：試圖以多型方式傳遞與操作衍生類別陣列（Attempting to use polymorphic array elements）

> 原書：Ch8 §8.10（Part 3 Classic (premodern) C++ ／ 第 8 章 Maintaining the class invariant）｜分類：正確性（correctness）｜最低標準：C++98

在 C++ 裡，把衍生類別物件指標傳給接收基底類別指標的函式完全合法，但如果把「衍生類別物件的陣列」傳給接收「基底類別陣列（`const B a[]`）」的函式，編譯器不但不會報錯、連個警告都沒有，執行起來還可能完全不當機——卻因為指標算術（pointer arithmetic）的步幅（stride）按 `sizeof(B)` 而非 `sizeof(D)` 遞增，導致讀到錯位的欄位、漏掉後半段元素，甚至在 `delete[]` 時觸發嚴重的未定義行為（undefined behavior, UB）！

---

## 1. 基本概念

- **陣列退化（array decay）**：在 C 與 C++ 中，函式參數寫成 `const B a[]` 與寫成 `const B* a` 完全等價；傳入原生陣列或 `D*` 時，陣列會退化成指向首元素的指標，並且因為 `D*` 可隱式轉型成 `B*`（Liskov 替換原則，LSP），編譯器會毫無怨言地放行。
- **指標算術與步幅（pointer arithmetic & stride）**：存取 `a[i]` 等價於 `*(a + i)`，編譯器會將起始位址加上 `i * sizeof(靜態元素型別)`。這套計算只看指標的**靜態型別**（`B`），完全不知道記憶體裡實際排列的是體積更大的 `D` 物件。
- **值陣列（array of objects）與指標陣列（array of pointers）的本質差異**：原生陣列要求所有元素在連續記憶體中緊密排列且大小一致；因此值陣列天生**不支援**多型（polymorphism）。真正的多型容器必須存放「大小固定一致的基底指標或智慧指標」，讓每個指標各自指向堆（heap）上不同大小的衍生類別物件。
- **四種處理基底／衍生集合的寫法比較**：

| 寫法 | 編譯期能否攔截 `D[]` 當 `B[]` 傳？ | 記憶體步幅是否正確？ | 能否混放不同衍生類別（異質多型）？ | 適用情境 |
| --- | --- | --- | --- | --- |
| `void f(const B a[])`（本篇錯誤） | **不能**（`D*` 隱式轉 `B*`） | **錯誤**（`sizeof(B) ≠ sizeof(D)` → UB） | 不能 | 絕不可用於衍生類別陣列 |
| `template <typename T> void f(const T a[])` | 會各自具現化精確型別 `T` | 正確（永遠使用 `sizeof(T)`） | 不能（同質陣列） | 原書解法：對同質原生陣列寫泛用函式 |
| `std::array<T, N>` / `std::vector<T>`（C++11） | **能**（容器型別不具協變性，傳錯直接編譯失敗） | 正確 | 不能（同質容器） | 現代 C++ 同質集合首選 |
| `std::vector<std::unique_ptr<Base>>`（C++11） | **能**（需搭配 `virtual ~Base()`） | 正確（每個元素都是固定大小指標） | **可以**（真正執行期多型） | 需要同容器混放多種衍生類別時 |

> "C++ code accesses elements in the array by using pointer arithmetic. Assume an array of integers named arr with several elements; the third element is indexed by arr[2]. This notation is syntactic sugar, since the access is actually *(arr+2)." — Ch8 §8.10 Mistake 59 / Problem

---

## 2. 錯誤長什麼樣（全景）

![衍生類別陣列傳入基底參數的步幅錯位示意](figs/m059-array-stride.png)

- **辨識特徵（code smell）**：
  - 函式參數宣告為基底類別陣列或指標（`const B a[]`、`B* arr`），並且在函式內以索引 `a[i]` 走訪或執行 `delete[] a`，呼叫端卻傳入衍生類別陣列（`D* ds = new D[SIZE]` 或 `D ds[SIZE]`）。
  - **編譯器警告**：**完全沒有警告！** 即便開了 `g++ -Wall -Wextra`，因為 `D*` 到 `const B*` 是標準允許的隱式轉換，編譯器全程保持沉默。
  - **Sanitizer 訊息**：
    - 走訪讀取（`printArray(ds)`）：由於 `sizeof(B) < sizeof(D)`，索引 0..3 全都落在配置區塊的前半段內部，並未越界存取，因此連 ASan／UBSan 都**抓不到**讀取錯位！
    - 陣列釋放（`delete[] a`）：開啟 `-fsanitize=address,undefined` 時，AddressSanitizer（ASan）會立刻在 `operator delete[]` 攔下 `ERROR: AddressSanitizer: new-delete-type-mismatch`（配置 40 bytes 卻以 24 bytes 歸還）。
- **出事層級**：**執行期（runtime）**（靜默資料錯亂、物件未完整解構、堆積記憶體損毀與 UB）。

### 2.1 相關語言規則地圖

```text
C++98  [conv.ptr] D* → B* 隱式轉換 + 陣列退化         ---- 讓 D[] 能靜默傳入 const B a[] 的根源
C++98  [expr.add] 指標算術步幅 sizeof(T)               ---- 導致 a[i] 偏移錯位的直接原因（本篇核心）
C++98  [expr.delete]/3 以基底指標 delete[] 衍生陣列    ---- 即使有 virtual ~B() 仍是未定義行為（UB）
C++11  std::array<T, N> / std::vector<unique_ptr<B>>   ---- 編譯期杜絕陣列型別誤用，或實現真正多型容器
C++20  std::span<const T>                              ---- 取代 (T a[], size_t n) 傳遞連續陣列視圖（同樣不允許 D→B 轉換）
```

---

## 3. 判斷與修正流程

入口：在 code review 看到函式接收基底類別陣列／指標（`Base a[]` 或 `Base*`）並使用 `a[i]` 或 `delete[] a`。

```text
看到函式接收 Base a[] / Base* 並進行陣列索引或 delete[] ->
    呼叫端是否會傳入 Derived 陣列？
        會 -> ⚠ 致命錯誤：指標步幅 sizeof(Base) ≠ sizeof(Derived) 必觸發 UB     ## 4.1 / 4.2
            （注意：就算幫 Base 加上 virtual ~Base() 也完全無法修正！）         ## 4.2
            你的真實需求是哪一種？
                對不同類別的「同質陣列」共用同一份處理邏輯 ->
                    原生陣列：改寫成函式樣板 template <typename T>             ## 4.3
                    Modern C++：改用 std::array<T, N> 或 std::vector<T>        ## 4.3 / 4.4
                需要在「同一個容器」混放多種衍生類別（真正異質多型）->
                    改存指標容器（std::vector<std::unique_ptr<Base>>）         ## 4.3 / 4.4
                    並確保 Base 有 virtual ~Base()（Mistake 57）               ## 4.5
        不會（該類別不設計被繼承，或只處理單一物件而非陣列）->
            若只處理單一物件：參數語意改清楚（Base& 或 const Base&），勿寫 Base[]
            若處理陣列：改用 std::array / std::vector / std::span 保留長度與精確型別
```

---

## 4. 詳細分析

### 4.1 Problem：把衍生類別陣列傳給基底類別陣列函式（Listing 8.19）

> "It is a short step from thinking that if a pointer to an object works, a pointer to an array of objects should also work. However, in C++, this does not mean derived element arrays can be substituted for an array of base class elements and still work." — Ch8 §8.10 Mistake 59 / Problem

原書 `Listing 8.19` 設計了一個極簡的繼承範例：`B` 只有一個成員 `int n`（預設 `0`），`D` 繼承 `B` 並多加一個 `int m`（設為 `1`）。接著寫了兩個看似「通用」的函式 `printArray(const B a[])` 與 `deleteArray(const B a[])`，同時拿來處理 `B` 陣列與 `D` 陣列：

```cpp
// ⚠ 錯誤示範（節錄自原書 Listing 8.19，補上 #include <iostream> 以便編譯）
#include <iostream>

const int SIZE = 4;

class B {
private:
    int n;
public:
    B(int n = 0) : n(n) {}
    // ⚠ 刻意不加 virtual 以展示完整問題（即使加了 virtual 也救不了陣列步幅錯誤）
    ~B() { std::cout << "destroying B\n"; }
    int getN() const { return n; }
};

class D : public B {
    int m;
public:
    D() : B(0), m(1) {}
    ~D() { std::cout << "destroying D\n"; }
};

// ⚠ 以 sizeof(B) 為步幅索引，傳入 D* 時會錯位讀取
void printArray(const B a[]) {
    for (int i = 0; i < SIZE; ++i)
        std::cout << a[i].getN() << '\n';
}

// ⚠ 對衍生類別陣列透過基底指標執行 delete[] 直接屬於 UB
void deleteArray(const B a[]) {
    delete[] a;
}

int main() {
    B* bs = new B[SIZE];
    printArray(bs);
    deleteArray(bs);

    D* ds = new D[SIZE];
    printArray(ds);   // ⚠ 編譯無警告，卻印出 0, 1, 0, 1！
    deleteArray(ds);  // ⚠ 只呼叫了 4 次 ~B()，從未呼叫 ~D()，並歸還錯誤尺寸！
    return 0;
}
```

執行 `bs` 時結果完全正常（四個 `0`、四次 `destroying B`）；但執行 `ds` 時竟然交替印出 `0`、`1`、`0`、`1`，並且只印出四次 `destroying B`，一次 `destroying D` 都沒出現。

### 4.2 Analysis：步幅錯位——不是越界，而是「走太短」踩進物件內部

> "D elements are twice the size of a B element, so the indexing references them in an alternating pattern. Therefore, the pointer for index 1 is pointing at the D portion of the first element, not the B portion of the second element. If this sounds wrong, that’s because it is wrong." — Ch8 §8.10 Mistake 59 / Analysis

為什麼會交替印出 `0, 1, 0, 1`？看看記憶體排列就一目了然（假設 `sizeof(int) == 4`）：
- `sizeof(B) == 4` bytes；`sizeof(D) == 8` bytes（前 4 bytes 是 `B::n = 0`，後 4 bytes 是 `D::m = 1`）。
- 當 `printArray(const B a[])` 收到 `ds` 時，編譯器只知道 `a` 是 `const B*`，於是迴圈每次加 1 只往前移動 **4 bytes**：
  - `a[0]`（`+0B`）：剛好指到 `ds[0].n`，印出 `0`。
  - `a[1]`（`+4B`）：一腳踩進 `ds[0]` 的後半段 **`ds[0].m`**，當成 `B::n` 印出 `1`！
  - `a[2]`（`+8B`）：指到 `ds[1].n`，印出 `0`。
  - `a[3]`（`+12B`）：踩進 `ds[1].m`，印出 `1`。
  - `ds[2]` 與 `ds[3]` 從頭到尾根本沒被走訪過！

更關鍵的是 `delete[] a;`。原書特別指出：

> "In this case, a virtual destructor would not solve the problem because a pointer arithmetic problem ultimately causes it." — Ch8 §8.10 Mistake 59 / Analysis

就算你聽了 Mistake 57 的建議、把 `~B()` 加上 `virtual`，`delete[] a` **依然是未定義行為**！原因很簡單：`delete[]` 本身也要靠指標算術逐一跳到每個元素去呼叫解構子（甚至透過 `vptr` 查表），一旦步幅錯了，它就會把物件半路上的資料當成物件開頭與 `vptr`，輕則洩漏資源、重則當場踩壞堆積或觸發區段錯誤（segmentation fault）。

### 4.3 Solution：保留精確元素型別（函式樣板／`std::array`）或改存指標容器（Listing 8.20）

> "Duplicating these functions is a simple remedy. Using the generic programming technique of adding a function template is the ideal way to ensure this duplication. This technique is both readable and effective." — Ch8 §8.10 Mistake 59 / Solution

原書提出三條正途：
1. **函式樣板（function template，Listing 8.20）**：拒絕把衍生陣列轉型成基底陣列，改讓編譯器為 `B` 與 `D` 各自具現化一份型別精確的函式，確保步幅永遠是正確的 `sizeof(T)`。
2. **現代 C++ 容器（`std::array`／`std::vector`）**：原生陣列本來就容易退化成指標；改用 `std::array<D, SIZE>` 時，它**絕不會**隱式轉成 `std::array<B, SIZE>`，從編譯期就徹底封殺這類錯誤。
3. **真的需要多型集合時，改存「基底指標陣列／容器」**：例如 `std::vector<std::unique_ptr<Base>>`（或舊式 C++ 的 `Base* arr[]`），讓陣列內每個元素都是相同大小的指標，再搭配 `virtual` 解構子各自管理堆上的衍生類別物件。

以下為原書 `Listing 8.20` 的函式樣板修正：

```cpp
// 正確寫法（節錄自原書 Listing 8.20，補上 #include <iostream>）
template <typename T>
void printArray(const T a[]) {
    // T 為 B 時步幅 sizeof(B)=4；T 為 D 時步幅 sizeof(D)=8
    for (int i = 0; i < SIZE; ++i)
        std::cout << a[i].getN() << '\n';
}

template <typename T>
void deleteArray(const T a[]) {
    // 以正確的型別 T 執行 delete[]，完整呼叫 ~D() -> ~B() 並歸還完整區塊
    delete[] a;
}
```

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch08/code/m059-poly-array-bad.cpp`](code/m059-poly-array-bad.cpp) 與 [`notes/ch08/code/m059-poly-array-fixed.cpp`](code/m059-poly-array-fixed.cpp)）。

**1. 錯誤版（無 sanitizer）：0 編譯警告、不當機，卻靜默印出 `0, 1, 0, 1` 且跳過所有 `~D()`**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch08/code/m059-poly-array-bad.cpp -o /tmp/m059-bad && /tmp/m059-bad
sizeof(B) = 4, sizeof(D) = 8
0
0
0
0
destroying B
destroying B
destroying B
destroying B
0
1
0
1
destroying B
destroying B
destroying B
destroying B
```

**2. 錯誤版（開啟 ASan／UBSan）：`printArray(ds)` 仍靜默錯讀，直到 `delete[]` 才被 ASan 抓出 40B ≠ 24B！**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch08/code/m059-poly-array-bad.cpp -o /tmp/m059-bad-asan && /tmp/m059-bad-asan
sizeof(B) = 4, sizeof(D) = 8
0
0
0
0
destroying B
destroying B
destroying B
destroying B
0
1
0
1
destroying B
destroying B
destroying B
destroying B
=================================================================
==35066==ERROR: AddressSanitizer: new-delete-type-mismatch on 0x504000000010 in thread T0:
  object passed to delete has wrong type:
  size of the allocated type:   40 bytes;
  size of the deallocated type: 24 bytes.
    #0 0x7f0b990b73af in operator delete[](void*, unsigned long) ../../../../src/libsanitizer/asan/asan_new_delete.cpp:175
    #1 0x55c495e2579f in deleteArray(B const*) notes/ch08/code/m059-poly-array-bad.cpp:31
    #2 0x55c495e25cdc in main notes/ch08/code/m059-poly-array-bad.cpp:44
...
SUMMARY: AddressSanitizer: new-delete-type-mismatch ../../../../src/libsanitizer/asan/asan_new_delete.cpp:175 in operator delete[](void*, unsigned long)
==35066==ABORTING
```

這個數字非常有意思：為什麼是 `40 bytes` 對上 `24 bytes`？因為 `B` 與 `D` 都有非平凡（non-trivial）解構子，Itanium C++ ABI 在 `new T[4]` 時會在陣列開頭多配置一個 **8-byte array cookie** 來記錄元素個數 `4`；所以 `new D[4]` 實際配置 `8 + 4 * 8 = 40` bytes，而 `delete[] (const B*)a` 卻以 `8 + 4 * 4 = 24` bytes 呼叫 C++14 sized `operator delete[]`，直接被 ASan 當場抓包！

**3. 修正版（函式樣板 + `std::array` + `std::vector<std::unique_ptr<PolyBase>>` + ASan／UBSan）：0 警告、0 洩漏、完整解構**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g -fsanitize=address,undefined notes/ch08/code/m059-poly-array-fixed.cpp -o /tmp/m059-fixed && /tmp/m059-fixed
=== 1. 原書 Listing 8.20：函式樣板 ===
0
0
0
0
destroying B
destroying B
destroying B
destroying B
1
1
1
1
destroying D
destroying B
destroying D
destroying B
destroying D
destroying B
destroying D
destroying B
=== 2. Modern C++：std::array<D, SIZE> ===
1 1 1 1 
=== 3. 真正異質多型容器：std::vector<std::unique_ptr<PolyBase>> ===
7 35 
destroying D
destroying B
destroying D
destroying B
destroying D
destroying B
destroying D
destroying B
```

### 4.5 筆者補充：C++ 標準條文、C++ Core Guidelines 與原書勘誤

*(筆者補充)* 以下三點補充標準依據與原書細節勘誤：

1. **C++ 標準 `[expr.delete]/3` 與 C++ Core Guidelines T.82／I.13**：
   - 標準明確規定，對陣列執行 `delete[]` 時，操作數指標的**靜態型別必須與配置時的動態元素型別完全相同**（忽略 cv 修飾詞），否則即為未定義行為——與該類別有沒有 `virtual` 解構子完全無關！
   - C++ Core Guidelines I.13 更直白地要求：**不要把陣列當作單一指標傳遞**（*Do not pass an array as a single pointer*），應優先使用 `std::array`、`std::vector` 或 C++20 的 `std::span<const T>`。值得一提的是，`std::span<const B>` 同樣拒絕從 `D[4]` 隱式建構，在編譯期就擋下步幅錯位。
2. **為何這類 bug 連 Valgrind 都可能漏抓**：如原書提醒，因為 `new D[4]` 與 `delete[]` 兩邊的起始配置位址剛好都落在同一個區塊（`ds - 8`），傳統只檢查配置／釋放配對的工具（例如 Valgrind 針對單純 POD 成員的情況）往往會回報 `0 errors`；唯有搭配正確型別系統（不退化為基底指標）與 ASan sized deallocation 檢查，才能有效防範。
3. **原書小註記／勘誤**：
   - `Listing 8.19` 與 `Listing 8.20` 皆省略 `#include <iostream>`。
   - **Analysis 正文筆誤**：`Listing 8.19` 中 `D` 的建構子寫的是 `D() : B(0), m(1) {}`，因此 `a[0].getN()` 印出的是 **`0`**（原書自己的輸出也確實是 `0, 1, 0, 1`）；但 Analysis 第一段卻誤寫為 `"It finds the value of 1 and outputs it."`（推測是延用了 `Listing 8.20` 中 `D() : B(1), m(2) {}` 的舊稿數值）。
   - **Analysis 指標算術公式小誤**：文中寫了 `*(ptr+sizeof(B))` 來描述偏移 `sizeof(B)` 位元組；在 C++ 中若 `ptr` 型別已是 `const B*`，則 `*(ptr + 1)` 就已經前進 `sizeof(B)` 位元組，`ptr + sizeof(B)` 反而會前進 `sizeof(B) * sizeof(B)` 位元組。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 陣列退化（array decay） | 原生陣列作為函式參數傳遞時隱式轉成指向首元素指標、喪失長度資訊的語言特性 |
| 指標算術（pointer arithmetic） | 對指標加減整數 `i` 時，實際記憶體位址偏移量為 `i * sizeof(指向型別)` 的運算規則 |
| 步幅（stride） | 陣列或迭代過程中相鄰兩個元素開頭位址之間的位元組間距 |
| Liskov 替換原則（Liskov Substitution Principle, LSP） | 物件導向設計原則：衍生類別應能替換基底類別使用（適用於單一物件指標／參考，但**不**適用於 C++ 原生值陣列） |
| 陣列餅乾（array cookie） | C++ 執行期在 `new T[N]`（當 `T` 有非平凡解構子時）於陣列前方額外儲存元素個數 `N` 的中繼資料 |
| 函式樣板（function template） | 讓編譯器依呼叫端實際型別各自具現化獨立函式、保有精確 `sizeof(T)` 的泛型機制 |

---

## 6. 重點整理

**原書 Recommendations**
- 若必須把基底與衍生類別陣列傳給函式，務必為它們各自撰寫獨立函式，或改用**函式樣板（function template）**讓編譯器產生對應精確型別的程式碼，杜絕多型陣列傳遞。
- 執行期沒有當機或報錯，**絕不代表**寫法正確或沒有隱藏的記憶體問題。
- 即使像 Valgrind 這類優秀工具也無法抓出所有這類邊角問題，不能完全依賴工具兜底。
- 寫出正確的程式碼是開發者自己的責任，不要為了省幾行字而拿「基底陣列參數」當捷徑。

**筆者實務補充**
- 在現代 C++ 中，**同質集合**直接用 `std::array`／`std::vector`／`std::span`（編譯期直接禁止 `D` 容器轉成 `B` 容器），**異質多型集合**一律用 `std::vector<std::unique_ptr<Base>>` 搭配 `virtual ~Base()`——徹底告別 `new[]`／`delete[]` 與原生陣列退化陷阱。

- **See also**：
  - [Mistake 49：Overusing default constructors](../ch07/m049-overusing-default-constructors.md)（陣列元素常迫使類別提供預設建構子的設計代價）
  - [Mistake 57：Failing to use virtual destructors in polymorphic base classes](m057-failing-to-use-virtual-destructors-in-polymorphic.md)（單一物件多型解構為何必須使用虛擬解構子）
- **所以呢**：陣列元素之所以常需要預設建構子，正是因為陣列一次配置多個物件時得先初始化每個元素；那麼對單一物件來說，如果建構子漏掉了某個成員變數的初始化，或者在建構子本體裡才用指定運算子賦值，會發生什麼事？下一篇 Mistake 60（也是第 8 章的壓軸）就要直擊這個每天都有人踩到的經典地雷！
