// 原書 Listing 5.4（原樣，只加 #include）
#include <iostream>

const double PI = 3.1415927;

template <typename T>
T square(T n) {
    return n * n;
}

int main() {
    int n = 3;
    std::cout << square(n) << '\n';
    std::cout << square(n + (n - 1)) << '\n';
    std::cout << square(++n) << '\n';

    for( int i = 0; i < 10; ++ i)
        std::cout << i << '\n';

    bool truth = false;
    truth = !truth;
    truth = !truth;

    if (truth == false)
        std::cout << "smooth\n";
    else
        std::cout << "dismay\n";
    return 0;
}
