#include <iostream>
#include <cstddef>
#include <cstdint>

struct A {
    char a;
    int b;
    char c;
};

struct B {
    int b;
    char a;
    char c;
};

struct C {
    char a;
    double b;
    int c;
};

struct Empty {};

struct Normal {
    int value;
};

struct Virtual {
    int value;
    virtual void Run() {}
};

#define PRINT_TYPE(T) \
    std::cout << #T \
              << " sizeof=" << sizeof(T) \
              << " alignof=" << alignof(T) \
              << '\n'

int main() {
    PRINT_TYPE(char);
    PRINT_TYPE(int);
    PRINT_TYPE(double);
    PRINT_TYPE(void*);

    PRINT_TYPE(A);
    PRINT_TYPE(B);
    PRINT_TYPE(C);
    PRINT_TYPE(Empty);
    PRINT_TYPE(Normal);
    PRINT_TYPE(Virtual);

    std::cout << "\nA member offsets:\n";
    std::cout << "a: " << offsetof(A, a) << '\n';
    std::cout << "b: " << offsetof(A, b) << '\n';
    std::cout << "c: " << offsetof(A, c) << '\n';

    std::cout << "\nB member offsets:\n";
    std::cout << "a: " << offsetof(B, a) << '\n';
    std::cout << "b: " << offsetof(B, b) << '\n';
    std::cout << "c: " << offsetof(B, c) << '\n';

    std::cout << "\nC member offsets:\n";
    std::cout << "a: " << offsetof(C, a) << '\n';
    std::cout << "b: " << offsetof(C, b) << '\n';
    std::cout << "c: " << offsetof(C, c) << '\n';

    return 0;
}
