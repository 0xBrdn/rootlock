#include "test_runner.hpp"

#include <iostream>

int main() {
    run_map_loader_tests();
    std::cout << "All tests passed.\n";
    return 0;
}