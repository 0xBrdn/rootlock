#include "map_loader.hpp"
#include "renderer.hpp"

#include <iostream>
#include <string>

int main(int argc, char *argv[]) {
    const std::string map_path = (argc > 1) ? argv[1] : "maps/01_perimeter_breach.map";
    const auto loaded = rootlock::load_map_from_file(map_path);
    if (!loaded.state.has_value()) {
        std::cerr << "Error: " << loaded.error << '\n';
        return 1;
    }

    rootlock::render_game(*loaded.state, std::cout);
    return 0;
}