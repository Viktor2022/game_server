#pragma once

#include <random>

namespace util
{

template <typename ValueType>
typename std::enable_if_t<std::is_arithmetic_v<ValueType>, ValueType>
RandomValue(ValueType min, ValueType max)
{
    static std::random_device rd;
    static std::mt19937 gen(rd());
    assert(min <= max);
    if constexpr (std::is_floating_point_v<ValueType>)
    {
        std::uniform_real_distribution dist(min, max);
        return dist(gen);
    }
    else if constexpr(std::is_integral_v<ValueType>)
    {
        std::uniform_int_distribution dist(min, max);
        return dist(gen);
    }
    else
    {
        assert(false);
        return 0;
    }
}

} // util
