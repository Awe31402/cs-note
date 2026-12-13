// 原書 Listing 4.6 的補零做法，換幾個 GPA 試試
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

std::string book_way(double gpa) {
    std::stringstream str;
    str << gpa;
    std::string gpa_str(str.str());
    str.str("");
    str << gpa_str << std::setw(4 - gpa_str.size()) << std::setfill('0') << "";
    return str.str();
}

int main() {
    for (double g : {3.3, 3.85, 3.5, 4.0, 2.0})
        std::cout << g << " -> \"" << book_way(g) << "\"\n";
}
