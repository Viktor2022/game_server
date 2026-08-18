#pragma once

#include "game/game_service.h"
#include "game_state_saver.hpp"
#include <filesystem>
#include <memory>

namespace game
{


class SerializingListener : public ApplicationListener
{
public:
    SerializingListener() = default;
    SerializingListener(
        std::filesystem::path state_file_path,
        std::chrono::milliseconds save_period,
        std::shared_ptr<GameStateSaver> saver) :
        save_period_{save_period},
        state_file_path_{state_file_path},
        saver_{saver}
        {}

    void Tick(std::chrono::milliseconds delta) override;
private:
    std::chrono::milliseconds time_since_save_;
    std::chrono::milliseconds save_period_;
    std::filesystem::path state_file_path_;
    std::filesystem::path temp_file_path_;
    std::shared_ptr<GameStateSaver> saver_;
};

} // game
