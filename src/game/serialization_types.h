#pragma once

#include <algorithm>

#include "game/game.h"
#include "game/players.h"

#include <boost/serialization/access.hpp>
#include <boost/serialization/string.hpp>
#include <boost/serialization/vector.hpp>
#include <boost/serialization/unordered_map.hpp>
#include <boost/serialization/map.hpp>
#include <boost/serialization/unique_ptr.hpp>


namespace boost { namespace serialization {
template<typename Archive, typename Value, typename Tag>
void serialize(Archive& ar, util::Tagged<Value, Tag>& tagged, const unsigned int) {
    Value value = *tagged;
    ar & value;
    tagged = util::Tagged<Value, Tag>(value);
}

}}

namespace game { namespace serialization
{

class SerializationError : public std::exception
{
public:
    enum class ErrorCode
    {
        MapNotFound,
        ParsingError,
    };

    SerializationError(ErrorCode ec) : ec_{ec}{}

    const char * what() const noexcept override
    {
        return "err";
    }

private:
    ErrorCode ec_;
};

class SerializationDog {
public:
    SerializationDog() = default;
    explicit SerializationDog(const Dog *dog):
    id_{dog->GetId()},
    name_{dog->GetName()},
    position_{dog->GetPosition()},
    speed_{dog->GetSpeed()},
    dir_{dog->GetDir()}
    {}
    
    template<class Archive>
    void serialize(Archive& ar, const unsigned int)
    {
        ar & *id_;
        ar & name_;
        ar & position_;
        ar & speed_;
        ar & dir_;
    }

    [[nodiscard]] Dog Restore() const;
private:
    Dog::Id id_;
    std::string name_;
    geometry::Point2D position_;
    geometry::Speed2D speed_;
    geometry::Dir dir_;
};

class SerializationLootSystem
{
public:
    SerializationLootSystem() = default;
    explicit SerializationLootSystem(const loot::LootSystem &loot_system) :
    loot_ind_{loot_system.GetLootInd()},
    loot_types_count_{loot_system.GetLootTypesCount()}
    {
        const auto &loots = loot_system.GetLoots();
        loots_.reserve(loots.size());

        for (const auto& [id, loot_ptr] : loots) {
            loots_.emplace_back(id, *loot_ptr);
        }
    }


    template<class Archive>
    void serialize(Archive& ar, const unsigned int)
    {
        ar & loot_ind_;
        ar & loot_types_count_;
        ar & loots_;
    }

    [[nodiscard]] loot::LootSystem Restore(const model::Map* map, loot_gen::LootGenerator* generator) const;

private:
    struct SerializableLoot {
        loot::Loot::Id id;
        loot::Loot loot;
        
        template<class Archive>
        void serialize(Archive& ar, const unsigned int /*version*/) {
            ar & id;
            ar & loot;
        }
    };
    
    uint64_t loot_ind_ = 0;
    loot::Loot::Type loot_types_count_ = 0;
    std::vector<SerializableLoot> loots_;
};

class SerializationGameSession
{
public:
    SerializationGameSession() = default;

    explicit SerializationGameSession(const GameSession &session) :
    id_{session.GetId()},
    map_id_{session.GetMapId()},
    dog_ind_{session.GetDogInd()},
    loot_system_{SerializationLootSystem(session.GetLootSystem())}
    {
        // Сохранение собак
        for (const auto& [id, dog] : session.GetDogs()) {
            dogs_.emplace_back(&dog);
        }
    }
    
    template<class Archive>
    void serialize(Archive& ar, const unsigned int)
    {
        ar & id_;
        ar & map_id_;
        ar & dogs_;
        ar & loot_system_;
        ar & dog_ind_;
    }

    [[nodiscard]] GameSession Restore(const model::Map* map, loot_gen::LootGenerator* generator) const;

    const model::Map::Id &GetMapId() const
    {
        return map_id_;
    }

private:
    GameSession::Id id_;
    // std::string map_name_;
    model::Map::Id map_id_;
    std::vector<SerializationDog> dogs_;
    SerializationLootSystem loot_system_;
    uint64_t dog_ind_ = 0;
};

class SerializationGame
{
public:
    SerializationGame() = default;
    explicit SerializationGame(const model::Game &game)
    {
        const auto &sessions = game.GetSessions();
        for (const GameSession &session : sessions)
        {
            sessions_.emplace_back(session);
        }
    }

    template<class Archive>
    void serialize(Archive& ar, const unsigned int)
    {
        ar & sessions_;
    }

    void Restore(model::Game &game) const;

private:
    std::vector<SerializationGameSession> sessions_;
};

class SerializationPlayer
{
public:
    SerializationPlayer() = default;
    explicit SerializationPlayer(const player::Player &player)
    : id_(player.GetId())
    , session_id_{player.GetSession()->GetId()}
    , name_(player.GetName())
    , dog_id_(player.GetDog()->GetId())
    , bag_(player.GetBag())
    , score_(player.GetScore())
    {}

    template <typename Archive>
    void serialize(Archive &ar, unsigned int)
    {
        ar & *id_;
        ar & *session_id_;
        ar & name_;
        ar & *dog_id_;
        ar & bag_;
        ar & score_;
    }

    [[nodiscard]] player::Player Restore(GameSession* session, Dog* dog) const;

    GameSession::Id GetSessionId() const
    {
        return session_id_;
    }

    Dog::Id GetDogId() const
    {
        return dog_id_;
    }

private:
    player::Player::PlayerId id_;
    GameSession::Id session_id_;
    std::string name_;
    Dog::Id dog_id_;
    player::Bag bag_;
    model::LootConfig::Value score_ = 0;
};

class SerializationPlayers
{
public:
    SerializationPlayers() = default;
    
    explicit SerializationPlayers(const player::Players& players) :
        player_ind_{players.GetPlayerInd()}
    {
        for (const auto& player_ptr : players.GetPlayers()) {
            players_.emplace_back(*player_ptr);
        }

        for (const auto& [token, player_ptr] : players.GetTokenToPlayer())
        {
            tokens_.emplace(*token, *player_ptr->GetId());
        }
    }
    
    template<class Archive>
    void serialize(Archive& ar, const unsigned int)
    {
        ar & players_;
        ar & player_ind_;
        ar & tokens_;
    }
    
    void Restore(
        player::Players &players,
        std::map<GameSession::Id, GameSession*>& session_map,
        std::map<Dog::Id, Dog*>& dog_map) const;

private:
    std::map<token::Token::TokenId, player::Player::PlayerId> tokens_;
    std::vector<SerializationPlayer> players_;
    player::Player::PlayerId::ValueType player_ind_ = 0;
};


} // serialization
} // game