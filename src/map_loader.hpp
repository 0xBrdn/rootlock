#pragma once

#include "types.hpp"

#include <optional>
#include <string>

namespace rootlock {

struct MapLoadResult {
    std::optional<GameState> state{};
    std::string error{};
};

MapLoadResult load_map_from_string(const std::string &content);
MapLoadResult load_map_from_file(const std::string &file_path);

} // namespace rootlock