#include "simulation.hpp"
#include "pathfinding.hpp"

#include <algorithm>
#include <string>
#include <vector>

namespace rootlock {
namespace {

constexpr int kHoneypotStallTurns = 2;
constexpr int kInfectionExfilThreshold = 2;
constexpr int kSlaPenaltyPerDegradedServer = 10;

void append_log(GameState &state, const std::string &msg) {
    state.event_log.push_back(msg);
}

std::string format_pos(Position p) {
    return "(" + std::to_string(p.x) + ", " + std::to_string(p.y) + ")";
}

const char *threat_label(ThreatKind kind) {
    switch (kind) {
    case ThreatKind::Scanner:
        return "Scanner";
    case ThreatKind::Lateral:
        return "Lateral";
    case ThreatKind::Exfil:
        return "Exfil";
    }
    return "Threat";
}

bool is_occupied_by_other_threat(const GameState &state, int self_id, Position pos) {
    for (const auto &t : state.threats) {
        if (t.id != self_id && t.pos == pos) {
            return true;
        }
    }
    return false;
}

void spawn_scheduled_waves(GameState &state) {
    for (const auto &wave : state.waves) {
        if (wave.turn != state.turn) {
            continue;
        }
        state.threats.push_back(Threat{state.next_threat_id++, wave.kind, wave.spawn, 0});
        append_log(state, std::string("[ALERT] ") + threat_label(wave.kind) +
                              " threat spawned at " + format_pos(wave.spawn) + ".");
    }
}

void trigger_honeypot_if_present(GameState &state, Threat &threat) {
    if (state.grid.at(threat.pos) != TileKind::Honeypot) {
        return;
    }

    auto it = std::find_if(state.honeypots.begin(), state.honeypots.end(),
                           [&](const HoneypotState &hp) { return hp.pos == threat.pos; });
    if (it != state.honeypots.end()) {
        threat.stall_turns = kHoneypotStallTurns;
        state.grid.set(threat.pos, TileKind::Link);
        state.honeypots.erase(it);
        append_log(state, std::string("[TRAP] ") + threat_label(threat.kind) +
                              " lured and stalled at " + format_pos(threat.pos) + ".");
    }
}

void advance_threats(GameState &state) {
    for (auto &threat : state.threats) {
        if (threat.stall_turns > 0) {
            --threat.stall_turns;
            if (threat.stall_turns == 0) {
                append_log(state, std::string("[INFO] ") + threat_label(threat.kind) +
                                      " broke free at " + format_pos(threat.pos) + ".");
            }
            continue;
        }

        const auto next_step = choose_threat_next_step(state, threat);
        if (!next_step.has_value()) {
            continue;
        }
        if (is_occupied_by_other_threat(state, threat.id, *next_step)) {
            continue;
        }

        threat.pos = *next_step;
        if (threat.kind == ThreatKind::Scanner) {
            trigger_honeypot_if_present(state, threat);
        }
    }
}

bool has_non_exfil_threat_on(const GameState &state, Position pos) {
    for (const auto &threat : state.threats) {
        if (threat.pos == pos &&
            (threat.kind == ThreatKind::Scanner || threat.kind == ThreatKind::Lateral)) {
            return true;
        }
    }
    return false;
}

void update_server_infections(GameState &state) {
    for (auto &server : state.servers) {
        if (state.grid.at(server.pos) != TileKind::Server) {
            continue;
        }

        if (has_non_exfil_threat_on(state, server.pos)) {
            ++server.infection_turns;
            append_log(state, "[BREACH] Server " + format_pos(server.pos) + " compromised (stage " +
                                  std::to_string(server.infection_turns) + "/2).");
            if (server.infection_turns >= kInfectionExfilThreshold) {
                state.threats.push_back(
                    Threat{state.next_threat_id++, ThreatKind::Exfil, server.pos, 0});
                server.infection_turns = 0;
                append_log(state,
                           "[CRITICAL] Exfil payload spawned at " + format_pos(server.pos) + "!");
            }
        } else if (server.infection_turns > 0) {
            server.infection_turns = 0;
        }
    }
}

bool is_server_connected_to_vault(const GameState &state, Position server_pos) {
    std::vector<Position> vaults{};
    for (int y = 0; y < state.grid.height; ++y) {
        for (int x = 0; x < state.grid.width; ++x) {
            const Position p{x, y};
            if (state.grid.at(p) == TileKind::Vault) {
                vaults.push_back(p);
            }
        }
    }
    if (vaults.empty()) {
        return false;
    }
    return find_next_step(state.grid, server_pos, vaults).has_value();
}

void evaluate_sla(GameState &state) {
    int total_penalty = 0;
    for (const auto &server : state.servers) {
        const TileKind tile = state.grid.at(server.pos);
        const bool degraded = (tile == TileKind::Isolated) || (server.infection_turns > 0) ||
                              !is_server_connected_to_vault(state, server.pos);
        if (degraded) {
            total_penalty += kSlaPenaltyPerDegradedServer;
            append_log(state, "[SLA] Server " + format_pos(server.pos) + " degraded: -" +
                                  std::to_string(kSlaPenaltyPerDegradedServer) + "% SLA.");
        }
    }
    state.sla = std::max(0, state.sla - total_penalty);
}

bool has_remaining_waves(const GameState &state) {
    for (const auto &wave : state.waves) {
        if (wave.turn > state.turn) {
            return true;
        }
    }
    return false;
}

void check_terminal_conditions(GameState &state) {
    for (const auto &threat : state.threats) {
        const TileKind tile = state.grid.at(threat.pos);
        if (tile == TileKind::Vault) {
            state.outcome = Outcome::DefeatVaultBreached;
            append_log(state, "[DEFEAT] Vault breached at " + format_pos(threat.pos) + "!");
            return;
        }
        if (threat.kind == ThreatKind::Exfil && tile == TileKind::Entry) {
            state.outcome = Outcome::DefeatExfilEscaped;
            append_log(state, "[DEFEAT] Exfil payload escaped via " + format_pos(threat.pos) + "!");
            return;
        }
    }

    if (state.sla <= 0) {
        state.outcome = Outcome::DefeatSlaCollapsed;
        append_log(state, "[DEFEAT] Global SLA collapsed to 0%.");
        return;
    }

    const bool all_waves_cleared = !has_remaining_waves(state) && state.threats.empty();
    if (all_waves_cleared || state.turn >= state.max_turns) {
        state.outcome = Outcome::Victory;
        append_log(state, "[VICTORY] Perimeter secured with " + std::to_string(state.sla) +
                              "% SLA remaining.");
    }
}

} // namespace

void step_simulation(GameState &state) {
    if (state.outcome != Outcome::Ongoing) {
        return;
    }

    spawn_scheduled_waves(state);
    advance_threats(state);
    update_server_infections(state);
    evaluate_sla(state);
    check_terminal_conditions(state);

    if (state.outcome == Outcome::Ongoing) {
        ++state.turn;
        state.ap = state.ap_per_turn;
    }
}

} // namespace rootlock