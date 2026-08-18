#include "use_cases.h"
#include "global_settings.h"

namespace game
{

namespace json = boost::json;

JoinGameUseCase::JoinGameResult JoinGameUseCase::Execute(const std::string &data)
{
    auto parsing_res = ParseRequest(data);

    if (parsing_res.name.empty())
    {
        throw ApplicationError(ApplicationError::ErrorCode::UserNameEmpty);
    }

    const model::Map *map = game_.FindMap(model::Map::Id(parsing_res.mapId));
    if (!map)
    {
        throw ApplicationError(ApplicationError::ErrorCode::MapNotFound);
    }
    game::GameSession *session = game_.GetSession(map);

    geometry::Point2D init_pos = {0,0};

    if (global::Settings::GetInstance().RandomSpawnDog())
    {
        const auto roads = map->GetRoads();
        const size_t roadInd = util::RandomValue(static_cast<size_t>(0), roads.size() - 1);
        init_pos = {static_cast<geometry::Coord>(roads[roadInd].GetStart().x),
                    static_cast<geometry::Coord>(roads[roadInd].GetStart().y)};
    }

    game::Dog *dog = &session->AddDog(parsing_res.name, init_pos);

    auto statusPlayer = players_.AddPlayer(parsing_res.name, session, dog);

    // Если тестирование включено, то нужно выставить время добавления игрока и собаки
    if (auto &settings = global::Settings::GetInstance(); !settings.TickOnServer())
    {
        dog->SetTestActionTime(global::Settings::GetInstance().GetGlobalTime());
        players_.FindByPlayerId(statusPlayer.second)->SetTestJoinGame(settings.GetGlobalTime());
    }

    JoinGameUseCase::JoinGameResult res = 
    {
        token::Token::TokenId{*statusPlayer.first},
        player::Player::PlayerId{*statusPlayer.second}
    };
    return res;
}

JoinGameUseCase::Request JoinGameUseCase::ParseRequest(const std::string &data)
{
    boost::system::error_code ec;
    json::value body = json::parse(data, ec);

    if (ec)
    {
        throw ApplicationError(ApplicationError::ErrorCode::JsonParserErr);
    }
    auto user_name = util::Json_GetContains<std::string>(body, "userName");
    auto map_id = util::Json_GetContains<std::string>(body, "mapId");

    if (!user_name.has_value() || !map_id.has_value())
    {
        throw ApplicationError(ApplicationError::ErrorCode::JsonParserErr);
    }

    JoinGameUseCase::Request res =
    {
        std::move(*user_name),
        std::move(*map_id)
    };
    return res;
}

} // game
