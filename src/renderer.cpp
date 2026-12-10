#include "renderer.hpp"

#include <algorithm>
#include <iomanip>
#include <optional>
#include <string>

namespace rootlock {
namespace {

constexpr const char *kReset = "\033[0m";
constexpr const char *kBold = "\033[1m";
constexpr const char *kDim = "\033[2m";
constexpr const char *kBrightRed = "\033[91m";
constexpr const char *kGreen = "\033[32m";
constexpr const char *kYellow = "\033[33m";
constexpr const char *kBrightYellow = "\033[93m";
constexpr const char *kBlue = "\033[94m";
constexpr const char *kMagenta = "\033[95m";
constexpr const char *kBrightCyan = "\033[96m";

std::optional<ThreatKind> threat_at(const GameState &state, Position pos) {
    for (const auto &threat : state.threats) {
        if (threat.pos == pos) {
            return threat.kind;
        }
    }
    return std::nullopt;
}

bool is_server_infected(const GameState &state, Position pos) {
    for (const auto &server : state.servers) {
        if (server.pos == pos && server.infection_turns > 0) {
            return true;
        }
    }
    return false;
}

std::string format_threat_glyph(ThreatKind kind) {
    char glyph = 's';
    if (kind == ThreatKind::Lateral) {
        glyph = 'L';
    } else if (kind == ThreatKind::Exfil) {
        glyph = 'X';
    }
    return std::string(kBold) + kBrightRed + glyph + kReset;
}

std::string format_tile_glyph(const GameState &state, Position pos) {
    if (const auto threat = threat_at(state, pos); threat.has_value()) {
        return format_threat_glyph(*threat);
    }

    switch (state.grid.at(pos)) {
    case TileKind::Wall:
        return std::string(kDim) + '#' + kReset;
    case TileKind::Link:
        return ".";
    case TileKind::DroppedLink:
        return std::string(kYellow) + 'x' + kReset;
    case TileKind::Entry:
        return std::string(kBold) + 'E' + kReset;
    case TileKind::Router:
        return "R";
    case TileKind::Server:
        if (is_server_infected(state, pos)) {
            return std::string(kBold) + kMagenta + 'S' + kReset;
        }
        return std::string(kBold) + kGreen + 'S' + kReset;
    case TileKind::Vault:
        return std::string(kBold) + kBrightCyan + 'V' + kReset;
    case TileKind::Isolated:
        return std::string(kYellow) + 'I' + kReset;
    case TileKind::Honeypot:
        return std::string(kBold) + kBlue + 'H' + kReset;
    }
    return "?";
}

void render_hud(const GameState &state, std::ostream &out) {
    const char *sla_color = kGreen;
    if (state.sla <= 30) {
        sla_color = kBrightRed;
    } else if (state.sla <= 60) {
        sla_color = kBrightYellow;
    }

    out << kBold << "ROOTLOCK" << kReset << "  |  "
        << "TURN: " << state.turn << "/" << state.max_turns << "  |  "
        << "AP: " << state.ap << "/" << state.ap_per_turn << "  |  "
        << "SLA: " << sla_color << state.sla << "%" << kReset << "  |  "
        << "THREATS: " << kBrightRed << state.threats.size() << kReset << "\n\n";
}

void render_grid(const GameState &state, std::ostream &out) {
    // Print tens row when grid width exceeds 10 columns so double-digit x-coords stay aligned.
    if (state.grid.width > 10) {
        out << "    ";
        for (int x = 0; x < state.grid.width; ++x) {
            if (x >= 10) {
                out << (x / 10) << ' ';
            } else {
                out << "  ";
            }
        }
        out << '\n';
    }

    out << "    ";
    for (int x = 0; x < state.grid.width; ++x) {
        out << (x % 10) << ' ';
    }
    out << '\n';

    for (int y = 0; y < state.grid.height; ++y) {
        out << std::setw(2) << y << "  ";
        for (int x = 0; x < state.grid.width; ++x) {
            out << format_tile_glyph(state, Position{x, y}) << ' ';
        }
        out << '\n';
    }
    out << '\n';
}

void render_legend(std::ostream &out) {
    out << "LEGEND: " << kBold << "E" << kReset << "=Entry  "
        << "R=Router  " << kBold << kGreen << "S" << kReset << "=Server(" << kBold << kMagenta
        << "S" << kReset << "=Infected)  " << kBold << kBrightCyan << "V" << kReset << "=Vault  "
        << kYellow << "x" << kReset << "=Drop  " << kYellow << "I" << kReset << "=Isolated  "
        << kBold << kBlue << "H" << kReset << "=Honeypot  " << kBold << kBrightRed << "s/L/X"
        << kReset << "=Threats\n\n";
}

void render_event_log(const GameState &state, std::ostream &out) {
    out << "SECURITY LOG:\n";
    if (state.event_log.empty()) {
        out << "  [INFO] Monitoring perimeter telemetry.\n";
    } else {
        const std::size_t count = state.event_log.size();
        const std::size_t start = count > 4 ? count - 4 : 0;
        for (std::size_t i = start; i < count; ++i) {
            out << "  " << state.event_log[i] << '\n';
        }
    }
    out << '\n';
}

void render_command_help(const GameState &state, std::ostream &out) {
    if (state.outcome == Outcome::Victory) {
        out << kBold << kGreen << "OUTCOME: VICTORY — Network defended with " << state.sla
            << "% SLA.\n"
            << kReset;
        return;
    }
    if (state.outcome == Outcome::DefeatVaultBreached) {
        out << kBold << kBrightRed << "OUTCOME: DEFEAT — Critical Vault compromised.\n" << kReset;
        return;
    }
    if (state.outcome == Outcome::DefeatExfilEscaped) {
        out << kBold << kBrightRed << "OUTCOME: DEFEAT — Exfiltration payload escaped perimeter.\n"
            << kReset;
        return;
    }
    if (state.outcome == Outcome::DefeatSlaCollapsed) {
        out << kBold << kBrightRed << "OUTCOME: DEFEAT — Availability SLA dropped to 0%.\n"
            << kReset;
        return;
    }

    out << "COMMANDS: drop <x> <y> (1 AP) | isolate <x> <y> (1 AP) | "
        << "honeypot <x> <y> (2 AP) | patch <x> <y> (2 AP) | pass | quit\n";
}

} // namespace

void render_game(const GameState &state, std::ostream &out) {
    // Clear screen and move cursor home when rendering to an interactive terminal.
    out << "\033[2J\033[H";
    render_hud(state, out);
    render_grid(state, out);
    render_legend(out);
    render_event_log(state, out);
    render_command_help(state, out);
}

} // namespace rootlock