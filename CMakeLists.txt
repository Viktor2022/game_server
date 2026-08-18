cmake_minimum_required(VERSION 3.11)

project(game_server CXX)
set(CMAKE_CXX_STANDARD 20)

set(CMAKE_COLOR_DIAGNOSTICS ON)

include(${CMAKE_BINARY_DIR}/conanbuildinfo_multi.cmake)
if (WIN32)
conan_basic_setup()
else()
conan_basic_setup(TARGETS)
endif()

# find_package(Boost 1.86.0 REQUIRED)
add_definitions(-D_SILENCE_CXX20_CISO646_REMOVED_WARNING)
if (MSVC)
    # add_compile_options(
    #     /W4
    #     /permissive-
    #     /EHsc
    # )
	add_compile_options(/diagnostics:caret)
endif()

if(Boost_FOUND)
  include_directories(${Boost_INCLUDE_DIRS})
endif()

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

add_executable(game_server
	src/boost_json.cpp
	src/static_files.cpp
	src/static_files.h
	src/http_server.cpp
	src/http_server.h
	src/sdk.h
	src/json_utils.h
	src/game/model.h
	src/game/model.cpp
	src/game/use_cases.h
	src/game/join_game_use_case.cpp
	src/game/get_map_use_case.cpp
	src/game/list_maps_use_case.cpp
	src/game/list_players_use_case.cpp
	src/game/get_game_state_use_case.cpp
	src/game/leave_game_use_case.cpp
	src/game/user_action_use_case.cpp
	src/game/time_action_use_case.cpp
	src/game/list_records_use_case.cpp
	src/game/game_service.cpp
	src/game/game_service.h
	src/game/serialization_types.cpp
	src/game/serialization_types.h
	src/game/serializing_listener.cpp
	src/game/serializing_listener.h
	src/postgres/postgres.cpp
	src/postgres/tagged_uuid.cpp
	src/game/dog.cpp
	src/game/game.cpp
	src/game/game.h
	src/game/dog.h
	src/game/players.cpp
	src/game/players.h
	src/game/token.h
	src/game/token.cpp
	src/game/game_session.h
	src/game/game_session.cpp
	src/game/geometry.h
	src/game/loot_generator.cpp
	src/game/loot_generator.h
	src/game/loot_system.cpp
	src/game/collision_detector.cpp
	src/tagged.h
	src/json_loader.h
	src/json_loader.cpp
	src/request_handler.cpp
	src/request_handler.h
	src/logger.cpp
	src/logger.h
	src/parser.cpp
	src/parser.h
	src/ticker.h
	src/global_settings.h
	src/main.cpp
)

if (MSVC)
    target_compile_options(game_server PRIVATE /bigobj)
endif()

if (WIN32)
target_link_libraries(game_server
    PRIVATE
    Threads::Threads
    ${CONAN_LIBS}
)
else()
target_include_directories(game_server PUBLIC CONAN_PKG::boost 
# ${CONAN_INCLUDE_DIRS}
)

target_link_libraries(game_server
    PRIVATE
    Threads::Threads
    CONAN_PKG::boost
	CONAN_PKG::libpq
	CONAN_PKG::libpqxx
)
endif()

target_include_directories(game_server
    PRIVATE
        ${CMAKE_SOURCE_DIR}/src
)

add_compile_definitions(game_server PRIVATE BOOST_BEAST_USE_STD_STRING_VIEW)

add_executable(game_server_tests
    src/game/loot_generator.h
    src/game/loot_generator.cpp
    tests/loot_generator_tests.cpp
	tests/collision-detector-tests.cpp
	src/game/collision_detector.cpp
)

if (WIN32)
target_link_libraries(game_server_tests 
    PRIVATE 
        ${CONAN_LIBS}
        Threads::Threads
)
else()
target_include_directories(game_server_tests PRIVATE CONAN_PKG::catch2)

target_link_libraries(game_server_tests 
    PRIVATE 
        CONAN_PKG::catch2
        Threads::Threads
)
endif()