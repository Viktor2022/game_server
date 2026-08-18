#pragma once

#include <cassert>
#include <iostream>
#include <tuple>

namespace geometry
{

using Coord = double;
using Speed = Coord;
using Time = Speed;

/**
 * \brief Направление персонажа
 * 
 */
enum class Dir : int
{
    U,  // На север
    L,  // На запад
    R,  // На восток
    D,  // На юг
    S,  // На месте
};

inline std::string ToString(Dir dir)
{
    switch (dir)
    {
        case Dir::U: return "U";
        case Dir::L: return "L";
        case Dir::R: return "R";
        case Dir::D: return "D";
        case Dir::S: return "";
        default: return "";
    }
}

inline Dir ToDir(const std::string &dir_str)
{
    if (dir_str == "U") return Dir::U;
    if (dir_str == "L") return Dir::L;
    if (dir_str == "R") return Dir::R;
    if (dir_str == "D") return Dir::D;
    if (dir_str.empty()) return Dir::S;
    
    return Dir::S;
}

struct Point2D
{
    Coord x;
    Coord y;

    template<typename Archive>
    void serialize(Archive &ar, unsigned int)
    {
        ar & x;
        ar & y;
    }
};

inline std::ostream &operator<<(std::ostream &os, const Point2D& point)
{
    os << "x - " << point.x << ", y - " << point.y;
    return os;
};

struct Speed2D
{
    Speed x;
    Speed y;

    template<typename Archive>
    void serialize(Archive &ar, unsigned int)
    {
        ar & x;
        ar & y;
    }

    bool operator==(const Speed2D &rhs) const
    {
        return std::tie(x,y) == std::tie(rhs.x, rhs.y);
    }
    bool operator!=(const Speed2D &rhs) const
    {
        return !(*this == rhs);
    }
};

inline Speed2D ToSpeed(const std::string &dir_str, Speed base_speed)
{
    if (dir_str == "U") return Speed2D{0, -base_speed};
    if (dir_str == "L") return Speed2D{-base_speed, 0};
    if (dir_str == "R") return Speed2D{base_speed, 0};
    if (dir_str == "D") return Speed2D{0, base_speed};
    if (dir_str.empty()) return Speed2D{0, 0};
    
    return Speed2D{0, 0};
}

}
