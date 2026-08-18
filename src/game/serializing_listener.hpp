#pragma once

#include "game/game_service.h"

namespace game
{


class SerializingListener : public ApplicationListener
{
public:
    void Tick(std::chrono::milliseconds delta) override;
private:
    std::chrono::milliseconds time_since_save_;
    std::chrono::milliseconds save_period_;
};

} // game
