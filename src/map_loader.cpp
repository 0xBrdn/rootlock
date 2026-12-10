#include "map_loader.hpp"

#include <fstream>
#include <sstream>

namespace rootlock {
namespace {

std::string trim(const std::string &s) {
    const std::size_t first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const std::size_t last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

std::optional<TileKind> parse_tile_char(char c) {
    switch (c) {
    case '#':
        return TileKind::Wall;
    case '.':
        return TileKind::Link;
    case 'x':
        return TileKind::DroppedLink;
    case 'E':
        return TileKind::Entry;
    case 'R':
        return TileKind::Router;
    case 'S':
        return TileKind::Server;
    case 'V':
        return TileKind::Vault;
    case 'I':
        return TileKind::Isolated;
    case 'H':
        return TileKind::Honeypot;
    default:
        return std::nullopt;
    }
}

std::optional<ThreatKind> parse_threat_kind(const std::string &token) {
    if (token == "SCANNER") {
        return ThreatKind::Scanner;
    }
    if (token == "LATERAL") {
        return ThreatKind::Lateral;
    }
    if (token == "EXFIL") {
        return ThreatKind::Exfil;
    }
    return std::nullopt;
}

bool parse_header_line(const std::string &line, GameState &state, std::string &error) {
    const std::size_t eq = line.find('=');
    if (eq == std::string::npos) {
        error = "Invalid header line (expected KEY=VALUE): " + line;
        return false;
    }
    const std::string key = trim(line.substr(0, eq));
    const std::string val_str = trim(line.substr(eq + 1));

    int value = 0;
    std::istringstream iss(val_str);
    if (!(iss >> value) || !iss.eof() || value <= 0) {
        error = "Invalid positive integer for header key: " + key;
        return false;
    }

    if (key == "MAX_TURNS") {
        state.max_turns = value;
    } else if (key == "INITIAL_SLA") {
        state.sla = value;
    } else if (key == "AP_PER_TURN") {
        state.ap_per_turn = value;
        state.ap = value;
    } else {
        error = "Unknown header key: " + key;
        return false;
    }
    return true;
}

bool parse_wave_line(const std::string &line, WaveEvent &out_event, std::string &error) {
    std::istringstream iss(line);
    std::string keyword;
    std::string kind_str;
    if (!(iss >> keyword >> out_event.turn >> kind_str >> out_event.spawn.x >> out_event.spawn.y) ||
        !iss.eof() || keyword != "TURN") {
        error = "Malformed wave directive: " + line;
        return false;
    }
    if (out_event.turn < 1) {
        error = "Wave turn must be >= 1: " + line;
        return false;
    }
    const auto kind = parse_threat_kind(kind_str);
    if (!kind.has_value()) {
        error = "Unknown threat kind in wave: " + kind_str;
        return false;
    }
    out_event.kind = *kind;
    return true;
}

bool build_and_validate_grid(const std::vector<std::string> &rows, GameState &state,
                             std::string &error) {
    if (rows.empty()) {
        error = "GRID section is empty";
        return false;
    }

    const int height = static_cast<int>(rows.size());
    const int width = static_cast<int>(rows[0].size());
    if (width == 0) {
        error = "GRID row width cannot be zero";
        return false;
    }

    state.grid.width = width;
    state.grid.height = height;
    state.grid.tiles.reserve(static_cast<std::size_t>(width * height));

    int entry_count = 0;
    int server_count = 0;
    int vault_count = 0;

    for (int y = 0; y < height; ++y) {
        if (static_cast<int>(rows[static_cast<std::size_t>(y)].size()) != width) {
            error = "Non-rectangular GRID at row " + std::to_string(y);
            return false;
        }
        for (int x = 0; x < width; ++x) {
            const char ch = rows[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)];
            const auto tile = parse_tile_char(ch);
            if (!tile.has_value()) {
                error = std::string("Invalid tile character '") + ch + "'";
                return false;
            }
            state.grid.tiles.push_back(*tile);
            if (*tile == TileKind::Entry) {
                ++entry_count;
            } else if (*tile == TileKind::Server) {
                ++server_count;
                state.servers.push_back(ServerState{Position{x, y}, 0});
            } else if (*tile == TileKind::Vault) {
                ++vault_count;
            }
        }
    }

    if (entry_count == 0 || server_count == 0 || vault_count == 0) {
        error = "Topology must contain at least one Entry (E), Server (S), and Vault (V)";
        return false;
    }
    return true;
}

bool validate_waves(const GameState &state, std::string &error) {
    for (const auto &wave : state.waves) {
        if (!state.grid.in_bounds(wave.spawn)) {
            error = "Wave spawn coordinate out of bounds";
            return false;
        }
        if (state.grid.at(wave.spawn) != TileKind::Entry) {
            error = "Wave spawn must target an Entry (E) tile";
            return false;
        }
    }
    return true;
}

} // namespace

MapLoadResult load_map_from_string(const std::string &content) {
    enum class Section { Header, Grid, Waves };
    Section section = Section::Header;

    GameState state{};
    std::vector<std::string> grid_rows{};
    std::string error{};

    std::istringstream stream(content);
    std::string raw_line;
    while (std::getline(stream, raw_line)) {
        const std::string line = trim(raw_line);
        if (line.empty() || line.starts_with("//")) {
            continue;
        }
        if (line == "GRID") {
            section = Section::Grid;
            continue;
        }
        if (line == "WAVES") {
            section = Section::Waves;
            continue;
        }

        if (section == Section::Header) {
            if (!parse_header_line(line, state, error)) {
                return MapLoadResult{std::nullopt, error};
            }
        } else if (section == Section::Grid) {
            grid_rows.push_back(line);
        } else {
            WaveEvent event{};
            if (!parse_wave_line(line, event, error)) {
                return MapLoadResult{std::nullopt, error};
            }
            state.waves.push_back(event);
        }
    }

    if (!build_and_validate_grid(grid_rows, state, error)) {
        return MapLoadResult{std::nullopt, error};
    }
    if (!validate_waves(state, error)) {
        return MapLoadResult{std::nullopt, error};
    }

    return MapLoadResult{state, ""};
}

MapLoadResult load_map_from_file(const std::string &file_path) {
    std::ifstream file(file_path);
    if (!file.is_open()) {
        return MapLoadResult{std::nullopt, "Failed to open map file: " + file_path};
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return load_map_from_string(buffer.str());
}

} // namespace rootlock