#pragma once

#include <optional>

#include <string_view>
#include <boost/json.hpp>
#include <iostream>
namespace util
{

template <typename ReturnType>
std::optional<ReturnType> Json_GetContains(const boost::json::value& data, std::string_view name)
{
    if (!data.is_object()) {
        return std::nullopt;
    }
    
    auto& object = data.as_object();
    auto* val = object.if_contains(name);
    if (!val) {
        return std::nullopt;
    }
    
    if constexpr (std::is_integral_v<ReturnType>) {
        if (val->is_int64()) {
            return static_cast<ReturnType>(val->as_int64());
        }
        if (val->is_uint64()) {
            return static_cast<ReturnType>(val->as_uint64());
        }
        return std::nullopt;
    }
    
    if constexpr (std::is_floating_point_v<ReturnType>) {
        if (val->is_double()) {
            return static_cast<ReturnType>(val->as_double());
        }
        if (val->is_int64()) {
            return static_cast<ReturnType>(val->as_int64());
        }
        if (val->is_uint64()) {
            return static_cast<ReturnType>(val->as_uint64());
        }
        return std::nullopt;
    }
    
    // Для строк
    if constexpr (std::is_same_v<ReturnType, std::string>) {
        if (val->is_string()) {
            return std::string(val->as_string().c_str());
        }
        return std::nullopt;
    }
    
    // Для булевых
    if constexpr (std::is_same_v<ReturnType, bool>) {
        if (val->is_bool()) {
            return val->as_bool();
        }
        return std::nullopt;
    }
    
    return std::nullopt;
}

template <typename ReturnType>
std::optional<ReturnType> Json_GetContains(const boost::json::object& obj, std::string_view name)
{
    std::optional<ReturnType> res;

    if (auto* userName = obj.if_contains(name))
    {
        res = boost::json::value_to<ReturnType>(*userName);
    }
    return res;
}

} // util
