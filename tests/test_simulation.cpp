#include "../src/actions.hpp"
#include "../src/map_loader.hpp"
#include "../src/simulation.hpp"
#include "test_runner.hpp"

namespace {

void test_corridor_congestion_survives_max_turns() {
    auto loaded = rootlock::load_map_from_file("maps/01_perimeter_breach.map");
    ASSERT_TRUE(loaded.state.has_value());
    auto &state = *loaded.state;

    while (state.outcome == rootlock::Outcome::Ongoing) {
        rootlock::step_simulation(state);
    }

    ASSERT_TRUE(state.outcome == rootlock::Outcome::Victory);
}

void test_uncontained_lateral_breaches_vault() {
    const std::string raw = R"(
MAX_TURNS=10
INITIAL_SLA=100
AP_PER_TURN=3

GRID
#######
E.S..V#
#######

WAVES
TURN 1 LATERAL 0 1
)";
    auto loaded = rootlock::load_map_from_string(raw);
    ASSERT_TRUE(loaded.state.has_value());
    auto &state = *loaded.state;

    while (state.outcome == rootlock::Outcome::Ongoing) {
        rootlock::step_simulation(state);
    }

    ASSERT_TRUE(state.outcome == rootlock::Outcome::DefeatVaultBreached);
}

void test_over_isolation_collapses_sla() {
    auto loaded = rootlock::load_map_from_file("maps/01_perimeter_breach.map");
    ASSERT_TRUE(loaded.state.has_value());
    auto &state = *loaded.state;

    // Isolating both servers drops SLA by 20% every turn until 0%.
    ASSERT_TRUE(rootlock::execute_command(state, "isolate 7 2").status ==
                rootlock::ActionStatus::Executed);
    ASSERT_TRUE(rootlock::execute_command(state, "isolate 7 6").status ==
                rootlock::ActionStatus::Executed);

    while (state.outcome == rootlock::Outcome::Ongoing) {
        rootlock::step_simulation(state);
    }

    ASSERT_TRUE(state.outcome == rootlock::Outcome::DefeatSlaCollapsed);
    ASSERT_EQ(state.sla, 0);
}

void test_server_infection_spawns_exfil_and_escapes() {
    const std::string raw = R"(
MAX_TURNS=10
INITIAL_SLA=100
AP_PER_TURN=3

GRID
#######
E.S..V#
#######

WAVES
TURN 1 SCANNER 0 1
)";
    auto loaded = rootlock::load_map_from_string(raw);
    ASSERT_TRUE(loaded.state.has_value());
    auto &state = *loaded.state;

    while (state.outcome == rootlock::Outcome::Ongoing) {
        rootlock::step_simulation(state);
    }

    ASSERT_TRUE(state.outcome == rootlock::Outcome::DefeatExfilEscaped);
}

void test_tactical_containment_achieves_victory() {
    const std::string raw = R"(
MAX_TURNS=5
INITIAL_SLA=100
AP_PER_TURN=3

GRID
########
#......#
E..S..V#
#......#
########

WAVES
TURN 1 SCANNER 0 2
)";
    auto loaded = rootlock::load_map_from_string(raw);
    ASSERT_TRUE(loaded.state.has_value());
    auto &state = *loaded.state;

    // Lure Scanner into a Honeypot at (2, 2), then purge it with patch once stalled.
    ASSERT_TRUE(rootlock::execute_command(state, "honeypot 2 2").status ==
                rootlock::ActionStatus::Executed);
    rootlock::step_simulation(state); // Turn 1: Scanner spawns at (0, 2) and moves to (1, 2)
    rootlock::step_simulation(state); // Turn 2: Scanner steps onto Honeypot at (2, 2) and stalls

    ASSERT_TRUE(rootlock::execute_command(state, "patch 2 2").status ==
                rootlock::ActionStatus::Executed);
    rootlock::step_simulation(state); // Turn 3: No waves left, all threats purged -> Victory

    ASSERT_TRUE(state.outcome == rootlock::Outcome::Victory);
    ASSERT_EQ(state.sla, 100);
}

} // namespace

void run_simulation_tests() {
    test_corridor_congestion_survives_max_turns();
    test_uncontained_lateral_breaches_vault();
    test_over_isolation_collapses_sla();
    test_server_infection_spawns_exfil_and_escapes();
    test_tactical_containment_achieves_victory();
}