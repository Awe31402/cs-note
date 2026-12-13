// 對應原書 Listing 10.10（裸指標）、Listing 10.12（boost::scoped_ptr）與 Modern C++ std::unique_ptr（Ch10 §10.6 Mistake 78）
#include <boost/scoped_ptr.hpp>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

struct Student {
    std::string name;
    double gpa;
    // 修正原書 Listing 10.10-10.12 將 gpa 初始化成 0 的筆誤，改為 gpa(gpa)
    Student(const std::string& name, double gpa) : name(name), gpa(gpa) {
        if (gpa < 0)
            throw std::invalid_argument("gpa is negative");
        std::cout << "  +Student(" << name << ", " << this->gpa << ")\n";
    }
    ~Student() {
        std::cout << "  ~Student(" << name << ")\n";
    }
};

void demoRawPointers() {
    std::cout << "=== 1. 裸指標（Listing 10.10 模式：正常與例外路徑重複清理）===\n";
    Student* sammy = nullptr;
    Student* ginny = nullptr;
    Student* gene = nullptr;
    try {
        sammy = new Student("Samuel", 3.75);
        ginny = new Student("Virginia", 3.8);
        gene = new Student("Eugene", -1);
    } catch (const std::invalid_argument& ex) {
        std::cout << "  exception caught: " << ex.what() << '\n';
        // 錯誤路徑必須手動釋放（註：delete nullptr 本身是安全空操作）
        delete sammy;
        delete ginny;
        delete gene;
        return;
    }
    // 正常路徑又得重複寫一次釋放程式碼
    delete sammy;
    delete ginny;
    delete gene;
}

void demoBoostScopedPtr() {
    std::cout << "\n=== 2. Classic C++ + Boost：boost::scoped_ptr（Listing 10.12）===\n";
    try {
        boost::scoped_ptr<Student> sammy(new Student("Samuel", 3.75));
        boost::scoped_ptr<Student> ginny(new Student("Virginia", 3.8));
        // Eugene 建構失敗拋例外時，堆疊展開依反序自動解構 ginny 與 sammy
        boost::scoped_ptr<Student> gene(new Student("Eugene", -1));
    } catch (const std::invalid_argument& ex) {
        std::cout << "  exception caught: " << ex.what() << '\n';
    }
}

void demoUniquePtr() {
    std::cout << "\n=== 3. Modern C++：std::unique_ptr + std::make_unique ===\n";
    try {
        auto sammy = std::make_unique<Student>("Samuel", 3.75);
        auto ginny = std::make_unique<Student>("Virginia", 3.8);
        // 明確使用 std::move 轉移獨佔所有權（呼叫移動建構子）
        std::unique_ptr<Student> movedSammy = std::move(sammy);
        std::cout << "  sammy after move is " << (sammy ? "non-null" : "nullptr") << '\n';
        auto gene = std::make_unique<Student>("Eugene", -1);
    } catch (const std::invalid_argument& ex) {
        std::cout << "  exception caught: " << ex.what() << '\n';
    }
}

int main() {
    demoRawPointers();
    demoBoostScopedPtr();
    demoUniquePtr();
    return 0;
}
