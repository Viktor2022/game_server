#include "sdk.h"

//
#include <boost/asio/io_context.hpp>
#include <boost/asio/signal_set.hpp>
#include <iostream>
#include <thread>

#include <cassert>

#include "json_loader.h"
#include "static_files.h"
#include "request_handler.h"
#include "game/serializing_listener.h"

#include "postgres/postgres.h"

#include "logger.h"
#include "parser.h"
#include "ticker.h"
#include "global_settings.h"

using namespace std::literals;
namespace sys = boost::system;
namespace net = boost::asio;

namespace {

constexpr const char DB_URL_ENV_NAME[]{"GAME_DB_URL"};

std::string GetConfigFromEnv() {
#ifdef WIN32
    // На Windows для тестов хардкодом
    return std::string{"postgres://postgres:root@localhost:5432/retired_players"};
#else
    // Затем переменную окружения
    if (const auto* url = std::getenv(DB_URL_ENV_NAME)) {
        return std::string{url};
    }
    throw std::runtime_error(DB_URL_ENV_NAME + " environment variable not found"s);
#endif
}


Logger &logger = Logger::GetInstance();

// Запускает функцию fn на n потоках, включая текущий
template <typename Fn>
void RunWorkers(unsigned n, const Fn& fn) {
    n = std::max(1u, n);
    std::vector<std::jthread> workers;
    workers.reserve(n - 1);
    // Запускаем n-1 рабочих потоков, выполняющих функцию fn
    while (--n) {
        workers.emplace_back(fn);
    }
    fn();
}

}  // namespace

int main(int argc, const char* argv[]) {

    std::optional<parser::Args> args;
    try
    {
        if (args = parser::ParsingCommandLine(argc, argv); !args)
        {
            return EXIT_SUCCESS;
        }
    }
    catch (const std::exception& ec)
    {
        std::cout << ec.what() << std::endl;
        return EXIT_FAILURE;
    }

    try {
        const auto args_params = args.value();
        
        // 1. Загружаем карту из файла и построить модель игры
        game::GameService app (json_loader::LoadGame(args_params.config_file_path));
        static_files::StaticFiles game_files(args_params.static_dir_path);
        
        auto game_state_saver = std::make_shared<game::GameStateSaver>(app);

        game::SerializingListener listener;

        // Проверка, нужно ли сохранять файлы
        if (!args_params.state_file_path.empty())
        {
            try
            {
                bool statusLoad = game_state_saver->Load(args_params.state_file_path);
                if (statusLoad)
                {
                    json::value data{
                        {"Wrn:", "Load server"},
                    };
                    Logger::GetInstance().Log(data, "Cannot open file for reading: " + args_params.state_file_path);
                }
            }
            // Если ошибка парсинга, то завершаем работу
            catch(const std::exception& e)
            {
                json::value data{
                    {"Err:", "file not valid"},
                };
                Logger::GetInstance().Log(data, e.what());
                return EXIT_FAILURE;
            }        

            if (args_params.save_state_periods)
            {
                listener = game::SerializingListener
                (
                    args_params.state_file_path,
                    std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::milliseconds(args_params.save_state_periods)),
                    game_state_saver
                );
                app.SetApplicationListener(&listener);
            }
        }

        // database
        auto conn_factory = []() {
            std::string db_url = GetConfigFromEnv();
            return std::make_shared<pqxx::connection>(db_url);
        };

        static postgres::ConnectionPool pool(std::thread::hardware_concurrency(), conn_factory);

        postgres::Database database(pool);
        app.SetDataBase(&database);

        // 2. Инициализируем io_context
        const unsigned num_threads = std::thread::hardware_concurrency();
        net::io_context ioc(num_threads);

        // 3. Добавляем асинхронный обработчик сигналов SIGINT и SIGTERM
        net::signal_set signals(ioc, SIGINT, SIGTERM);
        signals.async_wait([&ioc, game_state_saver, file_path = args_params.state_file_path](const sys::error_code &ec, [[maybe_unused]] int signal_number)
        {
            Logger &log = Logger::GetInstance();
            if (!ec)
            {
                game_state_saver->Save(file_path);
                json::value customVal = {
                    {"code", EXIT_SUCCESS},
                };
                log.Log(customVal, "server exited");
                ioc.stop();  
            }
            else
            {
                json::value customVal = {
                    {"code", EXIT_FAILURE},
                    {"exception", ec.what()}
                };
                log.Log(customVal, "server exited");
            }
        });

        // strand для выполнения запросов к API
        auto api_strand = net::make_strand(ioc);

        std::shared_ptr<ticker::Ticker> game_ticker;

        game::global::Settings::GetInstance().SetSettings(args_params.tick_period != 0, args_params.rundom_spawn_point, args_params.config_file_path);

        if (int period = args_params.tick_period)
        {
            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::milliseconds(period)
            );
            // Настраиваем вызов метода Application::Tick каждые 50 миллисекунд внутри strand
            game_ticker = std::make_shared<ticker::Ticker>(api_strand, duration,
                [&app](std::chrono::milliseconds delta) { app.Tick(delta); }
            );
            game_ticker->Start();
        }

        // 4. Создаём обработчик HTTP-запросов и связываем его с моделью игры
        auto handler = std::make_shared<http_handler::RequestHandler>(app, game_files, api_strand);

        http_handler::LoggingRequestHandler<http_handler::RequestHandler> logging_handler(handler);


        // 5. Запустить обработчик HTTP-запросов, делегируя их обработчику запросов
        const auto address = net::ip::make_address("0.0.0.0");
#ifdef WIN32
        constexpr net::ip::port_type port = 3333;
#else
        constexpr net::ip::port_type port = 8080;
#endif

        http_server::ServeHttp(ioc, {address, port}, [&logging_handler](auto&& req, boost::asio::ip::tcp::socket &socket, auto&& send) {
            logging_handler(
                std::forward<decltype(req)>(req),
                socket, 
                std::forward<decltype(send)>(send));
        });

        json::value custom_data{
            {"port", port},
            {"address", address.to_string()}
        };

        // JSON-лог
        logger.Log(custom_data, "server started"s);

        // 6. Запускаем обработку асинхронных операций
        RunWorkers(std::max(1u, num_threads), [&ioc] {
            ioc.run();
        });
        game_state_saver->Save(args_params.state_file_path);
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << std::endl;
        return EXIT_FAILURE;
    }
}
