// 正確示範：以成員初始化串列搭配私有驗證函式確保所有成員都有效初始化（原書 Listing 8.23，補上標頭檔與效能對照）
#include <iostream>
#include <stdexcept>
#include <string>

// 輔助觀察類別：驗證「建構子本體指定」vs「成員初始化串列」的建構/指定次數差異
class TrackedString {
    std::string data;
public:
    TrackedString() { std::cout << "  [TrackedString] 預設建構\n"; }
    TrackedString(const std::string& s) : data(s) {
        std::cout << "  [TrackedString] 直接建構(\"" << data << "\")\n";
    }
    TrackedString& operator=(const std::string& s) {
        data = s;
        std::cout << "  [TrackedString] 指定運算子(\"" << data << "\")\n";
        return *this;
    }
    const std::string& str() const { return data; }
};

class AssignInBody {
    TrackedString name;
public:
    explicit AssignInBody(const std::string& n) { name = n; }
};

class InitInList {
    TrackedString name;
public:
    explicit InitInList(const std::string& n) : name(n) {}
};

// 原書 Listing 8.23：強制所有成員在初始化串列中完成初始化與驗證
class Person {
private:
    std::string name;
    int age;
    // 私有靜態驗證函式：將欄位規則局部化，不合法即拋出例外阻止建立無效物件
    static int validateAge(int age) {
        if (age < 0)
            throw std::invalid_argument("negative age");
        return age;
    }
public:
    Person(const std::string& name, int age)
        : name(name), age(validateAge(age)) {}
    friend std::ostream& operator<<(std::ostream&, const Person&);
};

std::ostream& operator<<(std::ostream& o, const Person& p) {
    o << p.name << " is " << p.age << " years old";
    return o;
}

int main() {
    std::cout << "=== 1. 原書 Listing 8.23：合法參數 ===\n";
    Person joey("Joey", 27);
    std::cout << joey << '\n';

    std::cout << "=== 2. 驗證函式攔截無效參數（維護類別不變式）===\n";
    try {
        Person invalid("Ghost", -5);
        std::cout << invalid << '\n';
    } catch (const std::invalid_argument& e) {
        std::cout << "捕捉到例外：" << e.what() << '\n';
    }

    std::cout << "=== 3. 效能對照：本體指定（2 步）vs 初始化串列（1 步）===\n";
    std::cout << "建構子本體指定：\n";
    AssignInBody a("Alice");
    std::cout << "成員初始化串列：\n";
    InitInList b("Alice");
    return 0;
}
