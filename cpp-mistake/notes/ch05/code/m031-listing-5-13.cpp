// 原書 Listing 5.13（原樣，只加 #include；-DSTATIC_PTR 打開被註解掉的那行）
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
    char* p = const_cast<char*>(msg);
    *(p+1) = 'a';
    std::cout << msg << '\n';

    int n = 0x2A2A2A2A;
    char* c = reinterpret_cast<char*>(&n);
    for (int i = 0; i < sizeof(int); ++i)
        std::cout << *(c+i);
    std::cout << '\n';

#ifdef STATIC_PTR
    std::cout << static_cast<double*>(msg) << '\n';
#endif
    std::cout << static_cast<double>(n) << '\n';

    B* b = new B();
    D* d = dynamic_cast<D*>(b);
    if (d)
        std::cout << d->compute() << '\n';
    else
        std::cout << "incompatible downcast\n";

    return 0;
}
