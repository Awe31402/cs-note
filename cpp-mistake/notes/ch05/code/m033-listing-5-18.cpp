// 原書 Listing 5.18（原樣，只加 #include）
#include <cstring>
#include <iostream>

int freq(const char* s, char k) {
    int count = 0;
    int len = strlen(s);
    for (int i = 0; i < len; ++i)
        if (s[i] == k)
            ++count;
    return count;
}

char* concat(const char* lhs, const char* rhs) {
    char* buffer = new char[strlen(lhs) +
        strlen(rhs) + 1];
    strcpy(buffer, lhs);
    strcat(buffer, rhs);
    return buffer;
}

int main() {
    const char* msg = "Hello, world";
    char letter = 'l';
    std::cout << letter << " occurs " << freq(msg, letter) << " times\n";
    const char* msg2 = ", come on in!";
    std::cout << concat(msg, msg2) << '\n';
    delete [] msg;
}
