#include "simulation.hpp"

namespace rootlock {

void step_simulation(GameState &state) {
    if (state.outcome != Outcome::Ongoing) {
        return;
    }

    if (state.turn >= state.max_turns) {
        state.outcome = Outcome::Victory;
        state.event_log.push_back("[VICTORY] All scheduled waves contained.");
        return;
    }

    ++state.turn;
    state.ap = state.ap_per_turn;
    state.event_log.push_back("[TURN] Advanced to turn " + std::to_string(state.turn) + ".");
}

} // namespace rootlock