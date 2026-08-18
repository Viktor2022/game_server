#include "game.h"

#include <algorithm>

namespace model
{

using namespace std::literals;

void Game::AddMap(Map map) {
    const size_t index = maps_.size();
    if (auto [it, inserted] = map_id_to_index_.emplace(map.GetId(), index); !inserted) {
        throw std::invalid_argument("Map with id "s + *map.GetId() + " already exists"s);
    } else {
        try {
            maps_.emplace_back(std::move(map));
        } catch (...) {
            map_id_to_index_.erase(it);
            throw;
        }
    }
}

void Game::AddSession(game::GameSession session)
{
    game_sessions_.emplace_back(std::move(session));
}

game::GameSession *Game::GetSession(const Map *map)
{
    // Нужно найти сессию сперва и проверить, может она переполнена
    auto it = std::find_if(game_sessions_.begin(), game_sessions_.end(),
    [map](const game::GameSession &session)
    {
        return (session.GetMapName() == map->GetName() && !session.SessionFull());
    });

    if (it != game_sessions_.end())
    {
        return &(*it);
    }
    game::GameSession::Id id_session = game::GameSession::Id{session_ind_++};
    return &game_sessions_.emplace_back(id_session, map, &loot_generator);
}

} //model