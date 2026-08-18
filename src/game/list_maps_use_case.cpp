#include "use_cases.h"

namespace game
{

namespace json = boost::json;

boost::json::value ListMapsUseCase::Execute() const
{
    return std::move(MakeMapsListJson());
}

boost::json::value ListMapsUseCase::MakeMapsListJson() const
{
    json::array maps_array;
    const auto& maps = game_.GetMaps();
    for (const auto& map : maps)
    {
        json::object map_obj;
        map_obj["id"] = std::string(*map.GetId()); 
        map_obj["name"] = map.GetName();
        maps_array.push_back(std::move(map_obj));
    }
    return maps_array;
}
    
} // game
