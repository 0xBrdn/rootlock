#include "pathfinding.hpp"

#include <array>
#include <queue>
#include <vector>

namespace rootlock {
namespace {

// Fixed Up, Right, Down, Left priority guarantees deterministic tie-breaking.
constexpr std::array<Position, 4> kDirections = {{
    {0, -1},
    {1, 0},
    {0, 1},
    {-1, 0},
}};

std::size_t to_index(const Grid &grid, Position p) {
    return static_cast<std::size_t>(p.y * grid.width + p.x);
}

bool contains_position(const std::vector<Position> &list, Position p) {
    for (const Position &item : list) {
        if (item == p) {
            return true;
        }
    }
    return false;
}

std::vector<Position> collect_tiles(const Grid &grid, TileKind wanted) {
    std::vector<Position> result{};
    for (int y = 0; y < grid.height; ++y) {
        for (int x = 0; x < grid.width; ++x) {
            const Position pos{x, y};
            if (grid.at(pos) == wanted) {
                result.push_back(pos);
            }
        }
    }
    return result;
}

std::optional<int> shortest_distance(const Grid &grid, Position start,
                                     const std::vector<Position> &targets) {
    if (targets.empty() || !grid.in_bounds(start)) {
        return std::nullopt;
    }
    if (contains_position(targets, start)) {
        return 0;
    }

    const std::size_t cell_count = static_cast<std::size_t>(grid.width * grid.height);
    std::vector<int> dist(cell_count, -1);
    std::queue<Position> frontier{};

    dist[to_index(grid, start)] = 0;
    frontier.push(start);

    while (!frontier.empty()) {
        const Position current = frontier.front();
        frontier.pop();
        const int next_dist = dist[to_index(grid, current)] + 1;

        for (const Position &dir : kDirections) {
            const Position next{current.x + dir.x, current.y + dir.y};
            if (!grid.in_bounds(next) || !is_threat_traversable(grid.at(next))) {
                continue;
            }
            const std::size_t idx = to_index(grid, next);
            if (dist[idx] != -1) {
                continue;
            }
            if (contains_position(targets, next)) {
                return next_dist;
            }
            dist[idx] = next_dist;
            frontier.push(next);
        }
    }
    return std::nullopt;
}

} // namespace

bool is_threat_traversable(TileKind kind) {
    switch (kind) {
    case TileKind::Link:
    case TileKind::Entry:
    case TileKind::Router:
    case TileKind::Server:
    case TileKind::Vault:
    case TileKind::Honeypot:
        return true;
    case TileKind::Wall:
    case TileKind::DroppedLink:
    case TileKind::Isolated:
        return false;
    }
    return false;
}

std::optional<Position> find_next_step(const Grid &grid, Position start,
                                       const std::vector<Position> &targets) {
    if (targets.empty() || !grid.in_bounds(start) || contains_position(targets, start)) {
        return std::nullopt;
    }

    const std::size_t cell_count = static_cast<std::size_t>(grid.width * grid.height);
    std::vector<Position> first_step(cell_count, Position{-1, -1});
    std::vector<bool> visited(cell_count, false);
    std::queue<Position> frontier{};

    visited[to_index(grid, start)] = true;
    frontier.push(start);

    while (!frontier.empty()) {
        const Position current = frontier.front();
        frontier.pop();

        for (const Position &dir : kDirections) {
            const Position next{current.x + dir.x, current.y + dir.y};
            if (!grid.in_bounds(next) || !is_threat_traversable(grid.at(next))) {
                continue;
            }
            const std::size_t idx = to_index(grid, next);
            if (visited[idx]) {
                continue;
            }

            visited[idx] = true;
            const Position step = (current == start) ? next : first_step[to_index(grid, current)];
            first_step[idx] = step;

            if (contains_position(targets, next)) {
                return step;
            }
            frontier.push(next);
        }
    }
    return std::nullopt;
}

std::optional<Position> choose_threat_next_step(const GameState &state, const Threat &threat) {
    if (threat.kind == ThreatKind::Scanner) {
        const std::vector<Position> honeypots = collect_tiles(state.grid, TileKind::Honeypot);
        const auto lure_dist = shortest_distance(state.grid, threat.pos, honeypots);
        if (lure_dist.has_value() && *lure_dist > 0 && *lure_dist <= 3) {
            return find_next_step(state.grid, threat.pos, honeypots);
        }

        std::vector<Position> targets = collect_tiles(state.grid, TileKind::Server);
        const std::vector<Position> vaults = collect_tiles(state.grid, TileKind::Vault);
        targets.insert(targets.end(), vaults.begin(), vaults.end());
        return find_next_step(state.grid, threat.pos, targets);
    }

    if (threat.kind == ThreatKind::Lateral) {
        const std::vector<Position> vaults = collect_tiles(state.grid, TileKind::Vault);
        return find_next_step(state.grid, threat.pos, vaults);
    }

    const std::vector<Position> entries = collect_tiles(state.grid, TileKind::Entry);
    return find_next_step(state.grid, threat.pos, entries);
}

} // namespace rootlock