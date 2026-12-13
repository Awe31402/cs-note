// Mistake 31：C 式轉型的其他陷阱（筆者補充）
// -DGLOBAL_CONST : 改一個放在唯讀區的全域 const 陣列
// -DREAD_N       : (D*) 轉一個 B 物件，再讀 d->n
#include <cstring>
#include <iostream>

struct B { virtual int compute() { return 0; } virtual ~B() = default; };
struct D : public B { int n = 42; int compute() override { return n; } };

const char g_msg[] = "Hello, world";

int main() {
    // 1. 位元組順序：0x2A2A2A2A 四個位元組一樣，看不出來
    int n = 0x41424344;               // 'A' 'B' 'C' 'D'
    const char* c = reinterpret_cast<const char*>(&n);
    std::cout << "0x41424344 的位元組：";
    for (std::size_t i = 0; i < sizeof n; ++i) std::cout << c[i];
    std::cout << '\n';

    // 2. static_cast 的常見用途
    double gpa = 3.99;
    std::cout << "static_cast<int>(3.99) = " << static_cast<int>(gpa) << '\n';

    // 3. 要看位元組，C++20 有 std::bit_cast；舊的安全寫法是 memcpy
    float f = 1.0f;
    unsigned u;
    std::memcpy(&u, &f, sizeof u);
    std::cout << std::hex << "1.0f 的位元 = 0x" << u << std::dec << '\n';

#ifdef GLOBAL_CONST
    char* p = const_cast<char*>(g_msg);
    p[1] = 'a';                        // g_msg 在 .rodata：寫入就當掉
    std::cout << g_msg << '\n';
#endif

#ifdef READ_N
    B* b = new B();
    D* d = (D*)b;
    std::cout << "d->n = " << d->n << '\n';   // B 物件沒有 n：讀到別的記憶體
    delete b;
#endif
    return 0;
}
