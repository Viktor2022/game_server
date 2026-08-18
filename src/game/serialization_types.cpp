#include "serialization_types.h"

#include "dbg.h"

namespace game { namespace serialization
{

Dog SerializationDog::Restore() const
{
    Dog dog (id_, name_, position_);
    dog.SetSpeed(speed_);
    dog.SetDir(dir_);
    return dog;
}

loot::LootSystem SerializationLootSystem::Restore(const model::Map *map, loot_gen::LootGenerator *generator) const
{
    loot::LootSystem result(map, generator, loot_types_count_);
    
    // Восстанавливаем счётчик ID
    result.SetLootInd(loot_ind_);  // нужно добавить сеттер
    
    // Восстанавливаем луты
    for (const auto& [id, loot] : loots_) {
        result.AddLoot(id, loot);  // нужно добавить метод
    }
    return result;
}

GameSession SerializationGameSession::Restore(const model::Map *map, loot_gen::LootGenerator *generator) const
{
    DBG("Restore Session, session id ", *id_);
    if (map->GetId() != map_id_)
    {
        throw SerializationError(SerializationError::ErrorCode::ParsingError);
    }

    GameSession session(id_, map, std::move(loot_system_.Restore(map, generator)));

    // Восстанавливаем собак
    for (const auto& ser_dog : dogs_) {
        Dog dog = ser_dog.Restore();
        session.AddDog(std::move(dog));
    }

    session.SetDogInd(dog_ind_);

    return session;
}

void SerializationGame::Restore(model::Game &game) const
{
    DBG("Restore game, sessions qty - ", sessions_.size());
    for (const auto &session : sessions_)
    {
        DBG("Restore Session, session map - ", session.GetMapId());
        model::Map::Id id (session.GetMapId());
        const model::Map *map = game.FindMap(id);

        if (!map)
        {
            throw SerializationError(SerializationError::ErrorCode::MapNotFound);
        }
        GameSession restoreSession = session.Restore(map, game.GetLootGenerator());
        game.AddSession(std::move(restoreSession));
    }
}

player::Player SerializationPlayer::Restore(GameSession *session, Dog *dog) const
{
    player::Player player(
        id_,
        name_,
        session,
        dog,
        bag_,
        score_
    );
    return player;
}

void SerializationPlayers::Restore(player::Players &players, std::map<GameSession::Id, GameSession *> &session_map, std::map<Dog::Id, Dog *> &dog_map) const
{
    players.SetPlayerInd(player_ind_);

    // Сначала восстанавливаем игроков
    std::map<player::Player::PlayerId, player::Player *> restored_players;

    for (const auto& ser_player : players_)
    {
        auto session_it = session_map.find(ser_player.GetSessionId());
        auto dog_it = dog_map.find(ser_player.GetDogId());

        if (session_it == session_map.end() || dog_it == dog_map.end()) {
            // TODO видимо нужно тут исключение?
            continue;
        }
        auto player = ser_player.Restore(session_it->second, dog_it->second);

        restored_players[player.GetId()] = players.AddPlayer(std::move(player));
    }

    for (const auto& [token_id, player_id] : tokens_)
    {
        auto player_it = restored_players.find(player_id);
        if (player_it != restored_players.end())
        {
            players.AddToken(token_id, player_it->second);
            players.AddDogMapping(player_it->second->GetDog(), player_it->second);
        }
        else
        {
            assert(false);
        }
    }
}

} // serialization
} // game
