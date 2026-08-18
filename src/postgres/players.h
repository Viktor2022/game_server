#pragma once

#include <string>
#include <vector>
#include "tagged_uuid.h"

namespace postgres { namespace domain {

namespace detail {
struct PlayerTag {};
}  // namespace detail

using PlayerId = util::TaggedUUID<detail::PlayerTag>;

struct PlayerInfo
{
    std::string name_;
    int score_;
    double play_time_ms_;
};

class Player
{
public:
    Player(PlayerId id, std::string name, int score, double play_time_ms)
    : id_{id}
    , name_{name}
    , score_{score}
    , play_time_ms_{play_time_ms}
    {};
    const PlayerId &GetId() const noexcept {return id_;}
    const std::string &GetName() const noexcept {return name_;}
    int GetScore() const noexcept {return score_;}
    double GetPlayTimeMs() const noexcept {return play_time_ms_;}
private:
    PlayerId id_;
    std::string name_;
    int score_;
    double play_time_ms_;
};

class PlayerRepository
{
public:
    virtual void Save(const Player &player) = 0;
    virtual std::vector<PlayerInfo> GetPlayers(int offset, int maxItems) = 0;
protected:
    ~PlayerRepository() = default;
};

} // domain
} // postgres
