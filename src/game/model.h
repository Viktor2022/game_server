#pragma once
#include <string>
#include <unordered_map>
#include <map>
#include <vector>
#include <algorithm>
#include <cmath>

#include "tagged.h"
#include "game/geometry.h"
#include "game/types.h"

#include <deque>

namespace model {

inline constexpr double HALF_WIDTH = 0.4;
inline constexpr double EPS = 1e-9;

using Dimension = int;
using Coord = Dimension;

struct Point {
    Coord x, y;
};

inline std::ostream &operator<<(std::ostream &os, const Point &point)
{
    os << point.x << ", " << point.y;
    return os;
}

struct Size {
    Dimension width, height;
};

struct Rectangle {
    Point position;
    Size size;
};

struct Offset {
    Dimension dx, dy;
};

class LootConfig
{
public:
    using Value = size_t;
    using Id = util::Tagged<std::string, LootConfig>;
    LootConfig(Id &id, Value price) :
        id_{id},
        price_{price}
    {}

    Value GetPrice() const
    {
        return price_;
    }

    inline static const std::string NAME = "name";
    inline static const std::string PRICE = "value";
private:
    // это и есть тип
    Id id_;
    Value price_;
};

class Road {
    struct HorizontalTag {
        explicit HorizontalTag() = default;
    };

    struct VerticalTag {
        explicit VerticalTag() = default;
    };

public:
    constexpr static HorizontalTag HORIZONTAL{};
    constexpr static VerticalTag VERTICAL{};

    Road() = default;

    Road(HorizontalTag, Point start, Coord end_x) noexcept
        : start_{start}
        , end_{end_x, start.y} {
    }

    Road(VerticalTag, Point start, Coord end_y) noexcept
        : start_{start}
        , end_{start.x, end_y} {
    }

    bool IsHorizontal() const noexcept {
        return start_.y == end_.y;
    }

    bool IsVertical() const noexcept {
        return start_.x == end_.x;
    }

    Point GetStart() const noexcept {
        return start_;
    }

    Point GetEnd() const noexcept {
        return end_;
    }

private:
    Point start_;
    Point end_;
};

class RoadIndex {
public:
    struct MoveResult {
        geometry::Point2D new_position;
        bool stopped_at_boundary = false;  // если true — скорость нужно обнулить
    };

    void AddRoad(const Road& road) {
        roads_.push_back(road);
        const size_t idx = roads_.size() - 1;

        if (road.IsHorizontal()) {
            horizontal_by_y_[road.GetStart().y].push_back(idx);
        } else {
            vertical_by_x_[road.GetStart().x].push_back(idx);
        }
    }

MoveResult Move(const geometry::Point2D& from, const geometry::Point2D& to) const
{
    const double dx = to.x - from.x;
    const double dy = to.y - from.y;

    // Стоим
    if (std::abs(dx) < EPS && std::abs(dy) < EPS) {
        return {from, false};
    }

    // Диагональ запрещена
    if (std::abs(dx) >= EPS && std::abs(dy) >= EPS) {
        return {from, false};
    }

    // =========================
    // Движение по X
    // =========================
    if (std::abs(dx) >= EPS) {
        // 1) Если уже на горизонтальной дороге — едем по ней
        if (const Road* hroad = FindHorizontalRoad(from)) {
            const auto start = hroad->GetStart();
            const auto end = hroad->GetEnd();

            const double min_x = std::min(start.x, end.x) - HALF_WIDTH;
            const double max_x = std::max(start.x, end.x) + HALF_WIDTH;

            double new_x = to.x;
            bool stopped = false;

            if (new_x < min_x) {
                new_x = min_x;
                stopped = true;
            } else if (new_x > max_x) {
                new_x = max_x;
                stopped = true;
            }

            return {{new_x, from.y}, stopped};
        }

        // 2) Иначе, если стоим на вертикальной дороге —
        //    можно смещаться только в пределах её ширины
        if (const Road* vroad = FindVerticalRoad(from)) {
            const double road_x = static_cast<double>(vroad->GetStart().x);

            const double min_x = road_x - HALF_WIDTH;
            const double max_x = road_x + HALF_WIDTH;

            double new_x = to.x;
            bool stopped = false;

            if (new_x < min_x) {
                new_x = min_x;
                stopped = true;
            } else if (new_x > max_x) {
                new_x = max_x;
                stopped = true;
            }

            return {{new_x, from.y}, stopped};
        }

        // Вообще не на дороге
        return {from, false};
    }

    // =========================
    // Движение по Y
    // =========================
    // 1) Если уже на вертикальной дороге — едем по ней
    if (const Road* vroad = FindVerticalRoad(from)) {
        const auto start = vroad->GetStart();
        const auto end = vroad->GetEnd();

        const double min_y = std::min(start.y, end.y) - HALF_WIDTH;
        const double max_y = std::max(start.y, end.y) + HALF_WIDTH;

        double new_y = to.y;
        bool stopped = false;

        if (new_y < min_y) {
            new_y = min_y;
            stopped = true;
        } else if (new_y > max_y) {
            new_y = max_y;
            stopped = true;
        }

        return {{from.x, new_y}, stopped};
    }

    // 2) Иначе, если стоим на горизонтальной дороге —
    //    можно смещаться только в пределах её ширины
    if (const Road* hroad = FindHorizontalRoad(from)) {
        const double road_y = static_cast<double>(hroad->GetStart().y);

        const double min_y = road_y - HALF_WIDTH;
        const double max_y = road_y + HALF_WIDTH;

        double new_y = to.y;
        bool stopped = false;

        if (new_y < min_y) {
            new_y = min_y;
            stopped = true;
        } else if (new_y > max_y) {
            new_y = max_y;
            stopped = true;
        }

        return {{from.x, new_y}, stopped};
    }

    // Вообще не на дороге
    return {from, false};
}

private:
    const Road* FindHorizontalRoad(const geometry::Point2D& p) const {
        // Горизонтальная дорога имеет целочисленный y
        // Подходят только такие y, что |p.y - y| <= 0.4
        const int min_y = static_cast<int>(std::ceil(p.y - HALF_WIDTH));
        const int max_y = static_cast<int>(std::floor(p.y + HALF_WIDTH));

        for (int y = min_y; y <= max_y; ++y) {
            auto it = horizontal_by_y_.find(y);
            if (it == horizontal_by_y_.end()) {
                continue;
            }

            for (size_t idx : it->second) {
                const Road& road = roads_[idx];

                const double x1 = std::min(road.GetStart().x, road.GetEnd().x) - HALF_WIDTH;
                const double x2 = std::max(road.GetStart().x, road.GetEnd().x) + HALF_WIDTH;

                if (p.x >= x1 - EPS && p.x <= x2 + EPS) {
                    return &road;
                }
            }
        }

        return nullptr;
    }

    const Road* FindVerticalRoad(const geometry::Point2D& p) const {
        // Вертикальная дорога имеет целочисленный x
        // Подходят только такие x, что |p.x - x| <= 0.4
        const int min_x = static_cast<int>(std::ceil(p.x - HALF_WIDTH));
        const int max_x = static_cast<int>(std::floor(p.x + HALF_WIDTH));

        for (int x = min_x; x <= max_x; ++x) {
            auto it = vertical_by_x_.find(x);
            if (it == vertical_by_x_.end()) {
                continue;
            }

            for (size_t idx : it->second) {
                const Road& road = roads_[idx];

                const double y1 = std::min(road.GetStart().y, road.GetEnd().y) - HALF_WIDTH;
                const double y2 = std::max(road.GetStart().y, road.GetEnd().y) + HALF_WIDTH;

                if (p.y >= y1 - EPS && p.y <= y2 + EPS) {
                    return &road;
                }
            }
        }

        return nullptr;
    }

private:
    std::vector<Road> roads_;

    // y -> список индексов горизонтальных дорог
    std::unordered_map<int, std::vector<size_t>> horizontal_by_y_;

    // x -> список индексов вертикальных дорог
    std::unordered_map<int, std::vector<size_t>> vertical_by_x_;
};


class Building {
public:
    explicit Building(Rectangle bounds) noexcept
        : bounds_{bounds} {
    }

    const Rectangle& GetBounds() const noexcept {
        return bounds_;
    }

private:
    Rectangle bounds_;
};

class Office {
public:
    using Id = util::Tagged<std::string, Office>;

    Office(Id id, Point position, Offset offset) noexcept
        : id_{std::move(id)}
        , position_{position}
        , offset_{offset} {
    }

    const Id& GetId() const noexcept {
        return id_;
    }

    Point GetPosition() const noexcept {
        return position_;
    }

    Offset GetOffset() const noexcept {
        return offset_;
    }

private:
    Id id_;
    Point position_;
    Offset offset_;
};

class Map {
public:
    using Id = util::Tagged<std::string, Map>;
    using Roads = std::vector<Road>;
    using Buildings = std::vector<Building>;
    using Offices = std::vector<Office>;
    using LootConfigs = std::vector<LootConfig>;

    Map(Id id, std::string name, geometry::Speed speed, game::type::Capacity bag_capacity) noexcept
        : id_(std::move(id))
        , name_(std::move(name))
        , speed_(speed)
        , bag_capacity_(bag_capacity)
        {}

    const Id& GetId() const noexcept {
        return id_;
    }

    const std::string& GetName() const noexcept {
        return name_;
    }

    const Buildings& GetBuildings() const noexcept {
        return buildings_;
    }

    const Roads& GetRoads() const noexcept {
        return roads_;
    }

    const Offices& GetOffices() const noexcept {
        return offices_;
    }

    size_t GetLootsType() const
    {
        return loots_.size();
    }

    size_t GetPrice(size_t type) const
    {
        assert(type < loots_.size());
        return loots_.at(type).GetPrice();
    }

    game::type::Capacity GetBagCapacity() const
    {
        return bag_capacity_;
    }

    void AddRoad(const Road& road) {
        roads_.emplace_back(road);
        roads_ind_.AddRoad(roads_.back());
    }

    void AddBuilding(const Building& building) {
        buildings_.emplace_back(building);
    }

    void AddLootConfig(const LootConfig& loot) {
        loots_.emplace_back(loot);
    }

    void AddOffice(Office office);

    geometry::Speed GetSpeed() const
    {
        return speed_;
    }

    RoadIndex::MoveResult GetNewPos(const geometry::Point2D& from, const geometry::Point2D& to) const
    {
        return roads_ind_.Move(from, to);
    }

private:
    using OfficeIdToIndex = std::unordered_map<Office::Id, size_t, util::TaggedHasher<Office::Id>>;

    Id id_;
    std::string name_;
    geometry::Speed speed_;
    game::type::Capacity bag_capacity_;
    Roads roads_;
    RoadIndex roads_ind_;
    Buildings buildings_;
    Offices offices_;
    LootConfigs loots_;

    OfficeIdToIndex warehouse_id_to_index_;


};

}  // namespace model
