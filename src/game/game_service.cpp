#include "game_service.h"
#include <global_settings.h>
namespace game
{

namespace json = boost::json;


boost::json::value GameService::GetMaps() const
{
    return std::move(ListMapsUseCase(game_).Execute());
}

boost::json::value GameService::GetMap(const std::string &id) const
{
    return std::move(GetMapUseCase(game_).Execute(id));
}

JoinGameUseCase::JoinGameResult GameService::AddPlayer(const std::string &data)
{
    return std::move(JoinGameUseCase(game_, players_).Execute(data));
}

void GameService::PlayerAction(const std::string &token_id, const std::string &data)
{
    UserActionUseCase(game_, players_).Execute(token_id, data);
}

void GameService::TimeAction(const std::string &data)
{
    [[maybe_unused]] auto delta = TimeActionUseCase(game_, players_).Execute(data);
    if (listener_)
    {
        auto period = std::chrono::milliseconds(delta);
        listener_->Tick(period);
    }
    LeaveGameUseCase(game_, players_, database_).Execute(std::chrono::milliseconds(delta));
}

boost::json::value GameService::GetActualPlayers(const std::string &data) const
{
    return std::move(ListPlayersUseCase(game_, players_).Execute(data));
}

boost::json::value GameService::GetGameState(const std::string &data) const
{
    return std::move(GetGameStateUseCase(game_, players_).Execute(data));
}

void GameService::Tick(std::chrono::milliseconds period)
{
    TimeActionUseCase(game_, players_).Execute(period);
    if (listener_)
    {
        listener_->Tick(period);
    }
    LeaveGameUseCase(game_, players_, database_).Execute(period);
}

void GameService::SetApplicationListener(ApplicationListener *listener)
{
    listener_ = listener;
}

boost::json::value GameService::GetRecord(const std::string &data) const
{
    return ListRecordsUseCase(game_, database_).Execute(data);
}

} // game