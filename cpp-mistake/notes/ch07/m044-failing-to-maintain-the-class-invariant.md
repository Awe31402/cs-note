# Mistake 44：沒有維持類別不變式（Failing to maintain the class invariant）

> 原書：Ch7 §7.3（Part 3 Classic (premodern) C++ ／ 第 7 章 Establishing the class invariant）｜分類：正確性、有效性｜最低標準：C++98

教科書最常見的寫法：`struct Person { int age; std::string name; };`，然後 `Person p1;`。看起來沒問題，但 `p1.age` 根本沒有初始化，印出來是什麼全看運氣：本機 `-O0` 剛好是 0，`-O2` 就變成 `-587030944`，而 `-Wall -Wextra` 一句都沒說。建構子的工作是讓**每一個**欄位都有合法、有意義的值；做不到就丟例外，不要建出半殘的物件。setter 也一樣：先檢查，再改。

---

## 1. 基本概念

> "A properly coded constructor, or set of constructors, will initialize each instance variable with a meaningful value or not permit the object to be instantiated (i.e., throw an exception)." — Ch7 §7.3 Mistake 44 / Problem

| 寫法 | 名稱 | `int age` 的值 | `std::string name` |
| --- | --- | --- | --- |
| `Person p1;` | 預設初始化（default-initialization） | **不確定**（讀它是 UB） | 呼叫預設建構子，空字串 |
| `Person p2 = Person();`、`Person p3{};` | 值初始化（value-initialization） | 0（先整個清零） | 空字串 |
| 自己寫 `Person() : age(21), name("Joey") {}` | 使用者提供的預設建構子 | 21 | `"Joey"`：合法但沒意義 |
| `Person(std::string n, int a)` 加檢查 | 帶參數的建構子 | 呼叫端給、建構子驗證 | 呼叫端給 |

- 只要你寫了**任何**建構子，編譯器就不會再幫你產生預設建構子。
- 建構子沒有回傳值，沒辦法回傳錯誤碼；建構失敗的正確做法是**丟例外**，這樣物件根本不存在。

---

## 2. 錯誤長什麼樣（全景）

![四種建立方式的記憶體狀態](figs/m044-init-layout.png)

左上 `Person p1;`：`age` 是垃圾值，UB。右上 `Person();`：清成 0，沒有 UB，但「0 歲、沒有名字的人」一樣沒有意義。下面兩格是帶參數、會驗證的建構子：合法就建好，不合法就丟例外，物件從未存在。

**怎麼認出來**：
- `struct`／`class` 有 `int`、`double`、指標這類內建型別欄位，卻沒有建構子，也沒有預設成員初始值（`int age = 0;`）。
- 預設建構子給的是「假資料」：`""`、`0`、`"Joey"`、`21`。
- setter 只有一行 `age = a;`。
- 欄位是 `public`（`struct` 預設），外面可以直接改。

### 2.1 相關語言規則地圖

```text
C++98  預設初始化 vs 值初始化 T()；成員初始化清單依「宣告順序」執行
C++11  預設成員初始值 int age = 0;；大括號初始化 T{}；= default、= delete
C++20  指定初始化 Person{.age = 25, .name = "Annette"}（只限 aggregate）
C++26  讀未初始化的區域變數改成「錯誤行為」（erroneous behavior），不再是 UB
```

---

## 3. 判斷與修正流程

入口：寫一個類別的建構子和 setter

```text
寫建構子 ->
    每個欄位都初始化了嗎？                                       ## 4.4
        內建型別沒初始化 -> 預設初始化時是垃圾值（-Wall 不一定警告）
    需要預設建構子嗎？
        沒有合理的預設值 -> 不要寫，要求呼叫端給參數                ## 4.3
        一定要（陣列、某些框架）-> 自己寫，而且值要真的合理
    參數不合法怎麼辦？-> 丟例外，不要建出半殘物件                   ## 4.3
    驗證邏輯放哪？
        static 驗證函式，建構子和 setter 共用                       ## 4.4
        在初始化清單呼叫非 static 成員函式？（重點關注）            ## 4.4
            只碰自己那個欄位才安全；要注意宣告順序（-Wreorder）
    欄位要 private，外面只能透過 setter 改
```

---

## 4. 詳細分析

### 4.1 Problem：教科書式的 struct（Listing 7.1）

> "Many classes have a default, or no-argument, constructor written by the compiler or the developer." — Ch7 §7.3 Mistake 44 / Problem

```cpp
// 原書 Listing 7.1（⚠ 錯誤示範；註解是筆者加的）
struct Person {
    int age;
    std::string name;
};
int main() {
    // 預設初始化：age 是垃圾值
    Person p1;
    std::cout << p1.age << " '" << p1.name << "'\n";
    // 值初始化：age 是 0
    Person p2 = Person();
    std::cout << p2.age << " '" << p2.name << "'\n";
}
```

> 📝 **筆者註記**：原書說「the compiler will write a default constructor, where each instance variable will be initialized to its zero value for that type if it is called」，又說第二種寫法「the provided constructor is called」。這個說法不準確：**編譯器產生的預設建構子不會清零任何東西**。`Person()` 之所以得到 0，是因為它是「值初始化」：類別沒有使用者提供的預設建構子時，會先把整個物件清零，再呼叫那個什麼都不做的建構子。`Person p1;` 也呼叫了同一個建構子，只是沒有先清零。

### 4.2 Analysis：沒初始化、沒意義、沒檢查

> "Worse, the compiler never complains; the instance variables are whatever undefined values are already in memory, and all seems to work." — Ch7 §7.3 Mistake 44 / Analysis

> "In more cases than not, the default constructor will cause the class invariant to fail because the instance is initialized with meaningless data—not invalid according to the constraints of the variable types, just meaningless." — Ch7 §7.3 Mistake 44 / Analysis

原書接著舉了三個例子：

```cpp
// 原書片段：合法、但沒意義的預設建構子
Person() : name("Joey"), age(21) {}
// 原書片段：帶參數的建構子
    Person(const std::string& n, int a) : name(n), age(a) {}
// 原書片段：不檢查的 setter，負數、超大的值都收
    void setAge(int a) { age = a; }
```

> 📝 **筆者註記**：`Person` 的欄位宣告順序是 `age` 在前、`name` 在後，但這幾個初始化清單都寫成 `name(...), age(...)`。C++ 一律照**宣告順序**初始化，跟清單怎麼寫無關；g++ 會警告 `-Wreorder`（4.4）。這裡不會出錯，但如果 `age` 的初始值依賴 `name`，就會讀到還沒建好的 `name`（[Mistake 41](../ch06/m041-incorrect-class-initialization-order.md)）。

### 4.3 Solution：建構子要求參數，交給 setter 驗證（Listing 7.2）

> "As tempting as it might be to use a default constructor, avoid them whenever possible, by writing at least one constructor that requires a parameter for each instance variable." — Ch7 §7.3 Mistake 44 / Solution

```cpp
// 原書 Listing 7.2（註解是筆者加的）
struct Person {
    int age;
    std::string name;
    // 初始化 age 時就呼叫成員函式 setAge
    Person(std::string n, int a) : name(n),
       age(setAge(a)) {}
    int setAge(int);
};
int Person::setAge(int a) {
    if (a < 0)
        throw std::out_of_range("age must be non-negative");
    age = a;
    return age;
}
int main() {
    Person annie("Annette", 25);
    // 丟出 std::out_of_range（原書沒有 catch，程式會 terminate）
    Person floyd("Floyd", -1);
}
```

> "An exception forces the caller to deal with the possibility of a nonexistent object." — Ch7 §7.3 Mistake 44 / Solution

> 📝 **筆者註記**：
> - 原書自己也說這段「slightly convoluted」：`age` 被設了兩次（`setAge` 裡一次，回傳值再初始化一次），在初始化清單呼叫成員函式「may produce undefined behavior」。原書建議的更好做法是：**把檢查搬到一個 private 驗證函式**，初始化清單和 `setAge` 都呼叫它。下面的實測就照這個做，而且用 `static` 函式，完全不碰還沒建好的 `this`。
> - Listing 7.2 仍然是 `struct`，欄位都是 `public`：`annie.age = -99;` 可以直接繞過 `setAge`（4.4）。要守住不變式，欄位得改成 `private`。
> - 原書 See also 寫「See Mistake 70 for a further discussion of exceptions in constructors」，但 Mistake 70 是 const 成員函式；講建構子丟例外的是 [Mistake 74](../ch10/m074-not-throwing-exceptions-from-constructors.md)。

### 4.4 實測

*(筆者補充)* `notes/ch07/code/m044-problem.cpp`（Listing 7.1，只加 `#include` 和標籤）：

```text
$ g++ -std=c++20 -Wall -Wextra m044-problem.cpp -o x && ./x        # g++ 11.4，零警告
p1 (default-init): age=0 name=''               # -O0：剛好是 0
p2 (value-init)  : age=0 name=''
$ g++ -std=c++20 -O2 -Wall -Wextra m044-problem.cpp -o x && ./x    # 一樣零警告
p1 (default-init): age=-587030944 name=''
p2 (value-init)  : age=0 name=''
$ g++ -std=c++20 -g m044-problem.cpp -o x && valgrind --track-origins=yes ./x
Conditional jump or move depends on uninitialised value(s)
   by 0x10A319: main (m044-problem.cpp:14)
 Uninitialised value was created by a stack allocation
   at 0x10A2C9: main (m044-problem.cpp:10)
```

1. **`-O0` 印 0 是運氣**：剛好那塊 stack 是 0。`-O2` 就印出垃圾值。編譯器在兩種情況都沒有警告，只有 valgrind 抓得到（clang 的 `-fsanitize=memory` 因為 libstdc++ 沒有一起插樁，這裡沒報）。

`notes/ch07/code/m044-solution.cpp`（前半是 Listing 7.2，後半是筆者的 `SafePerson`：`private` 欄位＋`static validateAge`／`validateName`，依宣告順序初始化）：

```text
$ g++ -std=c++20 -Wall -Wextra m044-solution.cpp -o x && ./x
warning: ‘BookPerson::name’ will be initialized after [-Wreorder]
warning:   ‘int BookPerson::age’ [-Wreorder]
warning:   when initialized here [-Wreorder]
=== 1. 原書 Listing 7.2（BookPerson）===
建立成功：Annette, age=25
捕獲例外（Floyd）：age must be non-negative
⚠ struct 欄位預設 public，外部可直接寫壞：annie.age=-99

=== 2. 改良版（SafePerson：private + static validate）===
建立成功：Bob, age=30
建構期攔截：age must be non-negative
修改期攔截：age must be non-negative
攔截後狀態仍完整：Bob, age=30
```

![建構子和修改器共用驗證函式](figs/m044-ctor-flow.png)

2. **`-Wreorder`**：只有原書的 `BookPerson` 有，`SafePerson` 照宣告順序寫就沒有。
3. **共用一個驗證函式**：建構子和 `setAge` 都呼叫 `validateAge`；`setAge(-5)` 丟例外之後 `age` 還是 30，因為驗證在賦值之前。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 預設初始化（default-initialization） | `T x;`，內建型別欄位不會被設值 |
| 值初始化（value-initialization） | `T()`、`T{}`，沒有使用者提供的預設建構子時先整個清零 |
| 預設建構子（default constructor） | 不需要參數就能呼叫的建構子 |
| 成員初始化清單（member initializer list） | 建構子 `:` 後面那段；實際執行順序照欄位宣告順序 |
| `-Wreorder` | g++ 在初始化清單順序跟宣告順序不同時的警告（`-Wall` 有開） |
| valgrind | 執行期檢查記憶體錯誤的工具，可以抓到讀未初始化的值 |

---

## 6. 重點整理

**原書 Recommendations**
- 建構子要正確初始化每一個欄位。
- 有 setter 的話，建構子可以呼叫它來初始化，避免重複程式碼。
- setter 在賦值前先驗證參數；不合法就丟例外。
- 物件沒辦法完整、正確地初始化時就丟例外，不要建出半殘或錯誤的物件。
- 多數情況下避免預設建構子；真的需要時自己寫。

**筆者實務補充**
- `Person p;` 讀 `p.age` 是 UB，`-O0` 常常「剛好是 0」，`-Wall -Wextra` 也不警告；用 valgrind 或在宣告時直接給初始值（`int age = 0;`）。
- 驗證邏輯寫成 `static` 函式，建構子和 setter 共用；比原書在初始化清單呼叫 `setAge` 安全，也不會設兩次。
- 欄位一定要 `private`，不然 `annie.age = -99;` 一行就把不變式打破。俗話：出生證明要一次填對，不要先填假的再叫人改。

- **See also**：[Mistake 35](../ch05/m035-preferring-arrays-to-vectors.md)（用容器避開陣列需要預設建構子的問題）、[Mistake 49](m049-overusing-default-constructors.md)（濫用預設建構子）、[Mistake 74](../ch10/m074-not-throwing-exceptions-from-constructors.md)（建構子丟例外；原書寫成 Mistake 70）。
- **所以呢**：下一篇 [Mistake 45](m045-not-thinking-of-classes-as-data-types.md)：類別就是資料型別，要像 `int` 一樣好用。
