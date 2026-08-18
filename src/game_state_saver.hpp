#pragma once

#include <filesystem>
#include <fstream>
#include <iostream>

#include "game/serialization_types.h"
#include "game/game_service.h"
#include <boost/archive/text_oarchive.hpp>
#include <boost/archive/text_iarchive.hpp>

namespace game
{

class GameStateSaver {
public:

    GameStateSaver(game::GameService &game_service) : game_service_{game_service}{}

    void Save(const std::string& filename) {
        std::ofstream ofs(filename);
        if (!ofs) {
            throw std::runtime_error("Cannot open file for writing: " + filename);
        }
        
        boost::archive::text_oarchive oa(ofs);
        
        serialization::SerializationGame ser_game(game_service_.GetGame());
        serialization::SerializationPlayers ser_players(game_service_.GetPlayers());
        
        oa << ser_game;
        oa << ser_players;
    }
    
    bool Load(const std::string& filename) {
        std::ifstream ifs(filename);
        if (!ifs) {
            return false;
        }
        
        boost::archive::text_iarchive ia(ifs);
        
        serialization::SerializationGame ser_game;
        serialization::SerializationPlayers ser_players;
        
        ia >> ser_game;
        ia >> ser_players;
        
        ser_game.Restore(game_service_.GetGame());
        
        // Восстанавливаем маппинги для сессий и собак
        std::map<GameSession::Id, GameSession*> session_map;
        std::map<Dog::Id, Dog*> dog_map;
        
        for (auto& session : game_service_.GetGame().GetSessions()) {
            session_map[session.GetId()] = &session;
            for (auto& [id, dog] : session.GetDogs()) {
                dog_map[dog.GetId()] = &dog;
            }
        }
        
        ser_players.Restore(game_service_.GetPlayers(), session_map, dog_map);
        
        std::cout << "Game state loaded from " << filename << std::endl;
        return true;
    }
private:
    game::GameService &game_service_;
};

} // namespace game