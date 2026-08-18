#include "use_cases.h"
#include "global_settings.h"
#include "../postgres/postgres.h"

namespace game
{

static constexpr geometry::Time CONVERT_TO_SEC = 1000.0;

void game::LeaveGameUseCase::Execute([[maybe_unused]]const std::chrono::milliseconds &period)
{
    double period_action_player = global::Settings::GetInstance().GetDogRetirementTime();
    
    auto retirement_time = std::chrono::milliseconds(
        static_cast<int64_t>(period_action_player * CONVERT_TO_SEC)
    );
    for (auto player : players_.GetPlayers())
    {
        Dog *dog = player->GetDog();

        // В зависимости от выбора тактирования сервера
        if (auto &settings = global::Settings::GetInstance(); settings.TickOnServer())
        {
            auto now = std::chrono::steady_clock::now();
            auto idle_time = now - dog->GetLastActionTime();
            if (idle_time >= retirement_time)
            {
                int play_time_ms = static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(now - player->GetJoinGame()).count());
                geometry::Time play_time = play_time_ms / CONVERT_TO_SEC;
                postgres::domain::Player savePlayerInfo (
                    postgres::domain::PlayerId::New(),
                    player->GetName(),
                    static_cast<int>(player->GetScore()),
                    play_time
                );
                players_.RemovePlayer(player);
                database_->Create().Save(savePlayerInfo);
            }
        }
        else
        {
            auto period_action_player_ms = period_action_player * CONVERT_TO_SEC;
            auto now = settings.GetGlobalTime();
            auto idle_time_ms = now - dog->GetTestActionTime();
            if (idle_time_ms >= period_action_player_ms)
            {
                double play_time = static_cast<geometry::Time>(now - player->GetTestJoinGame()) / CONVERT_TO_SEC;
                postgres::domain::Player savePlayerInfo (
                    postgres::domain::PlayerId::New(),
                    player->GetName(),
                    static_cast<int>(player->GetScore()),
                    play_time
                );
                players_.RemovePlayer(player);
                database_->Create().Save(savePlayerInfo);
            }
        }
    }
}


} // game
