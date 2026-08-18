#pragma once

#include "game/game.h"
#include "game/players.h"
#include "tagged.h"
#include "json_utils.h"
// #include "../postgres/postgres.h"

namespace postgres {
    class Database;  // forward declaration
}

#include <optional>

namespace game {


class ApplicationError : public std::exception
{
public:

    struct ErrorInfo
    {
        std::string code;
        std::string message;
    };

    enum class ErrorCode
    {
        InvalidValue,
        MapNotFound,
        UserNameEmpty,
        JsonParserErr,
        Unauthorized,
    };
    ApplicationError(ErrorCode ec) : ec_(ec){}

    const char* what() const noexcept override
    {
        switch (ec_)
        {
            case ErrorCode::MapNotFound:
                return "Map not found";
            case ErrorCode::UserNameEmpty:
                return "Invalid name";
            case ErrorCode::JsonParserErr:
                return "Join game request parse error";
            case ErrorCode::Unauthorized:
                return "Player token has not been found";
            case ErrorCode::InvalidValue:
                return "Invalid value";
            default:
                return "Unknown game service error";
        }
    }

    ErrorInfo GetErrorInfo() const
    {
        switch (ec_) {
            case ErrorCode::MapNotFound:
                return {"mapNotFound", "Map not found"};
            case ErrorCode::UserNameEmpty:
                return {"invalidArgument", "Invalid name"};
            case ErrorCode::JsonParserErr:
                return {"invalidArgument", "Join game request parse error"};
            case ErrorCode::Unauthorized:
                return {"unknownToken", "Player token has not been found"};
            case ErrorCode::InvalidValue:
                return {"invalidValue", "Value invalid or overflow"};
        }
        return {"unknownError", "Unknown game service error"};
    }

    ErrorCode GetErrorCode() const
    {
        return ec_;
    }
private:
    ErrorCode ec_;
};

// ============================================================================
// Базовый класс
// ============================================================================
 template<typename GameType>
class UseCase
{
public:
    UseCase(GameType &game) : game_{game}{};
    virtual ~UseCase() = default;
protected:
    GameType &game_;
};

// ============================================================================
// JoinGameUseCase
// ============================================================================

class JoinGameUseCase : public UseCase<model::Game>
{
public:
    JoinGameUseCase(model::Game &game, player::Players &players):
        UseCase(game),
        players_{players}
        {}

    struct JoinGameResult
    {
        token::Token::TokenId tokenId_;
        player::Player::PlayerId userId_;
    };

    JoinGameResult Execute(const std::string &data);

private:
    player::Players &players_;

    struct Request
    {
        std::string name;
        std::string mapId;
    };

    Request ParseRequest(const std::string &data);

};

// ============================================================================
// UserActionUseCase
// ============================================================================

class UserActionUseCase : public UseCase<model::Game>
{
public:
    UserActionUseCase(model::Game &game, player::Players &players):
        UseCase(game),
        players_{players}
        {}

    void Execute(const std::string &token_id, const std::string &data);

private:
    player::Players &players_;
};


// ============================================================================
// TimeActionUseCase
// ============================================================================

class TimeActionUseCase : public UseCase<model::Game>
{
public:
    TimeActionUseCase(model::Game &game, player::Players &players):
        UseCase(game),
        players_{players}
        {}

    // Для тестов
    int64_t Execute(const std::string &data);
    // Для нормальной работы
    void Execute(const std::chrono::milliseconds &period);

private:
    player::Players &players_;

    void Action(geometry::Time period);

};

// ============================================================================
// LeaveGameUseCase
// ============================================================================

class LeaveGameUseCase : public UseCase<model::Game>
{
public:
    LeaveGameUseCase(model::Game &game, player::Players &players, postgres::Database *database):
        UseCase(game),
        players_{players},
        database_{database}
        {}

    void Execute(const std::chrono::milliseconds &period);

private:
    player::Players &players_;
    postgres::Database *database_;
};

// ============================================================================
// ListRecordsUseCase
// ============================================================================

class ListRecordsUseCase : public UseCase<const model::Game>
{
public:
    ListRecordsUseCase(const model::Game &game, postgres::Database *database)
        : UseCase(game)
        , database_(database)
        {}

    boost::json::value Execute(const std::string &data) const;

private:
    postgres::Database *database_;
};


// ============================================================================
// ListPlayersUseCase
// ============================================================================

class ListPlayersUseCase : public UseCase<const model::Game>
{
public:
    ListPlayersUseCase(const model::Game &game, const player::Players &players):
        UseCase(game),
        players_{players}
        {}

    

    boost::json::value Execute(const std::string &tokenId) const;

private:
    const player::Players &players_;
};

// ============================================================================
// GetStateGameUseCase
// ============================================================================

class GetGameStateUseCase : public UseCase<const model::Game>
{
public:
    GetGameStateUseCase(const model::Game &game, const player::Players &players):
        UseCase(game),
        players_{players}
        {}

    boost::json::value Execute(const std::string &tokenId) const;

private:
    const player::Players &players_;
};

// ============================================================================
// GetMapUseCase
// ============================================================================

class GetMapUseCase : public UseCase<const model::Game>
{
public:
    GetMapUseCase(const model::Game &game)
        : UseCase(game){}
    
    boost::json::value Execute(const std::string &id) const;
private:
    boost::json::value MakeMapJson(const model::Map& map) const;
};

// ============================================================================
// ListMapsUseCase
// ============================================================================

class ListMapsUseCase : public UseCase<const model::Game>
{
public:
    ListMapsUseCase(const model::Game &game)
        : UseCase(game){}
    
    boost::json::value Execute() const;
private:
    boost::json::value MakeMapsListJson() const;
};

} // game
