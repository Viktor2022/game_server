#include "use_cases.h"

#include "json_loader.h"

namespace game
{

namespace json = boost::json;

static json::value RoadToJson(const model::Road &road)
{
    json::object road_obj;
    
    // В зависимости от типа дороги
    if (road.IsHorizontal()) {
        road_obj["x0"] = road.GetStart().x;
        road_obj["y0"] = road.GetStart().y;
        road_obj["x1"] = road.GetEnd().x;
    } else { // вертикальная
        road_obj["x0"] = road.GetStart().x;
        road_obj["y0"] = road.GetStart().y;
        road_obj["y1"] = road.GetEnd().y;
    }
    
    return road_obj;
}

static json::value BuildingToJson(const model::Building &building)
{
    json::object building_obj;
    building_obj["x"] = building.GetBounds().position.x;
    building_obj["y"] = building.GetBounds().position.y;
    building_obj["w"] = building.GetBounds().size.width;
    building_obj["h"] = building.GetBounds().size.height;
    return building_obj;
}

static json::value OfficeToJson(const model::Office &office)
{
    json::object office_obj;
    office_obj["id"] = std::string(*office.GetId());
    office_obj["x"] = office.GetPosition().x;
    office_obj["y"] = office.GetPosition().y;
    office_obj["offsetX"] = office.GetOffset().dx;
    office_obj["offsetY"] = office.GetOffset().dy;
    return office_obj;
}


boost::json::value GetMapUseCase::Execute(const std::string &id) const
{
    model::Map::Id idMap{id};
    auto map = game_.FindMap(idMap);
    if (!map)
    {
        throw ApplicationError(ApplicationError::ErrorCode::MapNotFound);
    }
    return MakeMapJson(*map);
}

boost::json::value GetMapUseCase::MakeMapJson(const model::Map &map) const
{
    json::object map_obj;
    
    // Основные поля
    map_obj["id"] = std::string(*map.GetId());
    map_obj["name"] = std::string(map.GetName());
    
    // Дороги
    json::array roads_array;
    for (const auto& road : map.GetRoads()) {
        roads_array.push_back(RoadToJson(road));
    }
    map_obj["roads"] = std::move(roads_array);
    
    // Здания
    json::array buildings_array;
    for (const auto& building : map.GetBuildings()) {
        buildings_array.push_back(BuildingToJson(building));
    }
    map_obj["buildings"] = std::move(buildings_array);
    
    // Офисы
    json::array offices_array;
    for (const auto& office : map.GetOffices()) {
        offices_array.push_back(OfficeToJson(office));
    }
    map_obj["offices"] = std::move(offices_array);
    
    // Добавить лут прямо из файла
    map_obj["lootTypes"] = std::move(json_loader::GetLootMap(map.GetId()));


    return map_obj;
}

} // game
