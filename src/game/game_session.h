#pragma once

#include "dog.h"
#include "model.h"
#include "loot_system.h"
#include "game/collision_detector.h"

#include <memory>
#include <vector>
#include <optional>


#include <unordered_map>
#include <cstdint>
#include <cassert>
#include <stdexcept>
#include <string_view>

namespace game
{

class ProccessResult
{
public:
    enum class ProccessType
    {
        ItemGet,
        ItemHandBase
    };

    struct Collision
    {
        Dog *dog_ptr_;
        ProccessType type_;
        std::optional<loot::Loot::Id> loot_id_;

        Dog *GetDog() { return dog_ptr_; }
        ProccessType GetType() { return type_; }
        std::optional<loot::Loot::Id> GetLootId() { return loot_id_; }
    };

    void AddEvent(Dog * dog_ptr, ProccessType type, loot::Loot::Id lootId)
    {
        res_.emplace_back(Collision{dog_ptr, type, lootId});
    }

    void AddEvent(Dog * dog_ptr, ProccessType type)
    {
        res_.emplace_back(Collision{dog_ptr, type, {}});
    }

    auto begin(){return res_.begin();}
    auto end(){return res_.end();}

    auto begin() const{return res_.begin();}
    auto end() const {return res_.end();}

    Collision &operator[](size_t ind){return res_[ind];}
    const Collision &operator[](size_t ind)const {return res_[ind];}
    
private:
    std::vector<Collision> res_;

};


/**
 * \brief Сеанс игры
 * 
 */
class GameSession
{
    
public:
    using Id = util::Tagged<uint64_t, GameSession>;

    GameSession(
        Id id,
        const model::Map *map,
        loot_gen::LootGenerator *generator):
        id_{id},
        map_{map},
        loot_control_(map, generator, map->GetLootsType())
    {};

    GameSession(
        Id id,
        const model::Map *map,
        loot::LootSystem &&loot_control):
        id_{id},
        map_{map},
        loot_control_(std::move(loot_control))
    {};


    GameSession(const GameSession&) = delete;
    GameSession& operator=(const GameSession&) = delete;
    GameSession(GameSession&&) = default;  // перемещение разрешаем

    Dog &AddDog(const std::string &name, geometry::Point2D &init_pos);

    void AddDog(Dog &&dog);

    bool RemoveDog(Dog *dogPtr);

    Id GetId() const
    {
        return id_;
    }

    Dog *GetDog(Dog::Id ind);

    const Dog *GetDog(Dog::Id ind) const
    {
        return const_cast<GameSession *>(this)->GetDog(ind);
    }

    const std::unordered_map<Dog::Id, Dog, util::TaggedHasher<Dog::Id>> &GetDogs() const
    {
        return dogs_;
    }

    std::unordered_map<Dog::Id, Dog, util::TaggedHasher<Dog::Id>> &GetDogs()
    {
        return dogs_;
    }

    uint64_t GetDogInd() const
    {
        return dog_ind_;
    }

    void SetDogInd(uint64_t ind)
    {
        dog_ind_ = ind;
    }

    size_t GetPlayersQty() const
    {
        return dogs_.size();
    }

    bool SessionFull() const
    {
        return false;
    }

    const std::string &GetMapName() const
    {
        return map_->GetName();
    }
    const model::Map::Id &GetMapId() const
    {
        return map_->GetId();
    }

    type::Capacity GetBagCapacity() const
    {
        return map_->GetBagCapacity();
    }

    geometry::Speed GetMapSpeed() const
    {
        return map_->GetSpeed();
    }

    model::RoadIndex::MoveResult GetNewPos(const geometry::Point2D& from, const geometry::Point2D& to)
    {
        return map_->GetNewPos(from, to);
    }

    const std::unordered_map<loot::Loot::Id, std::unique_ptr<loot::Loot>, util::TaggedHasher<loot::Loot::Id>> &GetLoots() const
    {
        return loot_control_.GetLoots();
    }

    size_t GetPrice(size_t type) const
    {
        return map_->GetPrice(type);
    }

    void UpdateLoots(
        std::chrono::milliseconds time_delta,
        [[maybe_unused]] unsigned current_loot_count,
        unsigned looter_count)
    {
        loot_control_.Update(time_delta, current_loot_count, looter_count);
    }

    void RemoveLoot(loot::Loot::Id id)
    {
        loot_control_.RemoveLoot(id);
    }

    const loot::LootSystem &GetLootSystem() const
    {
        return loot_control_;
    }

    ProccessResult Proccess(geometry::Time period);

private:
    Id id_;
    const model::Map *map_;
    std::unordered_map<Dog::Id, Dog, util::TaggedHasher<Dog::Id>> dogs_;
    std::unordered_map<std::string_view, Dog::Id> exist_dogs_;
    
    loot::LootSystem loot_control_;

    uint64_t dog_ind_ = 0;

    bool removeDog(Dog::Id ind);
   
};

} // game

