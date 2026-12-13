// 原書 Listing 5.16（原樣，只加 #include）
#include <charconv>
#include <iostream>
#include <stdexcept>
#include <string>

int main() {
    std::cout << "Enter your age: ";
    std::string input;
    std::cin >> input;
    int age;

    // C++11
    try {
        age = std::stoi(input);
    } catch (const std::invalid_argument& e) {
        std::cout << "stoi: Invalid input\n";
        return 1;
    }
    std::cout << "On your next birthday, you will be " << age + 1 << " years old\n";

    // C++17
    auto result = std::from_chars(input.data(), input.data() + input.size(), age);
    if (result.ec != std::errc()) {
        std::cout << "from_chars: Invalid input\n";
        return 1;
    }
    std::cout << "On your next birthday, you will be " << age + 1 << " years old\n";
    return 0;
}
