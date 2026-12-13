// 原書 Listing 4.4 原樣（加上 include）
#include <iostream>
enum class Traffic {
    Green,
    Yellow,
    Red
};
enum class Paint {
    Gray,
    Black,
    White,
    Red,
    Blue,
    Yellow,
    Green
};
int main() {
    auto color = Traffic::Yellow;
    switch (color) {
    case Traffic::Red:
        std::cout << "we have a red light\n";
        break;
    case Traffic::Yellow:
        std::cout << "we have a yellow light\n";
        break;
    case Traffic::Green:
    default:
        std::cout << "we have a green light\n";
        break;
    };
    Paint can = Paint::Blue;
    switch (can) {
    case Paint::Red:
        std::cout << "we have a red cube\n";
        break;
    case Paint::Yellow:
        std::cout << "we have a blue cube\n";
        break;
    case Paint::White:
        [[fallthrough]];
    default:
        std::cout << "we have a white cube\n";
        break;
    };
    return 0;
}
