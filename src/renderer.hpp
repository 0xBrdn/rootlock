#pragma once

#include "types.hpp"

#include <ostream>

namespace rootlock {

void render_game(const GameState &state, std::ostream &out);

} // namespace rootlock