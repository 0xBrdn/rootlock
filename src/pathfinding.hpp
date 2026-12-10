#pragma once

#include "types.hpp"

#include <optional>
#include <vector>

namespace rootlock {

bool is_threat_traversable(TileKind kind);

// Returns the immediate next step along the shortest path from start to any target,
// or std::nullopt if start is already on a target or no path exists.
std::optional<Position> find_next_step(const Grid &grid, Position start,
                                       const std::vector<Position> &targets);

// Selects targets per threat behavior rules and computes the next grid position.
std::optional<Position> choose_threat_next_step(const GameState &state, const Threat &threat);

} // namespace rootlock