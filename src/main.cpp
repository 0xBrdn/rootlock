#include "actions.hpp"
#include "map_loader.hpp"
#include "renderer.hpp"
#include "simulation.hpp"

#include <iostream>
#include <string>

int main(int argc, char *argv[]) {
    const std::string map_path = (argc > 1) ? argv[1] : "maps/01_perimeter_breach.map";
    auto loaded = rootlock::load_map_from_file(map_path);
    if (!loaded.state.has_value()) {
        std::cerr << "Error: " << loaded.error << '\n';
        return 1;
    }

    rootlock::GameState &state = *loaded.state;
    std::string feedback{};

    while (state.outcome == rootlock::Outcome::Ongoing) {
        rootlock::render_game(state, std::cout);
        if (!feedback.empty()) {
            std::cout << feedback << "\n\n";
            feedback.clear();
        }

        std::cout << "rootlock> " << std::flush;
        std::string line;
        if (!std::getline(std::cin, line)) {
            break;
        }

        const auto result = rootlock::execute_command(state, line);
        if (result.status == rootlock::ActionStatus::Quit) {
            std::cout << result.message << '\n';
            return 0;
        }
        if (result.status == rootlock::ActionStatus::Invalid) {
            feedback = "[ERROR] " + result.message;
            continue;
        }
        if (result.status == rootlock::ActionStatus::EndTurn || state.ap == 0) {
            rootlock::step_simulation(state);
        }
    }

    rootlock::render_game(state, std::cout);
    return 0;
}