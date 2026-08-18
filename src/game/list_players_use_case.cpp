#include "use_cases.h"

namespace game
{

boost::json::value ListPlayersUseCase::Execute(const std::string &tokenId) const
{
    // проверить, что пользователь, который запрашивает есть в сессии игровой
    if (players_.FindByToken(token::Token::TokenId{tokenId}) == nullptr)
    {
        throw ApplicationError(ApplicationError::ErrorCode::Unauthorized);
    }
    auto players = players_.GetPlayers();

    boost::json::object players_object;
    for (auto playerPtr : players)
    {
        players_object[std::to_string(*playerPtr->GetId())] =
        {
            {"name", playerPtr->GetName()}
        };
    }
    return std::move(players_object);
}

} // game
