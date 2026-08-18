#include "players.h"

namespace player
{
   
std::pair<Players::TokenId, Player::PlayerId> Players::AddPlayer(const std::string name, GameSession *session, Dog *dog)
{
    Player::PlayerId id(player_ind_++);

    assert(session);
    assert(dog);
    auto player = std::make_unique<Player>(id, name, session, dog, session->GetBagCapacity());
    Player* raw_ptr = player.get();

    // Создаем генератор токенов
    static token::Token tokenGenerator;
    TokenId tokenId = tokenGenerator.Generate();
    
    token_to_player_[tokenId] = player.get();
    
    players_.emplace(id, std::move(player));

    players_by_dog_.insert({dog, raw_ptr});
    return {tokenId, id};
}

Player *Players::AddPlayer(Player &&player)
{
    Player::PlayerId id = player.GetId();
    // Создаём unique_ptr и сохраняем в deque
    auto player_ptr = std::make_unique<Player>(std::move(player));
    Player* raw_ptr = player_ptr.get();
    
    players_.emplace(id, std::move(player_ptr));
    
    // Индекс по собаке
    players_by_dog_[raw_ptr->GetDog()] = raw_ptr;
    return raw_ptr;
}

Player *Players::FindByDog(game::Dog *dog_ptr)
{
    auto it = players_by_dog_.find(dog_ptr);
    return it != players_by_dog_.end() ? it->second : nullptr;
}

Player *Players::FindByToken(token::Token::TokenId id)
{
    Player *res = nullptr;
    if (auto it = token_to_player_.find(id); it != token_to_player_.end())
    {
        res = it->second;
    }
    return res;
}

const Player *Players::FindByToken(token::Token::TokenId id) const
{
    return const_cast<Players *>(this)->FindByToken(id);
}

const std::vector<Player *> Players::GetPlayers()
{
    std::vector<Player *> result;
    result.reserve(players_.size());
    
    for (const auto& [id, player_ptr] : players_) {
        result.push_back(player_ptr.get());
    }
    
    return result;
}

const std::vector<const Player *> Players::GetPlayers() const
{
    std::vector<const Player *> result;
    result.reserve(players_.size());
    
    for (const auto& [id, player_ptr] : players_) {
        result.push_back(player_ptr.get());
    }
    
    return result;
}

} // player
