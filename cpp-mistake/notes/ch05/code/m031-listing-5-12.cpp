// 原書 Listing 5.12（原樣，只加 #include）
#include <iostream>

struct B {
    virtual int compute() { return 0; }
};
struct D : public B {
    int n;
    D() : n(42) {}
    int compute() { return n; }
};

int main() {
    const char msg[] = "Hello, world";
    char* p = (char*)msg;
    *(p+1) = 'a';
    std::cout << msg << '\n';

    int n = 0x2A2A2A2A;
    char* c = (char*)(&n);
    for (int i = 0; i < sizeof(int); ++i)
        std::cout << *(c+i);
    std::cout << '\n';

    std::cout << *((double*)msg) << '\n';

    B* b = new B();
    D* d = (D*)b;
    std::cout << d->compute() << '\n';

    return 0;
}
