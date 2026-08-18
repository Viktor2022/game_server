#pragma once

namespace game { namespace global
{

class Settings
{
public:

    static Settings &GetInstance()
    {
        static Settings obj;
        return obj;
    }

    Settings(const Settings &) = delete;
    Settings(Settings &&) = delete;
    Settings &operator=(const Settings &) = delete;

    void SetSettings(bool tick_on_server, bool random_spawn_dog, const std::string &config_file_path)
    {
        tick_on_server_ = tick_on_server;
        random_spawn_dog_ = random_spawn_dog;
        config_file_path_ = config_file_path;
    }

    bool TickOnServer() const
    {
        return tick_on_server_;
    }
   
    bool RandomSpawnDog() const
    {
        return random_spawn_dog_;
    }

    std::string GetConfigFilePath() const
    {
        return config_file_path_;
    }

    double GetDogRetirementTime() const
    {
        return dogRetirementTime_;
    }

    void SetDogRetirementTime(double time){dogRetirementTime_ = time;}


    void ChangeGlobalTime(geometry::Time delta) {global_time_ += delta;}

    geometry::Time GetGlobalTime() const {return global_time_;}

private:
    bool tick_on_server_ = false;   ///< Время на сервере меняется самостоятельно
    bool random_spawn_dog_ = false; ///< Случайная точка создания собаки
    std::string config_file_path_;
    double dogRetirementTime_ = 0;  ///< Максимальное время бездействия пса
    geometry::Time global_time_ = 0;
    Settings() = default;
};


} // game
} // game