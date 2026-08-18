#pragma once

#include <filesystem>

#include <boost/json.hpp>

#include "game/game.h"

namespace json_loader {

model::Game LoadGame(const std::filesystem::path &json_path);

boost::json::array GetLootMap(const model::Map::Id &id);

}  // namespace json_loader
