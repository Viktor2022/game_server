#include "use_cases.h"
#include <global_settings.h>
namespace game
{

namespace json = boost::json;

void UserActionUseCase::Execute(const std::string &token_id, const std::string &data)
{
    // проверить, что пользователь, который запрашивает есть в сессии игровой
    player::Player *user = players_.FindByToken(token::Token::TokenId{token_id});
    if (user == nullptr)
    {
        throw ApplicationError(ApplicationError::ErrorCode::Unauthorized);
    }

    boost::system::error_code ec;
    json::value body = json::parse(data, ec);

    if (ec)
    {
        throw ApplicationError(ApplicationError::ErrorCode::JsonParserErr);
    }

    auto parsing_status = util::Json_GetContains<std::string>(body, "move");
    if (!parsing_status.has_value())
    {
        throw ApplicationError(ApplicationError::ErrorCode::JsonParserErr);
    }

    const std::string move = std::move(parsing_status.value());

    assert(user->GetDog());

    user->GetDog()->SetSpeed(geometry::ToSpeed(move, user->GetSession()->GetMapSpeed()));
    user->GetDog()->SetDir(geometry::ToDir(move));
}

} // game
