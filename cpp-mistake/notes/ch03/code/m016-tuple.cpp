// struct vs std::tuple：寫起來、用起來、型別安全
#include <iostream>
#include <string>
#include <tuple>
#include <type_traits>

// 原書 Listing 3.14 的 struct（有自訂建構子）
struct StudentS1 {
    std::string name;
    int age;
    double gpa;
    StudentS1(const std::string& n, int a, double g) : name(n), age(a), gpa(g) {}
};
// 筆者：aggregate 根本不用寫建構子
struct StudentS2 {
    std::string name;
    int age;
    double gpa;
};

// 原書 Listing 3.15
using Student  = std::tuple<std::string, int, double>;
using Employee = std::tuple<std::string, int, double>;   // 原書警告：跟 Student 是同一個型別

void enroll(const Student& s) { std::cout << "enroll " << std::get<0>(s) << '\n'; }
#ifdef OVERLOAD
void enroll(const Employee& e) { std::cout << "hire " << std::get<0>(e) << '\n'; }   // 重複定義
#endif

// 回傳多個值
std::tuple<int, int> divmod(int a, int b) { return {a / b, a % b}; }

int main() {
    StudentS1 s1("Susan", 23, 3.85);
    StudentS2 s2{"Susan", 23, 3.85};
    StudentS2 s3{.name = "Susan", .age = 23, .gpa = 3.85};   // C++20
    Student t("Susan", 23, 3.85);
    std::cout << "struct: " << s1.name << ' ' << s2.age << ' ' << s3.gpa << '\n';
    std::cout << "tuple : " << std::get<0>(t) << ' ' << std::get<1>(t) << ' ' << std::get<2>(t) << '\n';
    std::cout << "tuple : " << std::get<std::string>(t) << "（C++14：用型別取）\n";

    std::cout << std::boolalpha << "Student 和 Employee 同型別？" << std::is_same_v<Student, Employee> << '\n';
    Employee boss("Bob", 50, 0.0);
    enroll(boss);                                             // 編譯器不擋：老闆被註冊成學生

    std::cout << "sizeof(StudentS2)=" << sizeof(StudentS2) << " sizeof(Student tuple)=" << sizeof(Student) << '\n';

    auto [q, r] = divmod(17, 5);
    std::cout << "divmod(17, 5) = " << q << ", " << r << '\n';

#ifdef WRONG_INDEX
    int gpa = std::get<1>(t);   // 想拿 gpa（index 2），寫成 1：拿到 age，編譯器不吭聲
    std::cout << "gpa?=" << gpa << '\n';
#endif
#ifdef OUT_OF_RANGE
    std::get<3>(t);             // 超出範圍：編譯錯誤
#endif
}
