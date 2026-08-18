#include "use_cases.h"
#include <iostream>
namespace game
{

namespace json = boost::json;

json::value GetGameStateUseCase::Execute(const std::string &tokenId) const
{
    // проверить, что пользователь, который запрашивает есть в сессии игровой
    if (players_.FindByToken(token::Token::TokenId{tokenId}) == nullptr)
    {
        throw ApplicationError(ApplicationError::ErrorCode::Unauthorized);
    }

    auto players = players_.GetPlayers();

    json::object players_object;
    for (auto player_ptr : players)
    {
        json::array bag_array;
        for (const auto &item : player_ptr->GetBag().GetItems())
        {
            bag_array.push_back({
                {"id", item.id},
                {"type", item.type}
            });
        }

        const Dog *dog = player_ptr->GetDog();
        players_object[std::to_string(*player_ptr->GetId())] =
        {
            {"pos", json::array{dog->GetPosition().x, dog->GetPosition().y}},
            {"speed", json::array{dog->GetSpeed().x, dog->GetSpeed().y}},
            {"dir", ToString(dog->GetDir())},
            {"bag", bag_array},
            {"score", player_ptr->GetScore()},
        };
    }

    const auto &sessions = game_.GetSessions();
    json::object loots_object;
    for (const auto &session : sessions)
    {
        const auto &loots = session.GetLoots();
        for (const auto& [loot_id, loot_ptr] : loots)
        {
            loots_object[std::to_string(*loot_id)] = 
            {
                {"type", loot_ptr->GetType()},
                {"pos", {loot_ptr->GetPos().x, loot_ptr->GetPos().y}}
            };
        }
    }

    json::object result;
    result["players"] = std::move(players_object);
    result["lostObjects"] = std::move(loots_object);
    return result;
}

} // game
