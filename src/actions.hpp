#pragma once

#include "types.hpp"

#include <string>

namespace rootlock {

enum class ActionStatus { Executed, EndTurn, Quit, Invalid };

struct ActionResult {
    ActionStatus status = ActionStatus::Invalid;
    std::string message{};
};

ActionResult execute_command(GameState &state, const std::string &input);

} // namespace rootlock