#include "test_runner.hpp"

#include <iostream>

int main() {
    run_map_loader_tests();
    run_pathfinding_tests();
    run_actions_tests();
    run_simulation_tests();
    std::cout << "All tests passed.\n";
    return 0;
}