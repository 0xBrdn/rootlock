#include "../src/map_loader.hpp"
#include "test_runner.hpp"

namespace {

void test_load_valid_perimeter_map() {
    const auto result = rootlock::load_map_from_file("maps/01_perimeter_breach.map");
    ASSERT_TRUE(result.state.has_value());

    const auto &state = *result.state;
    ASSERT_EQ(state.max_turns, 15);
    ASSERT_EQ(state.sla, 100);
    ASSERT_EQ(state.ap_per_turn, 3);
    ASSERT_EQ(state.grid.width, 16);
    ASSERT_EQ(state.grid.height, 9);
    ASSERT_EQ(state.servers.size(), 2u);
    ASSERT_EQ(state.waves.size(), 5u);
    ASSERT_TRUE(state.grid.at(rootlock::Position{14, 4}) == rootlock::TileKind::Vault);
}

void test_reject_missing_vault() {
    const std::string raw = R"(
MAX_TURNS=10
INITIAL_SLA=100
AP_PER_TURN=3

GRID
#####
E.S.#
#####

WAVES
TURN 1 SCANNER 0 1
)";
    const auto result = rootlock::load_map_from_string(raw);
    ASSERT_TRUE(!result.state.has_value());
    ASSERT_TRUE(!result.error.empty());
}

void test_reject_ragged_grid() {
    const std::string raw = R"(
MAX_TURNS=10
INITIAL_SLA=100
AP_PER_TURN=3

GRID
######
E.S.V#
####

WAVES
TURN 1 SCANNER 0 1
)";
    const auto result = rootlock::load_map_from_string(raw);
    ASSERT_TRUE(!result.state.has_value());
}

void test_reject_wave_not_on_entry() {
    const std::string raw = R"(
MAX_TURNS=10
INITIAL_SLA=100
AP_PER_TURN=3

GRID
######
E.S.V#
######

WAVES
TURN 1 LATERAL 2 1
)";
    const auto result = rootlock::load_map_from_string(raw);
    ASSERT_TRUE(!result.state.has_value());
}

} // namespace

void run_map_loader_tests() {
    test_load_valid_perimeter_map();
    test_reject_missing_vault();
    test_reject_ragged_grid();
    test_reject_wave_not_on_entry();
}