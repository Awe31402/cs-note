# Mistake 48：只為了重用程式碼而繼承（Using inheritance just for code reuse）

> 原書：Ch7 §7.7（Part 3 Classic (premodern) C++ ／ 第 7 章 Establishing the class invariant）｜分類：正確性、可讀性、有效性｜最低標準：C++98；`override`、`std::unique_ptr` 要 C++11

`Horse`（馬）為了借用 `Square`（正方形）的 `move()`，就公開繼承了 `Square`。結果馬多了一個沒意義的 `area()`，`move()` 把馬的身高當成邊長來算，容器迴圈還得用 `dynamic_cast` 把馬挑出來特別處理。原書的主張很直接：公開繼承表示「**是一種（is-a）**」，衍生類別要在任何地方都能代替基底類別（**LSP，Liskov 替換原則**）。重用程式碼是繼承的好處，但永遠不是繼承的理由。

---

## 1. 基本概念

> "Code reuse is a benefit of inheritance, but it is never a reason for it." — Ch7 §7.7 Mistake 48

- **is-a 關係**：`Student` 是一種 `Person`，所以 `class Student : public Person` 合理。原書的口訣：「基底類別知道和會做的事，衍生類別也都知道、也都會做」（private 成員除外）。
- **LSP（Liskov substitution principle）**：需要基底物件的地方，都可以放一個衍生物件，而且結果仍然正確、有意義。
- **多型（polymorphism）**：用基底的指標或參考呼叫 `virtual` 函式，執行時才決定跑哪個版本。原書說這是把類別排成階層的主要理由。
- **切割（slicing）**：把衍生物件「以值」放進基底型別的空間（例如 `std::vector<Person>`），只會複製基底那一段，衍生的部分被切掉。
- 本節只談 **public 繼承**；protected、private、virtual 繼承不表示 is-a，原書不討論。

| 做法 | 什麼時候用 |
| --- | --- |
| public 繼承 | 真的是 is-a，而且要多型 |
| 分開成兩個類別（Listing 7.12） | 只是剛好都有 `move()`，不需要放在同一個容器 |
| 純虛擬介面（Listing 7.13） | 要把不相關的類別當成「會移動的東西」一起處理 |
| 組合（has-a，筆者補充） | 真的想重用實作：把它當成員，而不是基底 |

---

## 2. 錯誤長什麼樣（全景）

![is-a 物件佈局和錯誤繼承](figs/m048-object-layout-and-reuse.png)

左上：`Student` 的前段就是一個 `Person`，所以可以用 `Person` 的指標或參考指向它；但以值放進 `Person` 陣列就會被切掉 `gpa`。右上：`Horse` 只為了重用 `move()` 而繼承 `Square`，`side` 裝的其實是身高。下方是兩種解法。

**怎麼認出來**：
- 迴圈裡有 `dynamic_cast` 判斷「如果是某個衍生類別就特別處理」。
- 衍生類別繼承到一些對它沒意義的函式（馬的 `area()`）。
- 基底成員的名字套在衍生類別上意思不對（馬的 `getOffset()`、`side`）。
- 繼承的理由說得出來的只有「這樣可以少寫幾行」。
- 有 `virtual` 函式卻沒有 `virtual` 解構子。

### 2.1 相關語言規則地圖

```text
C++98  public 繼承、virtual 函式、純虛擬函式 = 0、dynamic_cast、virtual 解構子
C++11  override、final；std::unique_ptr 管多型物件
C++20  concepts（編譯期的「介面」，和原書的 Moveable 概念不同）
```

---

## 3. 判斷與修正流程

入口：想讓 B 繼承 A

```text
B 繼承 A？ ->
    B 是一種 A 嗎？任何需要 A 的地方放 B 都對嗎？                  ## 4.2
        是 -> public 繼承；基底要有 virtual 解構子                    ## 4.4
            放容器 -> 用指標（unique_ptr），不要以值放，會切割        ## 4.4
        不是，只是想重用程式碼 ->
            不需要一起處理 -> 分開成兩個類別                         ## 4.3
            要一起處理某一種行為 -> 純虛擬介面（Moveable）           ## 4.3
            想重用實作 -> 組合：把 A 當成員（筆者補充）
    迴圈裡要 dynamic_cast 挑類型？-> 階層設計錯了                    ## 4.2
```

---

## 4. 詳細分析

### 4.1 Problem：is-a 和切割（Listing 7.10、Figure 7.1）

> "She stated that where an instance of the base type is needed, an instance of a derived type can be substituted." — Ch7 §7.7 Mistake 48 / Problem

```cpp
// 原書 Listing 7.10
class Person {
    std::string name;
    int age;
};
class Student : public Person {
    double gpa;
};
```

> "Attempting to squeeze a (most likely larger) derived object into a base-class-sized space is doomed to disappointment—the copy silently works, but the derived class part of the object is sliced off, leaving only the base class part." — Ch7 §7.7 Mistake 48 / Problem

原書指出兩個推論：
1. 處理一堆基底和衍生物件時，只能用基底的介面；基底沒定義的行為，就不能在衍生物件上呼叫。
2. 容器通常要存指標，不能存物件本身，否則會切割。

### 4.2 Analysis：Horse 不是一種 Square（Listing 7.11）

> "Polymorphism is the primary reason for arranging classes in a hierarchy. The only other reason would be to reuse code, saving a few keystrokes. However, this reason is an anti-reason; it causes more trouble and awkwardness than it saves." — Ch7 §7.7 Mistake 48 / Analysis

```cpp
// 原書 Listing 7.11（⚠ 錯誤示範；註解是筆者加的）
class Square {
private:
    double side;
    double offset;
public:
    Square(double side) : side(side), offset(0) {}
    // 正方形在畫面上移動
    virtual void move(int n) { offset += n*side; }
    double getOffset() { return offset; }
    double area() { return side*side; }
};
// 馬也會移動，但方式應該不一樣
class Horse : public Square {
public:
    Horse(double height) : Square(height) {}
};
int main() {
    std::vector<Square*> squares;
    squares.push_back(new Square(1));
    squares.push_back(new Horse(15));
    for (int i = 0; i < squares.size(); ++i) {
        squares[i]->move(2);
        // 轉型通常是壞味道
        Horse* h = dynamic_cast<Horse*>(squares[i]);
        if (h) {
            std::cout << "Horse moved " << h->getOffset()
                <<" meters ahead\n";
        } else {
            // 一團亂；類別一多就更複雜
            std::cout << "Square moved to (" << squares[i]->getOffset()
                << ", " << squares[i]->getOffset() << ")\n";
            std::cout << "Square area is " << squares[i]->area() << '\n';
        }
    }
    // 動態配置的物件洩漏了，應該 delete
    return 0;
}
```

原書列了三個問題：
1. 迴圈要為 `Horse` 寫特別處理，避免呼叫沒意義的 `area()`；每多一個類別，就多一個特例，而且新寫的程式可能忘了加。
2. `move` 對正方形是「往上、往右各移 n 個邊長」，對馬的意思完全不同；`getOffset` 這個名字說不出馬的意圖。
3. `Horse` 不能有意義地代替 `Square`：馬沒有合理的面積，移動方式也不像正方形。

### 4.3 Solution：分開，或用介面

> "Only use inheritance if a derived class is correctly related to its base class and is substitutable in every case." — Ch7 §7.7 Mistake 48 / Solution

![三種類別架構](figs/m048-class-hierarchy.png)

**解法一：分開成兩個類別（Listing 7.12）**。各自有自己的欄位和函式，各自放在自己的容器；兩個都有 `move()` 只是巧合。

```cpp
// 原書 Listing 7.12（節錄類別定義）
class Square {
private:
    double side;
    double offset;
public:
    Square(double side) : side(side), offset(0) {}
    void move(int n) { this->offset += n*side; }
    double getOffset() { return offset; }
    double area() { return side*side; }
};
class Horse {
    double height;
    double position;
public:
    Horse(double height) : height(height), position(0) {}
    void move(int offset) { position += offset; }
    double getPosition() { return position; }
};
```

**解法二：只有純虛擬函式的介面類別（Listing 7.13）**。

> "Focus on semantics (meaning), not grammar (syntax and naming)." — Ch7 §7.7 Mistake 48 / Solution

```cpp
// 原書 Listing 7.13（節錄；註解是筆者加的）
// 只宣告行為的 mix-in 類別
class Moveable {
public:
    virtual void move(int) = 0;
    virtual double getPosition() = 0;
};
class Square : public Moveable {
    // ...（同上，getOffset 改名 getPosition）
};
class Horse : public Moveable {
    // ...（同上）
};
int main() {
    // 這是一堆「會移動的東西」，不要把它們當成正方形和馬
    std::vector<Moveable*> movers;
    movers.push_back(new Square(1));
    movers.push_back(new Horse(15));
    for (int i = 0; i < movers.size(); ++i) {
        movers[i]->move(2);
        std::cout << "Mover moved " << movers[i]->getPosition() << " units \n";
    }
    return 0;
}
```

> 📝 **筆者註記**：
> - **Listing 7.11 和 7.13 的基底都沒有 `virtual` 解構子**。現在只是洩漏（原書在 7.11 的註解承認了），但只要照原書建議補上 `delete squares[i]` 或 `delete movers[i]`，透過基底指標刪除衍生物件就是 UB。g++ 會警告 `deleting object of abstract class type ‘Moveable’ which has non-virtual destructor will cause undefined behavior [-Wdelete-non-virtual-dtor]`，ASan 報 `new-delete-type-mismatch`（4.4）。介面類別第一行就該寫 `virtual ~Moveable() = default;`（[Mistake 57](../ch08/m057-failing-to-use-virtual-destructors-in-polymorphic.md)）。
> - Listing 7.12、7.13 也一樣只 `new` 不 `delete`，原書沒提。用 `std::vector<std::unique_ptr<Moveable>>`，或解法一直接以值存 `std::vector<Square>`。
> - Listing 7.11～7.13 的 `for (int i = 0; i < squares.size(); ++i)` 在 `-Wall -Wextra` 下有 `-Wsign-compare` 警告（`int` 和 `size_t` 比較），用範圍 for 就沒有。
> - 原書寫「Dr. Barbra Liskov」，正確拼法是 **Barbara** Liskov。
> - *(筆者補充)* 真的想重用實作，標準答案是**組合（composition）**：把要重用的東西當成員，自己的函式轉呼叫它。原書本節沒提。

### 4.4 實測

*(筆者補充)* `notes/ch07/code/m048-bad-reuse.cpp`（Listing 7.11，補 `#include`，多印一行馬的 `area()`）：

```text
$ g++ -std=c++20 -Wall -Wextra m048-bad-reuse.cpp -o x && ./x            # g++ 11.4
m048-bad-reuse.cpp:30:23: warning: comparison of integer expressions of different signedness: ‘int’ and ‘std::vector<Square*>::size_type’ {aka ‘long unsigned int’} [-Wsign-compare]
Square moved to (2, 2)
Square area is 1
Horse moved 30 meters ahead
  (absurd inherited Horse::area() = 225)
```

`move(2)` 用身高 15 當邊長，馬「前進 30 公尺」；馬還有 225 的「面積」。

`notes/ch07/code/m048-separate-and-interface.cpp`（解法一以值存放；解法二加 `virtual` 解構子、`override`、`const`、`unique_ptr`）：

```text
$ g++ -std=c++20 -Wall -Wextra m048-separate-and-interface.cpp -o x && ./x    # 零警告
=== 解法一：分離無關類別（Listing 7.12 精神）===
Square moved to (2, 2)
Square area is 1
Horse moved 10 meters ahead
=== 解法二：純虛擬介面 Moveable（Listing 7.13 精神）===
Mover moved 2 units
Mover moved 2 units
```

`notes/ch07/code/m048-slicing.cpp`（筆者補充：Figure 7.1 的切割，和 Listing 7.13 的 `Moveable` 透過基底指標 `delete`）：

```text
$ g++ -std=c++20 -Wall -Wextra m048-slicing.cpp -o x && ./x
sizeof(Person)=48, sizeof(Student)=56
vector<Person>:      Person
vector<unique_ptr>:  Student
$ g++ -std=c++20 -Wall -Wextra -g -fsanitize=address -DDELETE_VIA_BASE m048-slicing.cpp -o x && ./x
m048-slicing.cpp:48:5: warning: deleting object of abstract class type ‘Moveable’ which has non-virtual destructor will cause undefined behavior [-Wdelete-non-virtual-dtor]
==57248==ERROR: AddressSanitizer: new-delete-type-mismatch on 0x504000000050 in thread T0:
```

1. **切割**：`Student` 比 `Person` 多 8 bytes（`gpa`）。放進 `std::vector<Person>` 後，`kind()` 回答 `Person`，Sally 不再是學生；放 `unique_ptr<Person>` 才保住 `Student`。
2. **沒有 virtual 解構子**：編譯器先警告，ASan 執行時抓到型別不符的 `delete`。

---

## 5. 名詞表

| 名詞 | 意思 |
| --- | --- |
| is-a | 「是一種」；public 繼承應該表達的關係 |
| has-a | 「有一個」；組合，用成員表達 |
| LSP（Liskov 替換原則） | 需要基底物件的地方，放衍生物件也要正確 |
| 多型（polymorphism） | 透過基底指標呼叫 `virtual` 函式，執行時決定版本 |
| 切割（slicing） | 衍生物件以值複製到基底型別時，衍生部分被丟掉 |
| 純虛擬函式（pure virtual） | `virtual f() = 0;`，沒有實作，衍生類別一定要提供 |
| 介面類別（interface-like class） | 只有純虛擬函式（加 virtual 解構子）的類別 |
| `dynamic_cast` | 執行時檢查型別的轉型；在迴圈裡挑類型通常是壞味道 |

---

## 6. 重點整理

**原書 Recommendations**
- 繼承的主要動機應該是多型。
- 沒有多型，繼承就退化成只是重用程式碼。
- 為了重用程式碼而繼承，寫起來、讀起來都彆扭。
- 把為了重用而繼承的類別分開，各自用合適的方式寫函式。

**筆者實務補充**
- 想重用實作就用組合；想一起處理某種行為就用介面；兩個都不需要就分開。
- 有 `virtual` 函式的基底一定要有 `virtual` 解構子；原書的 Listing 7.11、7.13 都漏了。
- 多型物件放容器用 `std::vector<std::unique_ptr<Base>>`，不要以值放（會切割），也不要放裸指標（會洩漏）。
- 俗話：馬會跑、正方形會移動，不代表馬是一種正方形。

- **See also**：[Mistake 45](m045-not-thinking-of-classes-as-data-types.md)（類別是資料型別）、[Mistake 50](m050-failing-to-maintain-the-is-a-relationship.md)（排繼承階層的經典難題）、[Mistake 59](../ch08/m059-attempting-to-use-polymorphic-array-elements.md)（多型陣列元素會出大事）、[Mistake 57](../ch08/m057-failing-to-use-virtual-destructors-in-polymorphic.md)（virtual 解構子）。
- **所以呢**：下一篇 [Mistake 49](m049-overusing-default-constructors.md)：預設建構子用太多，會產生「還沒準備好」的物件。
