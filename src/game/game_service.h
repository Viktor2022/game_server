#pragma once

#include "game.h"
#include "players.h"
#include <optional>
#include <tuple>
#include <boost/json.hpp>
#include "json_utils.h"

#include "../postgres/postgres.h"
#include "game/use_cases.h"

namespace game
{

class ApplicationListener
{
public:
    virtual ~ApplicationListener() = default;
    void virtual Tick(std::chrono::milliseconds) = 0;
private:
};

class GameService
{
public:
    explicit GameService(model::Game &&game) : game_{std::move(game)}{}
    boost::json::value GetMaps() const;
    boost::json::value GetMap(const std::string &id) const;
    JoinGameUseCase::JoinGameResult AddPlayer(const std::string &data);
    void PlayerAction(const std::string &id, const std::string &data);
    // ручное управление временем сервера
    void TimeAction(const std::string &data);
    boost::json::value GetActualPlayers(const std::string &data) const;
    boost::json::value GetGameState(const std::string &data) const;
    void Tick(std::chrono::milliseconds);
    void SetApplicationListener(ApplicationListener *listener);

    boost::json::value GetRecord(const std::string &data) const;

    void SetDataBase(postgres::Database *database) { database_ = database; }

    model::Game &GetGame()
    {
        return game_;
    }

    player::Players &GetPlayers()
    {
        return players_;
    }

private:
    model::Game game_;
    player::Players players_;
    ApplicationListener *listener_ = nullptr;
    postgres::Database *database_ = nullptr;

    friend class JoinGameUseCase;
    friend class GetMapUseCase;
    friend class ListMapsUseCase;
    friend class GetGameStateUseCase;
    friend class UserActionUseCase;
    friend class TimeActionUseCase;
    friend class LeaveGameUseCase;
    friend class ListRecordsUseCase;
};

}; // game
