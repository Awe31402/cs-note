#include <iostream>
#include <stdexcept>
#include <string>

// ============================================================================
// 1. 原書 Listing 7.2（補上標頭檔與 try/catch，保留原書結構以便觀察細節）
// ============================================================================
struct BookPerson {
    int age;
    std::string name;
    // 注意：成員宣告順序是 age 在前、name 在後，以下初始化清單會觸發 -Wreorder，
    // 且 age(setAge(a)) 會在成員初始化階段就呼叫非靜態成員函式並將 age 賦值兩次
    BookPerson(std::string n, int a) : name(n), age(setAge(a)) {}
    int setAge(int);
};

int BookPerson::setAge(int a) {
    if (a < 0)
        throw std::out_of_range("age must be non-negative");
    age = a;
    return age;
}

// ============================================================================
// 2. 筆者改良版：private 封裝 + 獨立靜態驗證函式（避開 UB、消除雙重賦值與 -Wreorder）
// ============================================================================
class SafePerson {
private:
    int age;
    std::string name;

    // 靜態驗證函式不依賴未初始化的 this，完全沒有建構期 UB 風險
    static int validateAge(int a) {
        if (a < 0) {
            throw std::out_of_range("age must be non-negative");
        }
        return a;
    }

    static std::string validateName(std::string n) {
        if (n.empty()) {
            throw std::invalid_argument("name must not be empty");
        }
        return n;
    }

public:
    // 依成員宣告順序初始化（age -> name），且每個欄位只初始化一次
    SafePerson(std::string n, int a)
        : age(validateAge(a)), name(validateName(std::move(n))) {}

    void setAge(int a) { age = validateAge(a); }
    int getAge() const { return age; }
    const std::string& getName() const { return name; }
};

int main() {
    std::cout << "=== 1. 原書 Listing 7.2（BookPerson）===\n";
    BookPerson annie("Annette", 25);
    std::cout << "建立成功：" << annie.name << ", age=" << annie.age << '\n';

    try {
        BookPerson floyd("Floyd", -1);
        std::cout << floyd.name << '\n';
    } catch (const std::out_of_range& e) {
        std::cout << "捕獲例外（Floyd）：" << e.what() << '\n';
    }

    // 原書使用 struct（預設 public），外部仍可直接繞過 setAge 破壞不變式
    annie.age = -99;
    std::cout << "⚠ struct 欄位預設 public，外部可直接寫壞：annie.age="
              << annie.age << '\n';

    std::cout << "\n=== 2. 改良版（SafePerson：private + static validate）===\n";
    SafePerson bob("Bob", 30);
    std::cout << "建立成功：" << bob.getName() << ", age=" << bob.getAge()
              << '\n';

    try {
        SafePerson bad("Floyd", -1);
        std::cout << bad.getName() << '\n';
    } catch (const std::out_of_range& e) {
        std::cout << "建構期攔截：" << e.what() << '\n';
    }

    try {
        bob.setAge(-5);
    } catch (const std::out_of_range& e) {
        std::cout << "修改期攔截：" << e.what() << '\n';
    }
    std::cout << "攔截後狀態仍完整：" << bob.getName()
              << ", age=" << bob.getAge() << '\n';
    return 0;
}
