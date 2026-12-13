// Mistake 28：NULL vs 0 vs nullptr
// -DBOOK55   : 原書 Listing 5.5 的兩個呼叫
// -DNULL_INT : 把 NULL 換成 0（有些實作就是這樣定義）
// -DNULL_VOID: 把 NULL 換成 ((void*)0)（C 的寫法，原書引用的定義）
// -DINT_OVL  : 多一個 compute(int)，看 NULL 跑去哪
#include <cstddef>
#include <iostream>
#include <type_traits>

#if defined(NULL_INT)
#undef NULL
#define NULL 0
#elif defined(NULL_VOID)
#undef NULL
#define NULL ((void*)0)
#endif

const char* compute(long)  { return "compute(long)"; }
const char* compute(long*) { return "compute(long*)"; }
#ifdef INT_OVL
const char* compute(int)   { return "compute(int)"; }
#endif

int main() {
    std::cout << "sizeof(NULL) = " << sizeof(NULL) << '\n';
    std::cout << "NULL 是 long？ " << std::is_same_v<decltype(NULL), long> << '\n';
    std::cout << "NULL 是 int？  " << std::is_same_v<decltype(NULL), int> << '\n';
#ifdef BOOK55
    long x = NULL;
    std::cout << "compute(x)    -> " << compute(x) << '\n';
    std::cout << "compute(NULL) -> " << compute(NULL) << '\n';
#endif
    std::cout << "compute(0L)   -> " << compute(0L) << '\n';
    std::cout << "compute((long*)NULL) -> " << compute((long*)NULL) << '\n';
    std::cout << "compute(nullptr)     -> " << compute(nullptr) << '\n';
    std::cout << "decltype(nullptr) 是 std::nullptr_t？ "
              << std::is_same_v<decltype(nullptr), std::nullptr_t> << '\n';
    return 0;
}
