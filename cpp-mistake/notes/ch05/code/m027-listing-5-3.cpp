// 原書 Listing 5.3（原樣，只加 #include）
#include <iostream>

#define PI 3.1415927
#define SQUARE(n) n * n
#define FOR(a, b) for (i = a; i < b; ++i);
#define FALSE 0
#define TRUE !FALSE

int main() {
    int n = 3;
    std::cout << SQUARE(n) << '\n';
    std::cout << SQUARE(n + (n - 1)) << '\n';
    std::cout << SQUARE(++n) << '\n';

    int i;
    FOR(0, 10)
        std::cout << i << '\n';

    int truth = FALSE;
    ++truth;
    ++truth;

    if (truth == FALSE)
        std::cout << "smooth\n";
    else
        std::cout << "dismay\n";
    return 0;
}
