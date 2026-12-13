# Mistake 71：未適當地將類別方法標記為 static（Not properly marking class methods static）

> 原書：Ch9 §9.11（Part 3 Classic (premodern) C++ ／ 第 9 章 Class operations）｜分類：可讀性（readability）與有效性（effectiveness）｜最低標準：C++98

把一個完全不讀取、也不修改任何實例變數的純運算輔助函式宣告成一般實例方法（instance method），雖然程式算得出來，卻會向閱讀者傳達錯誤訊號——讓人誤以為它依賴物件內部狀態，並強迫外部呼叫端必須白白建構一個物件才能呼叫它；反之，若把本來就該操作實例變數的方法硬改成 `static` 並傳入一堆參考參數，反而會讓程式碼變得彆扭難讀。

---

## 1. 基本概念

- **實例方法（instance method）與類別方法（class method / static member function）**：類別裡的成員函式分為兩種。一般實例方法在呼叫時會隱含傳入 `this` 指標，可存取該物件的實例變數與類別的 `static` 變數；`static` 類別方法則**沒有 `this` 指標**，僅能存取 `static` 類別成員與自身的參數，無法存取任何實例變數，也因此不需要建立物件就能以 `ClassName::method(...)` 直接呼叫。
- **純函式（pure function）**：只依據傳入參數計算結果、不讀取也不修改任何外部狀態（無副作用，side effect），相同輸入永遠產生相同輸出的函式。類別裡符合純函式特性的輔助運算，就是宣告為 `static` 類別方法的首選候選人。
- **C++ 中四種函式歸屬與 `static` 語意對照** *(筆者補充：釐清類別內 `static` 與檔案域 `static` 的關鍵差異)*：

| 宣告形式 | 有無 `this` 指標 | 可存取對象 | 外部能否無實例呼叫 | 適用時機 |
| --- | --- | --- | --- | --- |
| 一般實例方法（`void reduce()`） | 有 | 實例變數＋`static` 類別成員 | 不行（必須有物件） | 操作或查詢單一物件的狀態（如約分自己） |
| `public static` 類別方法（`static int gcd(int, int)`） | 無 | 僅參數與 `static` 類別成員 | **可以**（`Rational::gcd(42, 30)`） | 與類別語意相關、且希望共享給外部客戶端的純運算／工廠方法 |
| `private` / `protected static` 類別方法 | 無 | 僅參數與 `static` 類別成員 | 不行（僅限類別／衍生類內部） | 類別內部（或繼承體系）共用的純輔助計算，不想暴露為公開 API |
| 檔案域 `static` 自由函式（寫在 `class` 外） | 無 | 僅參數與檔案內全域符號 | 僅限**同一個 `.cpp` 翻譯單元**（內部連結） | `.cpp` 檔案私有實作細節（現代 C++ 更常用匿名命名空間 `namespace {}`） |

> "An instance method can access all instance and class variables (declared with the static keyword). Class methods can access only class variables, meaning these methods cannot access any object values." — Ch9 §9.11 Mistake 71

---

## 2. 錯誤長什麼樣（全景）

![實例方法 vs 靜態類別方法對照圖](figs/m071-instance-vs-static.png)

- **辨識特徵（code smell）**：
  - 一個非 `static` 成員函式的函式體裡，完全沒有出現任何實例變數或非 `static` 成員函式呼叫（只用到參數或 `static` 常數），卻既沒標 `static` 甚至也沒標 `const`。
  - 呼叫端為了使用某個工具計算，被迫先宣告一個無意義的假物件（dummy object）再寫 `r1.gcd(42, 30)`；若直接寫 `Rational::gcd(42, 30)`，`g++` 會報錯 `error: cannot call member function 'int Rational::gcd(int, int)' without object`。
  - 反向 smell：把原本天然屬於物件行為的方法（如 `reduce()`）硬塞成 `static void reduce(int& num, int& den)`，逼呼叫端寫出 `reduce(this->num, this->den)`，反而傷害可讀性。
- **出事層級**：**維護期／設計期（maintainability）**（介面語意誤導、測試與重用不便）與**編譯期（compile-time）**（外部無法透過 `ClassName::func()` 呼叫；或誤把 `static` 寫在類別外導致連結期／可見性錯誤）。

### 2.1 相關語言規則地圖

```text
C++98  static member function                 ---- 無 this 指標、不能標 const/virtual、類別外定義不重複寫 static（本篇主角）
C++98  file-scope static (internal linkage)   ---- 寫在 class 外是「檔案私有連結」，與類別 static 方法語意完全不同！
C++11  constexpr static member function       ---- 純運算類別方法可加 constexpr，讓編譯期常數也能呼叫
C++17  std::gcd / std::lcm (<numeric>)        ---- 標準函式庫已直接提供最大公因數與最小公倍數自由函式
```

---

## 3. 判斷與修正流程

入口：在類別內設計或檢視一個輔助方法（例如 `gcd`、`reduce`、驗證或轉換工具）。

```text
檢視這個函式是否需要讀寫特定物件的實例變數？
    需要（例如 reduce 需要就地約分 this->num 與 this->den）->
        維持為「實例方法」，不要為了硬改 static 而改傳一堆參考參數       ## 4.3
        外部客戶端需要直接呼叫它嗎？
            不需要 -> 設為 private（若衍生類別需要則設為 protected）      ## 4.3
            需要 -> 設為 public（不改狀態時記得加 const，見 Mistake 70）
    不需要（只依賴參數或 static 類別成員，屬於純函式，如 gcd）->
        標記為類別內的 static 方法（消除隱含 this 指標、明確傳達語意）     ## 4.1 / 4.2
        決定存取層級：
            外部客戶端也需要共用？-> 宣告為 public static（類別外定義不加 static） ## 4.3 / 4.4
            僅衍生類別需要？      -> 宣告為 protected static              ## 6
            僅本類別內部使用？    -> 宣告為 private static                ## 4.3
        ※ 若與特定類別無強關聯，亦可評估抽成命名空間自由函式（見 Mistake 72） ## 4.5
```

---

## 4. 詳細分析

### 4.1 Problem：將純函式 `gcd` 誤宣告為公開實例方法（Listing 9.27）

> "The code in listing 9.27 shows the first attempt at implementing a subset of Rational. The reduce and gcd methods are used every time the object’s state changes. Each instance of the class will need to call that method frequently." — Ch9 §9.11 Mistake 71 / Problem

原書 `Listing 9.27` 設計了一個精確表示有理數的 `Rational` 類別，每次建構或相乘後都會透過 `reduce()` 與 `gcd()` 約分。但第一版直接把 `gcd` 和 `reduce` 都寫成了 `public` 的一般實例方法：

```cpp
// ⚠ 設計不良示範（節錄自原書 Listing 9.27，補齊 #include <iostream>）
#include <iostream>

class Rational {
private:
    int num;
    int den;
public:
    Rational(int num, int den = 1) : num(num), den(den) { reduce(); }
    friend std::ostream& operator<<(std::ostream&, const Rational&);
    Rational& operator*=(const Rational&);

    // ⚠ 只用到參數 a 與 b，卻宣告成實例方法：外部想用必須先建一個 Rational 物件
    int gcd(int a, int b) {
        if (b == 0)
            return a;
        return gcd(b, a % b);
    }
    // ⚠ 僅供類別內部維護約分不變式，卻放在 public
    void reduce() {
        int div = gcd(num, den);
        num /= div;
        den /= div;
    }
};
```

這份程式碼雖然能正確把 `3/9` 約分成 `1/3`，但介面設計會誤導使用者以為 `gcd` 與某個特定 `Rational` 實例綁定在一起。

### 4.2 Analysis：純函式為何該標記為 `static`

> "Functional programming defines a term that describes how gcd is implemented; it is a pure function. In this case, pure means that the method accesses or affects no state outside its scope; stated differently, it has no side effects. It computes its result based entirely on the data passed to it by its parameters—the same input always produces the same output." — Ch9 §9.11 Mistake 71 / Analysis

從職責來拆解兩個方法，差異立刻顯現：
- **`gcd(int a, int b)`**：完全不碰 `num` 與 `den`，是標準的純函式（pure function）。將它留作實例方法，既會多傳一個無用的隱含 `this` 指標，也讓讀程式的人必須點進去檢查實作才能確定它沒有偷讀實例狀態；一旦標成 `static`，編譯器就會替我們保證它絕不碰實例變數。
- **`reduce()`**：天生就是為了把「當前物件」的 `num` 與 `den` 化成最簡分數。雖然技術上可以強迫改成 `static void reduce(int& num, int& den)`（原書 `Listing 9.28` 的過渡實驗），但這樣一來反而被迫使用兩個參考輸出參數，在建構子裡還得寫出彆扭的 `reduce(this->num, this->den);`，違背了「追求清晰語意」的初衷。

### 4.3 Solution：各自歸位——`private` 實例方法 `reduce()`＋`public static` 類別方法 `gcd()`（Listing 9.28 → 9.29 修正版）

> "One of the main characteristics of the static keyword is the concept of sharing. Using a class method, the class can share some of its behavior or knowledge with the outside world." — Ch9 §9.11 Mistake 71 / Solution

經過兩輪重構（先在 `Listing 9.28` 嘗試將兩者都設為 `private static`，再反思 `reduce` 改傳參考反而失去可讀性，且數學團隊希望外部也能直接呼叫 `gcd`），最乾淨的最終設計是：
1. **`reduce()` 回到 `private` 實例方法**：只讓 `Rational` 內部呼叫，直接操作自身的 `num` 與 `den`，語意最直覺。
2. **`gcd(int a, int b)` 宣告為 `public static` 類別方法**：透過類別命名空間分享這項純運算能力，讓外部不需建構 `Rational` 物件就能呼叫 `Rational::gcd(42, 30)`。

> **重要提醒（原書 Listing 9.29 語法勘誤）**：原書 `Listing 9.29` 漏了在 `class Rational` 內部宣告 `static int gcd(int a, int b);`，而是直接在類別外部寫了 `static int gcd(int a, int b) { ... }`——這在 C++ 中其實是**檔案域內部連結的自由函式**，既不是 `Rational` 的成員、也無法讓其他 `.cpp` 檔呼叫（詳見 §4.5）。以下列出**語法正確**的 `public static` 類別方法寫法：

```cpp
// 正確寫法（修正原書 Listing 9.29 語法勘誤）
class Rational {
private:
    int num;
    int den;
    // 私有實例方法：直接操作本物件的 num / den
    void reduce();
public:
    Rational(int num, int den = 1) : num(num), den(den) { reduce(); }
    friend std::ostream& operator<<(std::ostream&, const Rational&);
    Rational& operator*=(const Rational&);

    // 必須在類別內宣告 static，才真正成為 public 類別方法
    static int gcd(int a, int b);
};

// 類別外定義 static 成員函式時，不可重複寫 static 關鍵字
int Rational::gcd(int a, int b) {
    if (b == 0)
        return a;
    return gcd(b, a % b);
}

void Rational::reduce() {
    int div = gcd(num, den);
    num /= div;
    den /= div;
}
```

### 4.4 實測（本機編譯執行）

以下皆以本機 `g++ (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` 實際編譯執行（完整程式碼見 [`notes/ch09/code/m071-nonstatic-gcd.cpp`](code/m071-nonstatic-gcd.cpp)、[`notes/ch09/code/m071-static-private.cpp`](code/m071-static-private.cpp) 與 [`notes/ch09/code/m071-static-public-gcd.cpp`](code/m071-static-public-gcd.cpp)）。

**1. 錯誤版（`Listing 9.27`）：被迫透過物件呼叫 `r1.gcd(...)`，無實例呼叫會編譯失敗**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch09/code/m071-nonstatic-gcd.cpp -o /tmp/m071-bad && /tmp/m071-bad
r1 = 1/3
r1.gcd(42, 30) = 6

$ g++ -std=c++20 -Wall -Wextra -O0 -g -DDEMO_CALL_WITHOUT_INSTANCE notes/ch09/code/m071-nonstatic-gcd.cpp -o /tmp/m071-err
notes/ch09/code/m071-nonstatic-gcd.cpp: In function ‘int main()’:
notes/ch09/code/m071-nonstatic-gcd.cpp:49:31: error: cannot call member function ‘int Rational::gcd(int, int)’ without object
   49 |     std::cout << Rational::gcd(42, 30) << '\n';  // 編譯失敗：非 static 成員無法無實例呼叫
      |                  ~~~~~~~~~~~~~^~~~~~~~
```

**2. 過渡版（`Listing 9.28`）：`private static` 可運作但 `reduce(int&, int&)` 語意生硬**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch09/code/m071-static-private.cpp -o /tmp/m071-mid && /tmp/m071-mid
r1 * r2 = 1/2
```

**3. 修正版（正式 `public static Rational::gcd`）：無需實例即可外部呼叫，與 C++17 `std::gcd` 結果一致**

```text
$ g++ -std=c++20 -Wall -Wextra -O0 -g notes/ch09/code/m071-static-public-gcd.cpp -o /tmp/m071-good && /tmp/m071-good
r1 = 1/3
Rational::gcd(42, 30) = 6
std::gcd(42, 30)      = 6
```

### 4.5 筆者補充：C++ 類別外 `static` 陷阱、與現代 C++ 對照及原書勘誤

*(筆者補充)* 實務撰寫 `static` 成員函式時，常撞到以下幾個關鍵細節與原書勘誤：

1. **原書 `Listing 9.29` 的關鍵語法勘誤**：原書 `Listing 9.29` 的 `class Rational` 內完全沒有宣告 `gcd`，而是把 `static int gcd(int a, int b) { ... }` 寫在類別外部，卻在 callout ❷ 標註 `"Public because clients might wish to use the functionality"`。在 C++ 中，寫在檔案域（namespace scope）的 `static` 代表**內部連結（internal linkage）**——恰恰與「公開分享」完全相反，其他翻譯單元根本連結不到它，也無法以 `Rational::gcd(...)` 呼叫！正確做法是**在類別宣告裡加上 `static`**，且若把函式定義移到類別外，**定義處不可重複寫 `static`**（否則編譯器會報 `error: cannot declare member function 'static int Rational::gcd(int, int)' to have static linkage`）。
2. **`static` 成員函式不能加 `const` 或 `virtual`**：因為 `static` 成員函式沒有隱含的 `this` 指標，自然不可能有 `const this`，也不可能透過物件的 `vptr` 進行動態派發（virtual dispatch）。
3. **何時用 `static` 類別方法 vs 命名空間自由函式 vs 標準庫**：像 `gcd` 這類通用數學函式，在現代 C++ 實務上通常更適合放進命名空間當自由函式——更何況 **C++17 `<numeric>` 已經內建 `std::gcd` 與 `std::lcm`**（且正確處理負數與 `constexpr`）。此外，原書 `Listing 9.28` 的 callout ❶ 與正文誤將修改參考參數的 `reduce(int&, int&)` 也稱作「pure method」；嚴格來說，透過參考修改外部呼叫端狀態仍具有副作用，不算純函式。
4. **其餘小註記**：`Listing 9.27`–`9.29` 皆省略了 `#include <iostream>`；範例中的 `Rational` 為求簡潔亦未防範 `den == 0`（會引發除以零 UB）或負分母正規化，實務類別建構子應加入檢查（見 Mistake 74）。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 實例方法（instance method） | 依附於特定物件、隱含接收 `this` 指標、可讀寫實例變數的非靜態成員函式 |
| 類別方法（class method / `static` member function） | 在類別內宣告為 `static` 的成員函式，無 `this` 指標、不可存取實例變數，不需建立物件即可呼叫 |
| 純函式（pure function） | 只依賴參數計算、不存取或改變外部狀態（無副作用）、相同輸入永遠回傳相同結果的函式 |
| 內部連結（internal linkage） | 在檔案域宣告 `static` 函式或匿名命名空間所具的可見性，僅限該編譯單元（`.cpp`）內部存取 |
| 類別不變式（class invariant） | 類別物件在整個生命週期中必須始終成立的條件（如 `Rational` 始終保持最簡分數且分母不為零） |

---

## 6. 重點整理

**原書 Recommendations**
- 仔細評估每個成員函式是否能成為不依賴實例變數的純函式；若可以，就將其標記為 `static`，清楚表達「不影響任何實例狀態」的意圖。
- 慎選 `static` 類別方法的存取權限：打算分享給外部客戶端共用的設為 `public`，僅供類別內部使用的設為 `private`。
- 若某些 `private` 輔助方法需要給衍生類別使用，可改設為 `protected`，讓繼承體系直接存取同時隔絕外部客戶端。

**筆者實務補充**
- 切記**類別內 `static`（類別方法）**與**類別外 `static`（檔案內部連結）**是兩回事：宣告在 `class` 內要寫 `static`，定義在 `class` 外則寫 `Ret Class::func(...)` 而**不可**重複加 `static`。
- 不要為了「硬湊 `static`」而把原本自然操作 `this` 成員的方法（如 `reduce()`）改寫成收一堆參考參數的函式；遇到像 `gcd` 這類標準演算法，C++17 起請優先使用 `<numeric>` 的 `std::gcd`。

- **See also**：
  - [Mistake 70：Failing to mark nonmutating methods constant](m070-failing-to-mark-nonmutating-methods-constant.md)（不修改實例變數、但仍需「讀取」實例變數時用 `const`）
  - [Mistake 72：Incorrectly choosing between member and nonmember functions](m072-incorrectly-choosing-between-member-and-nonmember-functions.md)（進一步判斷哪些操作根本不該是成員函式或 `friend`）
  - [Mistake 23：Writing excessive standalone functions](../ch04/m023-writing-excessive-standalone-functions.md)（類別方法與獨立函式之間的平衡）
- **所以呢**：把不碰實例狀態的輔助函式標成 `static` 釐清了「屬於物件還是屬於類別」；下一篇 Mistake 72 要從**封裝強度**的角度更進一步追問：哪些函式其實根本不該當成員函式或 `friend`，而該改成只依賴公開介面的非成員函式？
