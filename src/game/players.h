#pragma once

#include "game/game_session.h"
#include "game/token.h"
#include "tagged.h"
#include "token.h"
#include <memory>
#include "game/geometry.h"
#include "game/types.h"

#include <random>
#include <deque>
#include <algorithm>

namespace player
{

using namespace game;

struct Item
{
    using Type = loot::Loot::Type;
    size_t id;
    loot::Loot::Type type;

    template <typename Archive>
    void serialize(Archive &ar, unsigned int)
    {
        ar & id;
        ar & type;
    }
};


class Bag
{
public:
    using Qty = size_t;

    struct ItemsQty
    {
        Qty qty;
        Item::Type type_;
    };

    Bag() = default;

    explicit Bag(type::Capacity bag_capacity) : bag_capacity_{bag_capacity}
    {
        items_.reserve(bag_capacity_);
    }

    bool AddItem(Item item)
    {
        if (item.type > max_type_qty_)
        {
            max_type_qty_++;
        }
        bool res = !Overflow();
        if (res)
        {
            items_.push_back(std::move(item));
        }
        return res;
    }

    /**
     * \brief Удаляет объекты и возвращает количество удаленных объектов
     */
    Qty Remove()
    {
        Qty size = items_.size();
        items_.clear();
        return size;
    }

    std::vector<ItemsQty> FindItems() const
    {
        std::map<Item::Type, size_t> counts;
        for (const auto& item : items_) {
            counts[item.type]++;
        }
        
        std::vector<ItemsQty> res;
        for (const auto& [type, qty] : counts) {
            res.push_back({qty, type});
        }
        return res;
    }

    type::Capacity Size() const
    {
        return items_.size();
    }
    type::Capacity GetCapacity() const
    {
        return bag_capacity_;
    }
    void SetCapacity(type::Capacity value) { bag_capacity_ = value; }

    bool Overflow() const
    {
        return items_.size() >= bag_capacity_;
    }

    const std::vector<Item> &GetItems() const
    {
        return items_;
    }
    std::vector<Item> &GetItems()
    {
        return items_;
    }

    Item::Type GetMaxTypeQty() const { return max_type_qty_; }
    void SetMaxTypeQty(Item::Type value) { max_type_qty_ = value; }

    template <typename Archive>
    void serialize(Archive &ar, unsigned int)
    {
        ar & items_;
        ar & max_type_qty_;
        ar & bag_capacity_;
    }

private:
    std::vector<Item> items_;
    Item::Type max_type_qty_;
    type::Capacity bag_capacity_;
};

class Player
{
public:
    using PlayerId = util::Tagged<uint64_t, Player>;
    Player(PlayerId id, const std::string &name, GameSession *session, Dog *dog, game::type::Capacity bag_capacity):
    id_{id},
    name_(name),
    session_{session},
    dog_{dog},
    bag_(bag_capacity)
    {}

    Player(PlayerId id, const std::string &name, GameSession *session, Dog *dog, const Bag &bag, model::LootConfig::Value score):
    id_{id},
    name_(name),
    session_{session},
    dog_{dog},
    bag_(bag),
    score_{score}
    {}

    Dog *GetDog()
    {
        return dog_;
    }

    const Dog *GetDog() const
    {
        return dog_;
    }

    GameSession *GetSession() const
    {
        return session_;
    }

    PlayerId GetId() const
    {
        return id_;
    }

    const std::string &GetName() const
    {
        return name_;
    }

    const Bag &GetBag() const
    {
        return bag_;
    }

    void SetBag(Bag &bag)
    {
        bag_ = bag;
    }

    void ClearBag()
    {
        const auto items = bag_.FindItems();
        for (const auto &item : items)
        {
            score_ += item.qty * session_->GetPrice(item.type_);
        }
        
        bag_.Remove();
    }

    model::LootConfig::Value GetScore() const
    {
        return score_;
    }

    void SetScore(model::LootConfig::Value score)
    {
        score_ = score;
    }

    /**
     * \brief Добавить лут
     * 
     * \param id номер лута
     * \param type тип лута
     * \return true - лут добавлен, false - нет места для лута
     */
    bool AddItem(size_t id, loot::Loot::Type type)
    {
        return bag_.AddItem({id, type});
    }

    std::chrono::steady_clock::time_point GetJoinGame() const {return join_time_;}

    void SetTestJoinGame(geometry::Time time){test_join_time_ = time;}
    geometry::Time GetTestJoinGame(){return test_join_time_;}

private:
    PlayerId id_;
    std::string name_;
    GameSession *session_;
    Dog *dog_;
    Bag bag_;
    model::LootConfig::Value score_ = 0;     // количество очков
    std::chrono::steady_clock::time_point join_time_ = std::chrono::steady_clock::now();
    geometry::Time test_join_time_ = 0;
};


class Players
{
    template <typename TaggedValue>
    using Hasher = util::TaggedHasher<TaggedValue>;
    
public:

    Players() = default;

    Players(const Players &) = delete;
    Players &operator=(const Players &) = delete;

    using TokenId = token::Token::TokenId;
    using Id = game::Dog::Id;
    
    std::pair<TokenId, Player::PlayerId> AddPlayer(const std::string name, GameSession *session, Dog *dog);
    Player *AddPlayer(Player &&player);
    Player *FindByDog(game::Dog *dog_ptr);

    const Player *FindByToken(token::Token::TokenId id) const;
    Player *FindByToken(token::Token::TokenId id);

    const std::vector<const Player *> GetPlayers() const;
    
    const std::vector<Player *> GetPlayers();

    void RemovePlayer(Player *player)
    {

        bool res = player->GetSession()->RemoveDog(player->GetDog());
        assert(res);

        // Из token_to_player_ удаляем
        {
            auto it = std::find_if(token_to_player_.begin(), token_to_player_.end(),
            [&player](const auto &pair)
            {
                return pair.second == player;
            });
            assert(it != token_to_player_.end());
            token_to_player_.erase(it);
        }

        // Из players_by_dog_ удаляем

        {
            auto remove = players_by_dog_.erase(player->GetDog());
            assert(remove != 0);
        }
        // Из players удаляем
        {
            auto it = players_.find(player->GetId());
            assert(it != players_.end());
            players_.erase(it);
        }
    }

    Player::PlayerId::ValueType GetPlayerInd() const
    {
        return player_ind_;
    }

    void SetPlayerInd(Player::PlayerId::ValueType ind)
    {
        player_ind_ = ind;
    }

    const std::unordered_map<token::Token::TokenId, Player*, Hasher<TokenId>> &GetTokenToPlayer() const
    {
        return token_to_player_;
    }

    void AddToken(token::Token::TokenId token_id, Player *player)
    {
        token_to_player_[token_id] = player;
    }

    void AddDogMapping(Dog *dog, Player *player)
    {
        players_by_dog_[dog] = player;
    }

    Player* FindByPlayerId(const Player::PlayerId& id)
    {
        auto it = players_.find(id);
        return it != players_.end() ? it->second.get() : nullptr;
    }

private:
    Player::PlayerId::ValueType player_ind_ = 0;
    std::unordered_map<Player::PlayerId, std::unique_ptr<Player>, Hasher<Player::PlayerId>> players_;
    // Нужно сохранить вектор TokenId PlayerId видимо
    std::unordered_map<token::Token::TokenId, Player*, Hasher<TokenId>> token_to_player_;
    std::unordered_map<Dog *, Player*> players_by_dog_;  // Для быстрого поиска по собаке
    
};


} // player