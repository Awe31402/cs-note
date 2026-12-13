# Mistake 49：預設建構子用太多（Overusing default constructors）

> 原書：Ch7 §7.8（Part 3 Classic (premodern) C++ ／ 第 7 章 Establishing the class invariant）｜分類：正確性、可讀性｜最低標準：C++98；`emplace_back`、陣列的大括號初始化要 C++11

`Person p1;` 看起來沒問題，但這個人沒有名字、年齡是垃圾值。就算自己寫 `Person() : name(""), age(0) {}`，也只是把垃圾換成「沒名字、0 歲」這種一樣沒意義的人；改成預設叫 Lakshmi、21 歲更糟，大家都變成 Lakshmi。原書的結論：只有在「預設值真的有意義」時才給預設建構子；否則只提供要參數的建構子。陣列會強迫元素有預設建構子，所以改用 `std::vector`。

---

## 1. 基本概念

> "Default constructors are provided to give a valid (but not necessarily meaningful) value to variables when no initialization values are specified via parameters." — Ch7 §7.8 Mistake 49

| 寫法 | `name` | `age` | 問題 |
| --- | --- | --- | --- |
| 不寫任何建構子（Listing 7.14） | `""` | 垃圾值 | 讀 `age` 是 UB |
| `Person() : name(""), age(0) {}` | `""` | `0` | 不是 UB，但沒有意義 |
| `Person() : name("Lakshmi"), age(21) {}` | `"Lakshmi"` | `21` | 更糟：看起來像真的資料 |
| `Person(const std::string&, int)` | 呼叫者給 | 呼叫者給 | 物件一出生就有意義 |

- **預設建構子（default constructor）**：不用參數就能呼叫的建構子。類別完全沒寫建構子時，編譯器會自動產生一個：類別型別的成員（`std::string`）會呼叫它們自己的預設建構子，內建型別（`int`）不初始化。
- **兩階段初始化（two-phase initialization）**：先用預設建構子建出空殼，再呼叫 setter 補資料。忘了呼叫 setter，空殼就被當成真的物件用。
- 只要寫了任何一個建構子，編譯器就不再自動產生預設建構子。

---

## 2. 錯誤長什麼樣（全景）

![預設建構子造成的無效狀態](figs/m049-default-ctor-states.png)

第 1 列：編譯器產生的預設建構子讓 `age` 是垃圾值。第 2 列：為了 `Person people[2];` 補一個假預設值，物件不是 UB 了，但每個人都是「沒名字、0 歲」。第 3 列：拿掉預設建構子，改用 `std::vector` 和 `emplace_back`，每個物件一出生就有效。圖中的垃圾值是某一次執行的結果，每次跑都不一樣。

**怎麼認出來**：
- 類別有 `Person() : name(""), age(0) {}` 這種「填空白」的建構子，而空白值在業務上不合法。
- 建立物件之後緊接著一串 setter。
- 為了 `T arr[N];` 或 `std::vector<T> v(n);` 才加預設建構子。
- 類別沒寫建構子，卻有 `int`、`double`、指標成員。

### 2.1 相關語言規則地圖

```text
C++98  沒寫建構子 -> 編譯器產生預設建構子；內建型別成員不初始化
C++98  T arr[N]; 要預設建構子；std::vector<T> v(n); 也要
C++11  預設成員初始值 int age = 0;；= default、= delete
C++11  T arr[] = {{"a", 1}, {"b", 2}}; 不需要預設建構子
C++11  emplace_back 原地建構；vector 元素可以只能搬移
C++17  std::is_default_constructible_v 可以用 static_assert 鎖住
```

---

## 3. 判斷與修正流程

入口：想給類別加預設建構子

```text
要預設建構子？ ->
    有沒有一個「典型、不用改就能用」的預設值？                      ## 4.2
        有（std::string 的 ""、計數器的 0）-> 給，或 = default
        沒有 -> 不要給；只提供帶參數的建構子                          ## 4.2
    只是因為陣列要？ ->
        改用 std::vector + emplace_back                              ## 4.3
        一定要陣列 -> C++11 大括號初始化 {{…}, {…}}                   ## 4.4
    想鎖住設計 -> static_assert(!std::is_default_constructible_v<T>)  ## 4.4
```

---

## 4. 詳細分析

### 4.1 Problem：編譯器產生的預設建構子（Listing 7.14）

> "An instance should never have invalid or meaningless data in its state." — Ch7 §7.8 Mistake 49 / Problem

```cpp
// 原書 Listing 7.14（⚠ 錯誤示範；註解是筆者加的）
// 沒寫預設建構子，編譯器會產生一個
class Person {
private:
    // 類別型別：會呼叫它自己的預設建構子
    std::string name;
    // 內建型別：不初始化（垃圾值）
    int age;
public:
    std::string getName() { return name; }
    int getAge() { return age; }
};
int main() {
    // name 被初始化，age 沒有
    Person p1;
    std::cout << p1.getName() << ' ' << p1.getAge() << '\n';
}
```

自己寫一個預設建構子「也沒有比較好」：

```cpp
    Person() : name(""), age(0) {}
```

但至少 `age` 有初始化，不會是 UB。

### 4.2 Analysis：預設值通常沒有意義

> "The class invariant demands meaningful data in each data member. The default constructor often violates this principle. The default constructor might be an apology for choosing the wrong data structure." — Ch7 §7.8 Mistake 49 / Analysis

唯一有意義的建構子：

```cpp
    Person(const std::string& name, int age) : name(name), age(age) {}
```

要兩個參數才能建出 `Person`，物件不會帶著沒意義的預設值，也不會有「忘了呼叫 setter」的問題。

> "One of the most prominent cases in which the default constructor must be used is when arrays of objects are created." — Ch7 §7.8 Mistake 49 / Analysis

### 4.3 Solution：用不要求預設建構子的容器（Listing 7.15）

> "The better approach is to choose a container that does not insist on default construction." — Ch7 §7.8 Mistake 49 / Solution

```cpp
// 原書 Listing 7.15（註解是筆者加的）
class Person {
private:
    std::string name;
    int age;
public:
    Person() : name(""), age(0) {}
    Person(const std::string& name, int age) : name(name), age(age) {}
    std::string& getName() { return name; }
    int getAge() { return age; }
};
int main() {
    // 呼叫預設建構子，每個元素的初始化都不對
    Person people[2];
    // 元素個數可能會變，這個 2 很容易漏改
    for (int i = 0; i < 2; ++i)
        std::cout << people[i].getName() << " is " << people[i].getAge()
            << '\n';
    std::vector<Person> peeps;
    peeps.push_back(Person("Susan", 21));
    // 要加幾個都可以，vector 自己記數量
    peeps.push_back(Person("Jason", 25));
    // 元素增減，這個迴圈都不用改
    for (int i = 0; i < peeps.size(); ++i)
        std::cout << peeps[i].getName() << " is " << peeps[i].getAge()
            << '\n';
}
```

> 📝 **筆者註記**：
> - 原書說「the vector requires elements to be copyable」，這是 C++98 的規則。**C++11 起只能搬移的型別也能放進 `std::vector`**（例如含 `std::unique_ptr` 的類別），`emplace_back` 甚至可以原地建構（4.4）。
> - 原書說現代 C++「can mitigate default constructors using initialization lists when creating the array」，實測確實可以：`Person people[] = {{"Susan", 21}, {"Jason", 25}};` 在 `Person` 沒有預設建構子時也編得過（4.4）。
> - **`std::vector` 也不是完全不用預設建構子**：`std::vector<Person> v(2);`、`v.resize(n)` 一樣要它，沒有就編譯失敗。原書的意思是「`push_back`／`emplace_back` 不需要」。
> - Listing 7.15 自己也還留著 `Person() : name(""), age(0) {}`，因為上半部的陣列要用；真正的改法是拿掉它，`m049-vector-no-default.cpp` 就是這樣做，並用 `static_assert` 鎖住。
> - `std::string& getName()` 回傳非 `const` 參考，外面可以直接改名字，等於一個沒有檢查的 setter（[Mistake 52](../ch08/m052-providing-trivial-mutators.md)）。
> - Listing 7.14 和 [Mistake 44](m044-failing-to-maintain-the-class-invariant.md) 的 Listing 7.1 是同一個錯：g++、clang `-Wall -Wextra -O2` 都沒有警告。

### 4.4 實測

*(筆者補充)* `notes/ch07/code/m049-bad-default-ctor.cpp`（Listing 7.14，補 `#include`）：

```text
$ g++ -std=c++20 -Wall -Wextra -O0 m049-bad-default-ctor.cpp -o x && ./x     # g++ 11.4，零警告
name="" age=415404232
$ g++ -std=c++20 -Wall -Wextra -O2 m049-bad-default-ctor.cpp -o x && ./x     # 零警告
name="" age=1950518920
$ clang++ -std=c++20 -Wall -Wextra -O2 m049-bad-default-ctor.cpp -o x && ./x # clang 14，零警告
name="" age=-964522360
$ valgrind -q ./x                                                           # -O0 版
==57389== Conditional jump or move depends on uninitialised value(s)
```

`notes/ch07/code/m049-vector-no-default.cpp`（`LegacyPerson` 是 Listing 7.15 的寫法；`Person` 拿掉預設建構子、建構時檢查、`static_assert` 鎖住）：

```text
$ g++ -std=c++20 -Wall -Wextra m049-vector-no-default.cpp -o x && ./x       # 零警告
=== 1. 陣列強迫預設建構（原書 Listing 7.15 上半部）===
"" is 0
"" is 0
=== 2. 改用 vector + 移除預設建構子（嚴格不變式）===
Susan is 21
Jason is 25
```

`notes/ch07/code/m049-claims.cpp`（筆者補充：驗證註記裡的三個說法）：

```text
$ g++ -std=c++20 -Wall -Wextra m049-claims.cpp -o x && ./x
Susan is 21
Jason is 25
badges: 7 8
$ g++ -std=c++20 -DNO_DEFAULT_ARRAY m049-claims.cpp -o x
m049-claims.cpp:25:20: error: no matching function for call to ‘Person::Person()’
$ g++ -std=c++20 -DVECTOR_N m049-claims.cpp -o x
/usr/include/c++/11/bits/stl_construct.h:115:28: error: no matching function for call to ‘construct_at(Person*&)’
```

1. **垃圾值**：三次跑出三個不同的 `age`，編譯器都不警告；valgrind 抓到使用未初始化的值。
2. **假預設值**：陣列的兩個元素都是 `"" is 0`，沒有 UB，但也沒有意義。
3. **沒有預設建構子**：`Person people[2];` 編譯失敗；`Person people[] = {{"Susan", 21}, {"Jason", 25}};` 可以。
4. **vector**：只能搬移的 `Badge` 可以 `emplace_back`、`push_back`；但 `std::vector<Person> v(2);` 一樣要預設建構子。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| 預設建構子（default constructor） | 不用參數就能呼叫的建構子 |
| 編譯器產生的預設建構子 | 類別沒寫任何建構子時自動產生；內建型別成員不初始化 |
| 兩階段初始化 | 先建空殼，再用 setter 補資料；容易忘了第二步 |
| 聚合／大括號初始化 | C++11 `T arr[] = {{…}, {…}};`，每個元素直接用帶參數的建構子 |
| `emplace_back` | C++11，把參數轉給元素的建構子，在 vector 裡原地建構 |
| `std::is_default_constructible_v` | C++17 type trait，查型別能不能預設建構 |

---

## 6. 重點整理

**原書 Recommendations**
- 不要因為熟悉或常見就加預設建構子，它可能很危險。
- 仔細想想到底要不要預設建構子：除非每個成員都正確初始化，否則物件會誤導人或根本無效。
- 優先用 vector 或其他容器，不要用陣列，因為陣列要用預設建構子初始化每個元素。
- 記得類別不變式和預設成員值的意義：預設建構出來的物件有意義就提供；沒有就不要用預設建構子。

**筆者實務補充**
- 沒有好的預設值就不要預設建構子；想確保沒人加回去，用 `static_assert(!std::is_default_constructible_v<T>)`。
- 一定要陣列時，C++11 的大括號初始化不需要預設建構子；`std::vector<T> v(n)`、`resize` 反而需要。
- 真的要預設建構子時，用預設成員初始值（`int age = 0;`）加 `= default`，至少不會有垃圾值。
- 俗話：寧可建不出來，也不要建出一個假的人。

- **See also**：[Mistake 35](../ch05/m035-preferring-arrays-to-vectors.md)（預設用 vector）、[Mistake 44](m044-failing-to-maintain-the-class-invariant.md)（同一個未初始化的 `age`）、[Mistake 52](../ch08/m052-providing-trivial-mutators.md)（沒有檢查的 setter）。
- **所以呢**：下一篇 [Mistake 50](m050-failing-to-maintain-the-is-a-relationship.md)：正方形是不是一種長方形？經典的 is-a 難題。
