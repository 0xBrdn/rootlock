#pragma once

#include <cstdlib>
#include <iostream>
#include <string>

#define ASSERT_TRUE(cond)                                                                          \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__ << " -> " << #cond << "\n";      \
            std::exit(1);                                                                          \
        }                                                                                          \
    } while (false)

#define ASSERT_EQ(actual, expected)                                                                \
    do {                                                                                           \
        const auto& a_val = (actual);                                                              \
        const auto& e_val = (expected);                                                            \
        if (!(a_val == e_val)) {                                                                   \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__ << " -> " << #actual             \
                      << " != " << #expected << "\n";                                              \
            std::exit(1);                                                                          \
        }                                                                                          \
    } while (false)

void run_map_loader_tests();
void run_pathfinding_tests();
void run_actions_tests();
void run_simulation_tests();