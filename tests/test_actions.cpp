#include "../src/actions.hpp"
#include "../src/map_loader.hpp"
#include "test_runner.hpp"

namespace {

void test_drop_and_restore_link() {
    auto loaded = rootlock::load_map_from_file("maps/01_perimeter_breach.map");
    ASSERT_TRUE(loaded.state.has_value());
    auto &state = *loaded.state;

    const auto res1 = rootlock::execute_command(state, "drop 1 2");
    ASSERT_TRUE(res1.status == rootlock::ActionStatus::Executed);
    ASSERT_EQ(state.ap, 2);
    ASSERT_TRUE(state.grid.at(rootlock::Position{1, 2}) == rootlock::TileKind::DroppedLink);

    const auto res2 = rootlock::execute_command(state, "drop 1 2");
    ASSERT_TRUE(res2.status == rootlock::ActionStatus::Executed);
    ASSERT_EQ(state.ap, 1);
    ASSERT_TRUE(state.grid.at(rootlock::Position{1, 2}) == rootlock::TileKind::Link);
}

void test_isolate_and_restore_server() {
    auto loaded = rootlock::load_map_from_file("maps/01_perimeter_breach.map");
    ASSERT_TRUE(loaded.state.has_value());
    auto &state = *loaded.state;

    const auto res1 = rootlock::execute_command(state, "isolate 7 2");
    ASSERT_TRUE(res1.status == rootlock::ActionStatus::Executed);
    ASSERT_TRUE(state.grid.at(rootlock::Position{7, 2}) == rootlock::TileKind::Isolated);

    const auto res2 = rootlock::execute_command(state, "isolate 7 2");
    ASSERT_TRUE(res2.status == rootlock::ActionStatus::Executed);
    ASSERT_TRUE(state.grid.at(rootlock::Position{7, 2}) == rootlock::TileKind::Server);
}

void test_honeypot_limit_and_ap_validation() {
    auto loaded = rootlock::load_map_from_file("maps/01_perimeter_breach.map");
    ASSERT_TRUE(loaded.state.has_value());
    auto &state = *loaded.state;
    state.ap = 10;

    ASSERT_TRUE(rootlock::execute_command(state, "honeypot 1 2").status ==
                rootlock::ActionStatus::Executed);
    ASSERT_TRUE(rootlock::execute_command(state, "honeypot 2 2").status ==
                rootlock::ActionStatus::Executed);
    ASSERT_TRUE(rootlock::execute_command(state, "honeypot 1 6").status ==
                rootlock::ActionStatus::Invalid);
    ASSERT_EQ(state.ap, 6);
}

void test_out_of_bounds_rejects_without_spending_ap() {
    auto loaded = rootlock::load_map_from_file("maps/01_perimeter_breach.map");
    ASSERT_TRUE(loaded.state.has_value());
    auto &state = *loaded.state;

    const auto res = rootlock::execute_command(state, "drop 99 99");
    ASSERT_TRUE(res.status == rootlock::ActionStatus::Invalid);
    ASSERT_EQ(state.ap, 3);
}

void test_patch_purges_adjacent_threat_and_cures_server() {
    auto loaded = rootlock::load_map_from_file("maps/01_perimeter_breach.map");
    ASSERT_TRUE(loaded.state.has_value());
    auto &state = *loaded.state;

    state.threats.push_back(
        rootlock::Threat{1, rootlock::ThreatKind::Scanner, rootlock::Position{7, 2}, 0});
    state.servers[0].infection_turns = 1;

    const auto res = rootlock::execute_command(state, "patch 6 2");
    ASSERT_TRUE(res.status == rootlock::ActionStatus::Executed);
    ASSERT_EQ(state.ap, 1);
    ASSERT_TRUE(state.threats.empty());
    ASSERT_EQ(state.servers[0].infection_turns, 0);
}

} // namespace

void run_actions_tests() {
    test_drop_and_restore_link();
    test_isolate_and_restore_server();
    test_honeypot_limit_and_ap_validation();
    test_out_of_bounds_rejects_without_spending_ap();
    test_patch_purges_adjacent_threat_and_cures_server();
}