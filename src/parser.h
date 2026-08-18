#pragma once

#include <boost/program_options.hpp>

#include <iostream>
#include <optional>
#include <vector>


namespace parser
{

struct Args
{
    std::string config_file_path;
    std::string static_dir_path;
    std::string state_file_path;
    int save_state_periods = 0;
    int tick_period = 0;
    bool rundom_spawn_point = false;
};

[[nodiscard]] std::optional<Args> ParsingCommandLine(int argc, const char *const argv[]);

}
