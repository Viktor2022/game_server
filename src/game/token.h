#pragma once
#include <string>
#include <iomanip>
#include <sstream>
#include <tagged.h>

#include <cstdint>
#include <random>

namespace token
{


class Token {
public:
    using TokenId = util::Tagged<std::string, Token>;
    // Конструктор по умолчанию
    Token() 
    {
        std::uniform_int_distribution<std::mt19937_64::result_type> dist;
        generator1_.seed(dist(random_device_));
        generator2_.seed(dist(random_device_));
    }

    // Генерация нового токена (32 hex-цифры)
    TokenId Generate() {
        uint64_t part1 = generator1_();
        uint64_t part2 = generator2_();

        std::ostringstream oss;
        oss << std::hex << std::setfill('0')
            << std::setw(16) << part1
            << std::setw(16) << part2;

        return TokenId{oss.str()};
    }
private:
    std::random_device random_device_;
    std::mt19937_64 generator1_;
    std::mt19937_64 generator2_;
};

} // token