#include "actions.hpp"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace rootlock {
namespace {

constexpr int kCostDrop = 1;
constexpr int kCostIsolate = 1;
constexpr int kCostHoneypot = 2;
constexpr int kCostPatch = 2;
constexpr int kMaxActiveHoneypots = 2;

void append_log(GameState &state, const std::string &entry) {
    state.event_log.push_back(entry);
}

std::string format_pos(Position p) {
    return "(" + std::to_string(p.x) + ", " + std::to_string(p.y) + ")";
}

bool parse_coords(std::istringstream &iss, Position &out_pos) {
    return static_cast<bool>(iss >> out_pos.x >> out_pos.y) && iss.eof();
}

bool is_adjacent_or_same(Position a, Position b) {
    return std::abs(a.x - b.x) + std::abs(a.y - b.y) <= 1;
}

bool has_threat_at(const GameState &state, Position pos) {
    for (const auto &threat : state.threats) {
        if (threat.pos == pos) {
            return true;
        }
    }
    return false;
}

TileKind original_node_kind(const GameState &state, Position pos) {
    for (const auto &server : state.servers) {
        if (server.pos == pos) {
            return TileKind::Server;
        }
    }
    return TileKind::Router;
}

ActionResult handle_drop(GameState &state, Position pos) {
    if (!state.grid.in_bounds(pos)) {
        return {ActionStatus::Invalid, "Coordinates out of grid bounds."};
    }
    if (state.ap < kCostDrop) {
        return {ActionStatus::Invalid, "Insufficient AP for drop (requires 1 AP)."};
    }

    const TileKind current = state.grid.at(pos);
    if (current == TileKind::Link) {
        if (has_threat_at(state, pos)) {
            return {ActionStatus::Invalid, "Cannot drop link while a threat occupies the tile."};
        }
        state.grid.set(pos, TileKind::DroppedLink);
        state.ap -= kCostDrop;
        const std::string msg = "[ACTION] Dropped link at " + format_pos(pos) + ".";
        append_log(state, msg);
        return {ActionStatus::Executed, msg};
    }

    if (current == TileKind::DroppedLink) {
        state.grid.set(pos, TileKind::Link);
        state.ap -= kCostDrop;
        const std::string msg = "[ACTION] Restored link at " + format_pos(pos) + ".";
        append_log(state, msg);
        return {ActionStatus::Executed, msg};
    }

    return {ActionStatus::Invalid, "Drop requires an active (.) or dropped (x) link."};
}

ActionResult handle_isolate(GameState &state, Position pos) {
    if (!state.grid.in_bounds(pos)) {
        return {ActionStatus::Invalid, "Coordinates out of grid bounds."};
    }
    if (state.ap < kCostIsolate) {
        return {ActionStatus::Invalid, "Insufficient AP for isolate (requires 1 AP)."};
    }

    const TileKind current = state.grid.at(pos);
    if (current == TileKind::Router || current == TileKind::Server) {
        if (has_threat_at(state, pos)) {
            return {ActionStatus::Invalid, "Cannot isolate node while occupied by a threat."};
        }
        state.grid.set(pos, TileKind::Isolated);
        state.ap -= kCostIsolate;
        const std::string msg = "[ACTION] Isolated node at " + format_pos(pos) + ".";
        append_log(state, msg);
        return {ActionStatus::Executed, msg};
    }

    if (current == TileKind::Isolated) {
        state.grid.set(pos, original_node_kind(state, pos));
        state.ap -= kCostIsolate;
        const std::string msg = "[ACTION] Restored node at " + format_pos(pos) + ".";
        append_log(state, msg);
        return {ActionStatus::Executed, msg};
    }

    return {ActionStatus::Invalid,
            "Isolate requires a Router (R), Server (S), or Isolated (I) node."};
}

ActionResult handle_honeypot(GameState &state, Position pos) {
    if (!state.grid.in_bounds(pos)) {
        return {ActionStatus::Invalid, "Coordinates out of grid bounds."};
    }
    if (state.ap < kCostHoneypot) {
        return {ActionStatus::Invalid, "Insufficient AP for honeypot (requires 2 AP)."};
    }
    if (static_cast<int>(state.honeypots.size()) >= kMaxActiveHoneypots) {
        return {ActionStatus::Invalid, "Maximum of 2 active honeypots already deployed."};
    }
    if (state.grid.at(pos) != TileKind::Link || has_threat_at(state, pos)) {
        return {ActionStatus::Invalid, "Honeypot requires an unoccupied link (.) tile."};
    }

    state.grid.set(pos, TileKind::Honeypot);
    state.honeypots.push_back(HoneypotState{pos, 1});
    state.ap -= kCostHoneypot;
    const std::string msg = "[ACTION] Deployed honeypot at " + format_pos(pos) + ".";
    append_log(state, msg);
    return {ActionStatus::Executed, msg};
}

ActionResult handle_patch(GameState &state, Position pos) {
    if (!state.grid.in_bounds(pos)) {
        return {ActionStatus::Invalid, "Coordinates out of grid bounds."};
    }
    if (state.ap < kCostPatch) {
        return {ActionStatus::Invalid, "Insufficient AP for patch (requires 2 AP)."};
    }

    int purged_count = 0;
    auto it = std::remove_if(state.threats.begin(), state.threats.end(), [&](const Threat &t) {
        if (is_adjacent_or_same(t.pos, pos)) {
            ++purged_count;
            return true;
        }
        return false;
    });
    state.threats.erase(it, state.threats.end());

    bool cured_server = false;
    for (auto &server : state.servers) {
        if (is_adjacent_or_same(server.pos, pos) && server.infection_turns > 0) {
            server.infection_turns = 0;
            cured_server = true;
        }
    }

    if (purged_count == 0 && !cured_server) {
        return {ActionStatus::Invalid,
                "No active threat or infected server at or adjacent to target."};
    }

    state.ap -= kCostPatch;
    const std::string msg = "[ACTION] Patched sector around " + format_pos(pos) + " (" +
                            std::to_string(purged_count) + " threat(s) purged).";
    append_log(state, msg);
    return {ActionStatus::Executed, msg};
}

} // namespace

ActionResult execute_command(GameState &state, const std::string &input) {
    std::istringstream iss(input);
    std::string verb;
    if (!(iss >> verb)) {
        return {ActionStatus::Invalid, "Empty command. Type pass, quit, or an action."};
    }

    if (verb == "pass") {
        if (!iss.eof() && !(iss >> std::ws).eof()) {
            return {ActionStatus::Invalid, "Usage: pass"};
        }
        return {ActionStatus::EndTurn, "[TURN] Operator passed remaining AP."};
    }

    if (verb == "quit" || verb == "exit") {
        if (!iss.eof() && !(iss >> std::ws).eof()) {
            return {ActionStatus::Invalid, "Usage: quit"};
        }
        return {ActionStatus::Quit, "Session terminated by operator."};
    }

    Position target{};
    if (!parse_coords(iss, target)) {
        return {ActionStatus::Invalid, "Expected integer coordinates: <command> <x> <y>"};
    }

    if (verb == "drop") {
        return handle_drop(state, target);
    }
    if (verb == "isolate") {
        return handle_isolate(state, target);
    }
    if (verb == "honeypot") {
        return handle_honeypot(state, target);
    }
    if (verb == "patch") {
        return handle_patch(state, target);
    }

    return {ActionStatus::Invalid, "Unknown command: " + verb};
}

} // namespace rootlock