#include "json_loader.h"
#include <fstream>
#include "json_utils.h"
#include "global_settings.h"
#include "game/types.h"

namespace json_loader {

namespace json = boost::json;
namespace sys = boost::system;


static void FindRoads(model::Map &map, const boost::json::array &roads_array)
{
    for (auto &road_obj : roads_array)
    {
        model::Road road;
        if (road_obj.as_object().contains("x1"))
        {
            road = model::Road( model::Road::HORIZONTAL,
                                {   static_cast<int>(road_obj.at("x0").as_int64()), 
                                    static_cast<int>(road_obj.at("y0").as_int64())},
                                static_cast<int>(road_obj.at("x1").as_int64()));
        }
        else if (road_obj.as_object().contains("y1"))
        {
            road = model::Road( model::Road::VERTICAL,
                                {   static_cast<int>(road_obj.at("x0").as_int64()), 
                                    static_cast<int>(road_obj.at("y0").as_int64())},
                                static_cast<int>(road_obj.at("y1").as_int64()));
        }
        else
        {
            assert(false);
        }
        map.AddRoad(road);
    }
}

static void FindBuilding(const boost::json::array &buildings_array, model::Map &map)
{
    for (auto &building_obj : buildings_array)
    {
        model::Point pos(static_cast<int>(building_obj.at("x").as_int64()),
                         static_cast<int>(building_obj.at("y").as_int64()));
        model::Size size(static_cast<int>(building_obj.at("w").as_int64()),
                         static_cast<int>(building_obj.at("h").as_int64()));
        map.AddBuilding(model::Building{model::Rectangle{pos, size}});
    }
}

static void FindOffice(const boost::json::array &offices_array, model::Map &map)
{
    for (auto &officeObject : offices_array)
    {
        model::Office::Id id(std::string(officeObject.at("id").as_string()));
        model::Office office(
            id,
            {static_cast<int>(officeObject.at("x").as_int64()),
             static_cast<int>(officeObject.at("y").as_int64())},
            {static_cast<int>(officeObject.at("offsetX").as_int64()),
             static_cast<int>(officeObject.at("offsetY").as_int64())});
        map.AddOffice(office);
    }
}

namespace {

void FindLoots(const boost::json::array &loots_array, model::Map &map)
{
    using Loot = model::LootConfig;
    for (const auto &lootObject : loots_array)
    {
        const auto& obj = lootObject.as_object();
        Loot::Id id(std::string(obj.at(Loot::NAME).as_string()));
        auto price = util::Json_GetContains<Loot::Value>(obj, Loot::PRICE);
        Loot loot(id, price.value_or(1));
        map.AddLootConfig(loot);
    }
}

}

json::array GetLootMap(const model::Map::Id &id)
{
    const std::filesystem::path json_path = game::global::Settings::GetInstance().GetConfigFilePath();
    std::ifstream inFile(json_path);
    std::string str{std::istreambuf_iterator<char>(inFile),
                std::istreambuf_iterator<char>()};

    sys::error_code ec;
    json::value val = json::parse(str, ec);
    auto obj = val.as_object();
    
    auto maps_array = obj.at("maps").as_array();

    for (auto& map_val : maps_array)
    {
        auto& map_obj = map_val.as_object();
        if (map_obj.at("id").as_string() == *id)
        {
            if (auto* loot = map_obj.if_contains("lootTypes"))
            { 
                return loot->as_array();
            }
            break;
        }
    }
    return {};
}

model::Game LoadGame(const std::filesystem::path& json_path) {
    // Загрузить содержимое файла json_path, например, в виде строки
    // Распарсить строку как JSON, используя boost::json::parse
    // Загрузить модель игры из файла
    model::Game game;

    if (!std::filesystem::exists(json_path))
    {
        throw std::invalid_argument("File not exist");
    }

    if (std::filesystem::is_directory(json_path))
    {
        throw std::invalid_argument("Not directory");
    }

    if (json_path.extension() != ".json")
    {
        throw std::invalid_argument("File not extention");
    }

    std::ifstream inFile(json_path);

    std::string str{std::istreambuf_iterator<char>(inFile),
                    std::istreambuf_iterator<char>()};


    sys::error_code ec;
    json::value val = json::parse(str, ec);

    if (ec)
    {
        throw std::runtime_error("JSON parse error: " + ec.message());
    }

    auto obj = val.as_object();
    
    std::optional<double> dogRetirementTime = util::Json_GetContains<double>(obj, "dogRetirementTime");
    game::global::Settings::GetInstance().SetDogRetirementTime(dogRetirementTime.value());

    geometry::Speed default_dog_speed = 1;
    if (auto temp = util::Json_GetContains<geometry::Speed>(obj, "defaultDogSpeed"))
    {
        default_dog_speed = *temp;
    }

    game::type::Capacity default_bag_capacity = 3;
    if (auto temp = util::Json_GetContains<game::type::Capacity>(obj, "defaultBagCapacity"))
    {
        default_bag_capacity = *temp;
    }

    auto maps_array = obj.at("maps").as_array();

    for (auto &mapObj : maps_array)
    {
        model::Map::Id id{std::string(mapObj.at("id").as_string())};

        geometry::Speed speed = default_dog_speed;
        if (auto temp = util::Json_GetContains<geometry::Speed>(mapObj, "dogSpeed"))
        {
            speed = *temp;
        }

        game::type::Capacity bag_capacity = default_bag_capacity;
        if (auto temp = util::Json_GetContains<game::type::Capacity>(mapObj, "bagCapacity"))
        {
            bag_capacity = *temp;
        }

        model::Map map(id, std::string(mapObj.at("name").as_string()), speed, bag_capacity);
        const auto roads_array = mapObj.at("roads").as_array();
        FindRoads(map, roads_array);
        
        const auto buildings_array = mapObj.at("buildings").as_array();
        FindBuilding(buildings_array, map);
        
        const auto offices_array = mapObj.at("offices").as_array();
        FindOffice(offices_array, map);

        // Добавляем лут
        const auto loots_array = mapObj.at("lootTypes").as_array();
        FindLoots(loots_array, map);

        game.AddMap(map);
    }

    // Добавить конфигурацию loot генератора
    auto lootObj = obj.at("lootGeneratorConfig").as_object();
    double period = util::Json_GetContains<double>(lootObj, "period").value();
    double probability = util::Json_GetContains<double>(lootObj, "probability").value();

    auto period_ms = std::chrono::milliseconds(static_cast<int64_t>(period * 1000.0));
    game.InitLootGen(period_ms, probability);

    return game;
}

}  // namespace json_loader
