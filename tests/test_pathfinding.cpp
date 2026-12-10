#include "../src/map_loader.hpp"
#include "../src/pathfinding.hpp"
#include "test_runner.hpp"

namespace {

void test_straight_shortest_path() {
    const std::string raw = R"(
MAX_TURNS=10
INITIAL_SLA=100
AP_PER_TURN=3

GRID
######
E.S.V#
######

WAVES
TURN 1 LATERAL 0 1
)";
    const auto loaded = rootlock::load_map_from_string(raw);
    ASSERT_TRUE(loaded.state.has_value());

    const rootlock::Threat lateral{1, rootlock::ThreatKind::Lateral, rootlock::Position{0, 1}, 0};
    const auto step = rootlock::choose_threat_next_step(*loaded.state, lateral);
    ASSERT_TRUE(step.has_value());
    ASSERT_EQ(*step, (rootlock::Position{1, 1}));
}

void test_reroute_around_dropped_link() {
    const std::string raw = R"(
MAX_TURNS=10
INITIAL_SLA=100
AP_PER_TURN=3

GRID
########
#......#
#ExS..V#
#......#
########

WAVES
TURN 1 LATERAL 1 2
)";
    const auto loaded = rootlock::load_map_from_string(raw);
    ASSERT_TRUE(loaded.state.has_value());

    // Direct right tile (2, 2) is DroppedLink ('x'); tie-break prefers Up (1, 1) over Down (1, 3).
    const rootlock::Threat lateral{1, rootlock::ThreatKind::Lateral, rootlock::Position{1, 2}, 0};
    const auto step = rootlock::choose_threat_next_step(*loaded.state, lateral);
    ASSERT_TRUE(step.has_value());
    ASSERT_EQ(*step, (rootlock::Position{1, 1}));
}

void test_scanner_lured_by_honeypot_but_lateral_ignores_it() {
    const std::string raw = R"(
MAX_TURNS=10
INITIAL_SLA=100
AP_PER_TURN=3

GRID
#######
#.H...#
E.R.SV#
#.....#
#######

WAVES
TURN 1 SCANNER 0 2
)";
    const auto loaded = rootlock::load_map_from_string(raw);
    ASSERT_TRUE(loaded.state.has_value());

    // Scanner at (1, 2) is distance 2 from Honeypot at (2, 1) and must step toward it.
    const rootlock::Threat scanner{1, rootlock::ThreatKind::Scanner, rootlock::Position{1, 2}, 0};
    const auto scanner_step = rootlock::choose_threat_next_step(*loaded.state, scanner);
    ASSERT_TRUE(scanner_step.has_value());
    ASSERT_EQ(*scanner_step, (rootlock::Position{1, 1}));

    // Lateral at (1, 2) ignores the Honeypot and advances straight toward the Vault at (5, 2).
    const rootlock::Threat lateral{2, rootlock::ThreatKind::Lateral, rootlock::Position{1, 2}, 0};
    const auto lateral_step = rootlock::choose_threat_next_step(*loaded.state, lateral);
    ASSERT_TRUE(lateral_step.has_value());
    ASSERT_EQ(*lateral_step, (rootlock::Position{2, 2}));
}

void test_surrounded_threat_returns_nullopt() {
    const std::string raw = R"(
MAX_TURNS=10
INITIAL_SLA=100
AP_PER_TURN=3

GRID
######
ExS.V#
#x####

WAVES
TURN 1 LATERAL 0 1
)";
    const auto loaded = rootlock::load_map_from_string(raw);
    ASSERT_TRUE(loaded.state.has_value());

    const rootlock::Threat lateral{1, rootlock::ThreatKind::Lateral, rootlock::Position{0, 1}, 0};
    const auto step = rootlock::choose_threat_next_step(*loaded.state, lateral);
    ASSERT_TRUE(!step.has_value());
}

void test_exfil_targets_nearest_entry() {
    const std::string raw = R"(
MAX_TURNS=10
INITIAL_SLA=100
AP_PER_TURN=3

GRID
######
E.S.V#
######

WAVES
TURN 1 SCANNER 0 1
)";
    const auto loaded = rootlock::load_map_from_string(raw);
    ASSERT_TRUE(loaded.state.has_value());

    const rootlock::Threat exfil{1, rootlock::ThreatKind::Exfil, rootlock::Position{2, 1}, 0};
    const auto step = rootlock::choose_threat_next_step(*loaded.state, exfil);
    ASSERT_TRUE(step.has_value());
    ASSERT_EQ(*step, (rootlock::Position{1, 1}));
}

} // namespace

void run_pathfinding_tests() {
    test_straight_shortest_path();
    test_reroute_around_dropped_link();
    test_scanner_lured_by_honeypot_but_lateral_ignores_it();
    test_surrounded_threat_returns_nullopt();
    test_exfil_targets_nearest_entry();
}