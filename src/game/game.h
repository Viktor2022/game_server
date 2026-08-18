#pragma once

#include "model.h"
#include "game_session.h"
#include <deque>
#include <dbg.h>

// #include "game/loot_generator.h"

namespace model
{

class Game {
public:
    using Maps = std::vector<Map>;

    void AddMap(Map map);

    Game() = default;

    Game(const Game &) = delete;
    Game &operator=(const Game &) = delete;
    Game(Game &&) = default;

    const Maps& GetMaps() const noexcept {
        return maps_;
    }
    
    const Map* FindMap(const Map::Id& id) const noexcept
    {
        if (auto it = map_id_to_index_.find(id); it != map_id_to_index_.end()) {
            return &maps_.at(it->second);
        }
        return nullptr;
    }

    void InitLootGen(loot_gen::LootGenerator::TimeInterval &base_interval, double probability)
    {
        loot_generator = loot_gen::LootGenerator(base_interval, probability);
    }

    void AddSession(game::GameSession session);

    game::GameSession *GetSession(const Map *map);

    const std::deque<game::GameSession> &GetSessions() const
    {
        return game_sessions_;
    }
    std::deque<game::GameSession> &GetSessions()
    {
        return game_sessions_;
    }

    loot_gen::LootGenerator *GetLootGenerator()
    {
        return &loot_generator;
    }
    
private:
    using MapIdHasher = util::TaggedHasher<Map::Id>;
    using MapIdToIndex = std::unordered_map<Map::Id, size_t, MapIdHasher>;

    std::vector<Map> maps_;
    std::deque<game::GameSession> game_sessions_;
    MapIdToIndex map_id_to_index_;
    loot_gen::LootGenerator loot_generator;

    game::GameSession::Id::ValueType session_ind_ = 0;
};

}