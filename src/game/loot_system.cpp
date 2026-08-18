#include "loot_system.h"

namespace game { namespace loot
{
    
void LootSystem::Update(std::chrono::milliseconds time_delta, unsigned current_loot_count, unsigned looter_count)
{
    unsigned new_loot_count = generator_->Generate(time_delta, static_cast<unsigned int>( loots_.size()), looter_count);
    
    for (unsigned i = 0; i < new_loot_count; ++i) {
        GenerateLoot();
    }
}

void LootSystem::GenerateLoot()
{
    Loot::Type loot_type = util::RandomValue<Loot::Type>(0, loot_types_count_ - 1);

    const auto &roads = map_->GetRoads();

    const auto &road = roads.at(util::RandomValue<size_t>(0, roads.size() - 1));

    Loot::Pos pos;
    if (road.IsHorizontal())
    {
        model::Coord max = std::max(road.GetStart().x, road.GetEnd().x);
        model::Coord min = std::min(road.GetStart().x, road.GetEnd().x);
        pos = {util::RandomValue<double>(min, max), static_cast<double>(road.GetStart().y)};
    }
    else
    {
        model::Coord max = std::max(road.GetStart().y, road.GetEnd().y);
        model::Coord min = std::min(road.GetStart().y, road.GetEnd().y);
        pos = {static_cast<double>(road.GetStart().x), util::RandomValue<double>(min, max)};
    }

    Loot::Id id = Loot::Id{loot_ind_++};

    loots_[id] = std::make_unique<Loot>(loot_type, pos);
}

} // loot
} // game
