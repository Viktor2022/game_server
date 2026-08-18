#include "use_cases.h"

#include <boost/url/url_view.hpp>
#include <boost/url/parse.hpp>
#include <unordered_map>
#include <string>

#include "../postgres/postgres.h"

namespace game {

namespace{

struct ParsingResult
{
    int start;
    int max_items;
};

int constexpr LIMIT = 100;

ParsingResult ParseQueryParams(const std::string& segment)
{
    std::unordered_map<std::string, std::string> params;    
    auto url = boost::urls::parse_relative_ref(segment).value();

    for (auto param : url.params()) {
        params[std::string(param.key)] = std::string(param.value);
    }
    ParsingResult res;
    res.start = params.count("start") ? std::stoi(params["start"]) : 0;
    res.max_items = params.count("maxItems") ? std::stoi(params["maxItems"]) : LIMIT;
    return res;
}

}

boost::json::value ListRecordsUseCase::Execute(const std::string &data) const
{
    if (!database_)
    {
        return {};
    }
    ParsingResult parsing = ParseQueryParams(data);
    if (parsing.start < 0 || parsing.max_items > LIMIT)
    {
        throw ApplicationError(ApplicationError::ErrorCode::InvalidValue);
    }
    boost::json::array result;
    // // Для отладки
    // for (int i = 0; i < parsing.max_items; i++)
    // {
    //     result.push_back({
    //         {"name", "Vita"},
    //         {"score", i},
    //         {"playTime", 100 + 100 * i}
    //     });
    // }
    auto players_list = database_->Create().GetPlayers(parsing.start, parsing.max_items);
    for (const auto &player : players_list)
    {
        result.push_back({
            {"name", player.name_},
            {"score", player.score_},
            {"playTime", player.play_time_ms_},
        });
    }
    return result;
}

} // game
