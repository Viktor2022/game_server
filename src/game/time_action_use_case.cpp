#include "use_cases.h"
#include <iostream>
#include <vector>
#include <global_settings.h>
namespace game
{

namespace json = boost::json;
using namespace player;

static constexpr geometry::Time CONVERT_TO_SEC = 1000.0;

int64_t TimeActionUseCase::Execute(const std::string &data)
{
    boost::system::error_code ec;
    json::value body = json::parse(data, ec);
    if (ec)
    {
        throw ApplicationError(ApplicationError::ErrorCode::JsonParserErr);
    }
    
    auto parsing_status = util::Json_GetContains<int64_t>(body, "timeDelta");
    if (!parsing_status.has_value())
    {
        throw ApplicationError(ApplicationError::ErrorCode::JsonParserErr);
    }
    // Время нашли, прибавляем
    global::Settings::GetInstance().ChangeGlobalTime(static_cast<geometry::Time>(*parsing_status));
    geometry::Time time = *parsing_status / CONVERT_TO_SEC;
    Action(time);
    return *parsing_status;
}

void TimeActionUseCase::Execute(const std::chrono::milliseconds &period)
{
    geometry::Time time = period.count() / CONVERT_TO_SEC;
    Action(time);
}

void TimeActionUseCase::Action(geometry::Time period)
{
    for (game::GameSession &session : game_.GetSessions())
    {
        session.UpdateLoots(
            std::chrono::milliseconds(static_cast<int64_t>(period * CONVERT_TO_SEC)), 
            0,
            static_cast<unsigned int>(session.GetPlayersQty())
        );
        game::ProccessResult proccessResult = session.Proccess(period);
        // Тут все обрабатывать пора
        for (game::ProccessResult::Collision &proccess : proccessResult)
        {
            assert(proccess.dog_ptr_);
            Player *player = players_.FindByDog(proccess.dog_ptr_);
            if (proccess.GetType() == ProccessResult::ProccessType::ItemGet)
            {
                const auto &loots = player->GetSession()->GetLoots();
                loot::Loot::Type loot_type;
                if (auto it = loots.find(*proccess.loot_id_); it != loots.end())
                {
                    loot_type = it->second->GetType();
                }
                else
                {
                    // предмет уже кто-то взял
                    continue;
                }
                // Если забит багаж, но пользователь пришел на базу, он сначала скинет лут, потом сможет взять этот предмет!!!
                bool status = player->AddItem(*(*proccess.loot_id_), loot_type);
                if (status)
                {
                    player->GetSession()->RemoveLoot(*proccess.loot_id_);
                }
            }
            else
            {
                player->ClearBag();
            }
        }
    }
}

} // game