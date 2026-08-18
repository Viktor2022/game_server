#include "postgres.h"

#include <pqxx/zview.hxx>

namespace postgres {

using pqxx::operator"" _zv;

void PlayerRepositoryImpl::Save(const domain::Player &player)
{
    auto connection = pool_.GetConnection();
    pqxx::work work{*connection};

    // Если id сам формируется
    work.exec_params(R"(
        INSERT INTO retired_players (id, name, score, play_time_ms)
        VALUES ($1, $2, $3, $4)
        ON CONFLICT (id) DO UPDATE SET
            name = EXCLUDED.name,
            score = EXCLUDED.score,
            play_time_ms = EXCLUDED.play_time_ms
    )"_zv, player.GetId().ToString(), player.GetName(), player.GetScore(), player.GetPlayTimeMs());

    work.commit();
}

std::vector<domain::PlayerInfo> PlayerRepositoryImpl::GetPlayers(int offset, int maxItems)
{
    auto connection = pool_.GetConnection();
    pqxx::work work{*connection};

    auto result = work.exec_params(
        R"(
        SELECT name, score, play_time_ms
        FROM retired_players
        ORDER BY score DESC, play_time_ms, name
        LIMIT $1 OFFSET $2
        )"_zv, maxItems, offset
    );

    std::vector<domain::PlayerInfo> players;
    players.reserve(result.size());

    for (pqxx::result::size_type i = 0; i < result.size(); ++i)
    {
        players.push_back({
            result[i][0].as<std::string>(), // name
            result[i][1].as<int>(),         // score_
            result[i][2].as<double>(),      // play_time_ms_
        });
    }
    return players;
}


Database::Database(ConnectionPool& pool) : pool_{pool}
{
    auto connection = pool.GetConnection();
    pqxx::work txn(*connection);
    // Имя пока уникальное, чтобы зайти еще раз?
    txn.exec(R"(
        CREATE TABLE IF NOT EXISTS retired_players (
            id UUID PRIMARY KEY,
            name VARCHAR(100) NOT NULL,
            score BIGINT NOT NULL DEFAULT 0,
            play_time_ms FLOAT NOT NULL DEFAULT 0
        )
    )");
    
    txn.exec(R"(
        CREATE INDEX IF NOT EXISTS idx_score_time_name 
        ON retired_players (score DESC, play_time_ms, name)
    )");
    
    txn.commit();
}

PlayerRepositoryImpl Database::Create()
{
    return PlayerRepositoryImpl(pool_);
}

} // postgres
