#include "parser.h"
namespace parser
{

using namespace std::literals; 

[[nodiscard]] std::optional<Args> ParsingCommandLine(int argc, const char *const argv[])
{
    namespace po = boost::program_options;

    po::options_description desc{"All options"};

    Args args;
    desc.add_options()
        // Добавляем опцию --help и её короткую версию -h
        ("help,h", "Show help")
        ("config-file,c", po::value(&args.config_file_path)->value_name("file"), "Config file")
        ("www-root,w", po::value(&args.static_dir_path)->value_name("dir"), "Static dir")
        ("tick-period,t", po::value(&args.tick_period)->value_name("ms"), "Period for tick")
        ("state-file", po::value(&args.state_file_path)->value_name("file"), "State file")
        ("save-state-period", po::value(&args.save_state_periods)->value_name("ms"), "Period for save state")
        ("randomize-spawn-points", po::bool_switch(&args.rundom_spawn_point)->value_name("bool"), "Spawn dogs at random positions");
    // variables_map хранит значения опций после разбора
    po::variables_map vm;
    po::store(po::parse_command_line(argc, argv, desc), vm);
    po::notify(vm);
    
    if (vm.contains("help"))
    {
        std::cout << desc << std::endl;
        return std::nullopt;
    }

    // Проверяем наличие опций src и dst
    if (!vm.contains("config-file"s)) {
        throw std::runtime_error("Config file not indicate"s);
    }
    if (!vm.contains("www-root"s)) {
        throw std::runtime_error("Static dir not indicate"s);
    }
    if (!vm.contains("tick-period"s)) {
        args.tick_period = 0;
    }

    return args;
}

} // parser