#pragma once

#include <cstdint>
#include <string>
#include <tagged.h>
#include "geometry.h"
#include "util.h"
#include <chrono>

namespace game
{

class Character
{
public:
    struct State
    {
        State() = default;
        State(geometry::Point2D pos) : pos_{pos}{};

        geometry::Point2D pos_ = {0, 0};
        geometry::Speed2D speed_ = {0, 0};
        geometry::Dir dir_ = {geometry::Dir::U};
    };

    using Id = util::Tagged<std::uint64_t, Character>;
    Character() = default;
    explicit Character(Id id, geometry::Point2D pos) : 
    id_{id},
    state_(pos)
    {} 

    Id GetId() const
    {
        return id_;
    }

    geometry::Point2D GetPosition() const
    {
        return state_.pos_;
    }
    
    geometry::Speed2D GetSpeed() const
    {
        // if (state_.)
        return state_.speed_;
    }

    geometry::Dir GetDir() const
    {
        return state_.dir_;
    }

    void SetSpeed(const geometry::Speed2D &speed)
    {
        state_.speed_ = speed;
    }
    void SetDir(geometry::Dir dir)
    {
        state_.dir_ = dir;
    }

    void SetPosition(const geometry::Point2D &pos)
    {
        state_.pos_ = pos;
    }

private:
    const Id id_{0};
    State state_;
};

class Dog : public Character
{
public:
    using Id = Id;
    Dog() = default;
    explicit Dog(Id id, const std::string &name, const geometry::Point2D &init_pos) :
    Character(id, init_pos),
    name_{name}
    {
        
    }

    // Для тестирования выделена отдельная переменная

    void SetTestActionTime(geometry::Time time){test_last_action_time_ = time;}
    geometry::Time GetTestActionTime() const {return test_last_action_time_;}

    std::string_view GetName() const
    {
        return name_;
    }

    void UpdateTimeStoping()
    {
        last_action_time_ = std::chrono::steady_clock::now();
    }

    std::chrono::steady_clock::time_point GetLastActionTime() const
    {
        return last_action_time_;
    }

private:
    const std::string name_;
    std::chrono::steady_clock::time_point last_action_time_ = std::chrono::steady_clock::now();
    geometry::Time test_last_action_time_ = 0;
};

} // game
