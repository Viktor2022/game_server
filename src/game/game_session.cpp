#include "game_session.h"
#include <global_settings.h>

namespace game
{

static constexpr geometry::Coord ITEM_WIDTH = 0;
static constexpr geometry::Coord GATHERER_WIDTH = 0.6;
static constexpr geometry::Coord OFFICE_WIDTH = 0.5;

using namespace collision_detector;

class ItemGatherer : public collision_detector::ItemGathererProvider {
public:
    ItemGatherer(std::vector<collision_detector::Item> items,
                 std::vector<collision_detector::Gatherer> gatherers)
        : items_(std::move(items))
        , gatherers_(std::move(gatherers))
        {}

    size_t ItemsCount() const override
    {
        return items_.size();
    }

    collision_detector::Item GetItem(size_t idx) const override
    {
        return items_.at(idx);
    }

    size_t GatherersCount() const override
    {
        return gatherers_.size();
    }

    collision_detector::Gatherer GetGatherer(size_t idx) const override
    {
        return gatherers_.at(idx);
    }

private:
    std::vector<collision_detector::Item> items_;
    std::vector<collision_detector::Gatherer> gatherers_;
};


Dog &GameSession::AddDog(const std::string &name, geometry::Point2D &init_pos)
{
    Dog::Id ind = Dog::Id{dog_ind_++};
    
    auto [it, inserted] = dogs_.emplace(ind, Dog(ind, name, init_pos));
    
    exist_dogs_.emplace(it->second.GetName(), ind);
    return it->second;
}

void GameSession::AddDog(Dog &&dog)
{
    auto [it, status] = dogs_.insert({dog.GetId(), std::move(dog)});
    assert(status);
    exist_dogs_.emplace(it->second.GetName(), it->first);
}

bool GameSession::RemoveDog(Dog *dogPtr)
{
    Dog::Id dog_id = dogPtr->GetId();
    return removeDog(dog_id);
}

Dog *GameSession::GetDog(Dog::Id ind)
{
    Dog *res = nullptr;
    if (auto it = dogs_.find(ind); it != dogs_.end())
    {
        res = &it->second;
    }
    return res;
}

ProccessResult GameSession::Proccess(geometry::Time period)
{
    using namespace collision_detector;

    std::vector<Gatherer> gatherers;
    std::vector<Item> items;
    
    std::vector<Dog *> dogInfo;
    size_t dogInd = 0;
    for (auto &[id, dog] : dogs_)
    {
        auto start_pos = dog.GetPosition();
        auto speed = dog.GetSpeed();

        geometry::Point2D newPos(start_pos.x + speed.x * period, start_pos.y + speed.y * period);
        auto stop_pos = GetNewPos(start_pos, newPos);
        if (stop_pos.stopped_at_boundary)
        {
            dog.SetSpeed({0, 0});
            dog.SetDir(geometry::Dir::S);
        }

        // Обновляем время, если скорость не нулевая или изменилась
        if (dog.GetSpeed() != geometry::Speed2D{0,0} || stop_pos.stopped_at_boundary)
        {   
            dog.UpdateTimeStoping();
            if (auto &settings = global::Settings::GetInstance(); !settings.TickOnServer())
            {
                dog.SetTestActionTime(settings.GetGlobalTime());
            }
        }

        dog.SetPosition(stop_pos.new_position);

        gatherers.emplace_back(Gatherer{start_pos, stop_pos.new_position, GATHERER_WIDTH});
        dogInfo.push_back(&dog);
        dogInd++;
    }

    std::vector<loot::Loot::Id> lootInfo;
    size_t lootInd = 0;
    for (auto & [id, loot] : loot_control_.GetLoots())
    {
        items.emplace_back(Item{loot->GetPos(), ITEM_WIDTH});
        lootInfo.push_back(id);
        lootInd++;
    }
    // индекс, где закончились предметы
    size_t loot_count = items.size();

    for (const auto& office : map_->GetOffices())
    {   
        items.push_back(
            {
                {
                    static_cast<geometry::Coord>(office.GetPosition().x), 
                    static_cast<geometry::Coord>(office.GetPosition().y)
                },
                OFFICE_WIDTH
            }
        );
    }
    
    ItemGatherer collisionObj(items, gatherers);

    std::vector<GatheringEvent> events = FindGatherEvents(collisionObj);

    std::sort(events.begin(), events.end(),
    [](const auto& a, const auto& b) { return a.time < b.time; });

    ProccessResult result;
    
    try
    {
        using ProccessType = ProccessResult::ProccessType;
        for (auto &event : events)
        {
            Dog *dog = dogInfo[event.gatherer_id];
            ProccessResult::ProccessType type = event.item_id >= loot_count ? ProccessType::ItemHandBase : ProccessType::ItemGet;
            if (type == ProccessResult::ProccessType::ItemGet)
            {
                loot::Loot::Id lootId = lootInfo.at(event.item_id);
                result.AddEvent(dog, type, lootId);
            }
            else
            {
                result.AddEvent(dog, type);
            }
            
        }
    }
    catch(const std::exception &err)
    {
        std::cout << err.what();
        throw err;
    }

    return result;
}

bool GameSession::removeDog(Dog::Id ind)
{
    if (auto it = dogs_.find(ind); it != dogs_.end())
    {
        exist_dogs_.erase(it->second.GetName());
        dogs_.erase(it);
        return true;
    }
    return false;
}
    
} // game