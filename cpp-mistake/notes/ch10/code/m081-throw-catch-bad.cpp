// ⚠ 錯誤示範：對應原書 Ch10 §10.9 Mistake 81（Listing 10.17）
// 註：原書使用 throw()，但 C++20 已移除空動態例外規格，此處改用 noexcept 以在 C++20 編譯實測
#include <cstring>
#include <exception>
#include <iostream>
#include <string>

struct DerivedException : public std::exception {
    static inline int ctor_count = 0;
    static inline int copy_count = 0;
    static inline int dtor_count = 0;

    std::string message;
    DerivedException() : message("DerivedException") { ++ctor_count; }
    DerivedException(const DerivedException& other)
        : std::exception(other), message(other.message) {
        ++copy_count;
    }
    ~DerivedException() noexcept override { ++dtor_count; }
    const char* what() const noexcept override { return message.c_str(); }

    static void reset_counts() { ctor_count = copy_count = dtor_count = 0; }
    static void print_counts(const char* tag) {
        std::cout << "  [" << tag << "] ctor=" << ctor_count
                  << ", copy=" << copy_count << ", dtor=" << dtor_count << '\n';
    }
};

void throw_by_local_pointer() {
    DerivedException de;
    // ⚠ 錯誤：拋出區域物件的位址，函式離開後 de 即被銷毀（懸置指標 / UB）
    throw &de;
}

void throw_by_heap_pointer() {
    // ⚠ 錯誤：拋出堆積配置指標，呼叫端很難確定該不該 delete（極易記憶體洩漏）
    DerivedException* de = new DerivedException();
    throw de;
}

void throw_by_value() {
    DerivedException de;
    throw de;
}

void test_local_ptr() {
    std::cout << "=== 1. 拋出區域物件指標（懸置指標 UB）===\n";
    DerivedException::reset_counts();
    try {
        throw_by_local_pointer();
    } catch (std::exception* ex) {
        // ⚠ UB：ex 指向已解構的區域變數
        std::cout << "  what() = " << ex->what() << '\n';
    }
    DerivedException::print_counts("local_ptr");
}

void test_heap_ptr() {
    std::cout << "=== 2. 拋出堆積物件指標（所有權不明、洩漏）===\n";
    DerivedException::reset_counts();
    try {
        throw_by_heap_pointer();
    } catch (std::exception* ex) {
        std::cout << "  what() = " << ex->what() << '\n';
        // 漏寫 delete ex（若還需要 rethrow 更無法決定誰來 delete）
    }
    DerivedException::print_counts("heap_ptr");
}

void test_catch_by_value() {
    std::cout << "=== 3. 傳值拋出卻「傳值捕捉」（物件切片 + 多一次複製）===\n";
    DerivedException::reset_counts();
    try {
        throw_by_value();
    } catch (std::exception ex) {
        // ⚠ 物件切片：只複製了 std::exception 基底部分，what() 不再多型派發
        std::cout << "  what() = " << ex.what() << '\n';
    }
    DerivedException::print_counts("catch_by_value");
}

int main(int argc, char* argv[]) {
    if (argc > 1 && std::strcmp(argv[1], "local") == 0) {
        test_local_ptr();
    } else if (argc > 1 && std::strcmp(argv[1], "heap") == 0) {
        test_heap_ptr();
    } else if (argc > 1 && std::strcmp(argv[1], "slice") == 0) {
        test_catch_by_value();
    } else {
        // 預設依序執行 heap 與 slice（若要單獨重現懸置指標當機，請傳入參數 local）
        test_heap_ptr();
        test_catch_by_value();
    }
    return 0;
}
