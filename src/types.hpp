#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace rootlock {

enum class TileKind : std::uint8_t {
    Wall,        // '#' impassable segment
    Link,        // '.' traversable network link
    DroppedLink, // 'x' severed by player DROP action
    Entry,       // 'E' external wave spawn point
    Router,      // 'R' internal transit node
    Server,      // 'S' generates SLA when healthy and connected
    Vault,       // 'V' critical asset; threat contact loses immediately
    Isolated,    // 'I' severed by player ISOLATE action; halts SLA
    Honeypot     // 'H' lures adjacent scanners and stalls threats for 2 turns
};

enum class ThreatKind : std::uint8_t {
    Scanner, // 's' targets nearest S or V; lured by H within radius 3
    Lateral, // 'L' targets nearest V; ignores H
    Exfil    // 'X' spawns after S is infected for 2 turns; targets nearest E
};

enum class Outcome : std::uint8_t {
    Ongoing,
    Victory,
    DefeatVaultBreached,
    DefeatExfilEscaped,
    DefeatSlaCollapsed
};

struct Position {
    int x = 0;
    int y = 0;

    bool operator==(const Position &other) const = default;
};

struct Threat {
    int id = 0;
    ThreatKind kind = ThreatKind::Scanner;
    Position pos{};
    int stall_turns = 0;
};

struct WaveEvent {
    int turn = 1;
    ThreatKind kind = ThreatKind::Scanner;
    Position spawn{};
};

struct ServerState {
    Position pos{};
    int infection_turns = 0;
};

struct HoneypotState {
    Position pos{};
    int remaining_uses = 1;
};

struct Grid {
    int width = 0;
    int height = 0;
    std::vector<TileKind> tiles{};

    bool in_bounds(Position p) const {
        return p.x >= 0 && p.x < width && p.y >= 0 && p.y < height;
    }

    TileKind at(Position p) const {
        return tiles[static_cast<std::size_t>(p.y * width + p.x)];
    }

    void set(Position p, TileKind kind) {
        tiles[static_cast<std::size_t>(p.y * width + p.x)] = kind;
    }
};

struct GameState {
    int turn = 1;
    int max_turns = 15;
    int ap = 3;
    int ap_per_turn = 3;
    int sla = 100;
    Outcome outcome = Outcome::Ongoing;

    Grid grid{};
    std::vector<WaveEvent> waves{};
    std::vector<Threat> threats{};
    std::vector<ServerState> servers{};
    std::vector<HoneypotState> honeypots{};
    std::vector<std::string> event_log{};
    int next_threat_id = 1;
};

} // namespace rootlock