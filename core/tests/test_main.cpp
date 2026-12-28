#include <iostream>

int g_test_failures = 0;

void RunAllCoreTests();

int main() {
    RunAllCoreTests();
    if (g_test_failures == 0) {
        std::cout << "All core tests passed\n";
        return 0;
    }
    std::cerr << g_test_failures << " core test check(s) failed\n";
    return 1;
}
