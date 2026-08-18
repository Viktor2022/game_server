#pragma once

#include "game/geometry.h"
#include "tagged.h"
#include "game/loot_generator.h"
#include "game/model.h"
#include "game/util.h"

#include <cstdint>
#include <unordered_map>
#include <memory>

namespace game { namespace loot
{

class Loot
{
public:
    using Id = util::Tagged<uint64_t, Loot>;
    using Type = uint64_t;
    using Pos = geometry::Point2D;

    Loot() = default;

    Loot(const Type type, const Pos &pos) : type_{type}, pos_{pos}{};

    Type GetType() const
    {
        return type_;
    }

    Pos GetPos() const
    {
        return pos_;
    }

    template<typename Archive>
    void serialize(Archive &ar, unsigned int)
    {
        ar & type_;
        ar & pos_;
    }

private:
    Type type_ = {};
    Pos pos_ = {};
};

class LootSystem
{
public:
    LootSystem(
        const model::Map *map,
        loot_gen::LootGenerator *generator,
        Loot::Type loot_types_count)
        : loot_types_count_{loot_types_count}
        , map_{map}
        , generator_{generator}
    {}

    LootSystem(const LootSystem&) = delete;
    LootSystem& operator=(const LootSystem&) = delete;
    LootSystem(LootSystem&&) = default;

    void AddLoot(Loot::Id id, const Loot &loot)
    {
        loots_[id] = std::make_unique<Loot>(loot.GetType(), loot.GetPos());
    }

    uint64_t GetLootInd() const
    {
        return loot_ind_;
    }

    void SetLootInd(uint64_t ind)
    {
        loot_ind_ = ind;
    }

    uint64_t GetLootTypesCount() const
    {
        return loot_types_count_;
    }

    void SetLootTypesCount(uint64_t types_count)
    {
        loot_types_count_ = types_count;
    }
    
    void Update(
        std::chrono::milliseconds time_delta,
        [[maybe_unused]] unsigned current_loot_count,
        unsigned looter_count);

    // Получить все трофеи
    const std::unordered_map<Loot::Id, std::unique_ptr<Loot>, util::TaggedHasher<Loot::Id>> &GetLoots() const
    {
        return loots_;
    }
    

    void RemoveLoot(Loot::Id id)
    {
        loots_.erase(id);
    }

private:
    uint64_t loot_ind_ = 0;
    Loot::Type loot_types_count_;   // Количество типов предметов
    const model::Map *map_;
    loot_gen::LootGenerator *generator_;
    std::unordered_map<Loot::Id, std::unique_ptr<Loot>, util::TaggedHasher<Loot::Id>> loots_;

    void GenerateLoot();
};

} // loot
} // game