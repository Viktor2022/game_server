#pragma once

#include <iostream>

#ifndef DBG_EN
#define DBG_EN  1
#endif

#if (DBG_EN == 1)
    /// @brief Логирование
    /// @tparam ...Args Аргументы, поддерживающие оператор <<
    /// @param ...args Аргументы для ввода
    /// @note Подключается с помощью define DBG_EN
    /// @note Только С++ 17 
    template <typename... Args> 
    inline void DBG(Args... args)
    {
        (std::cout << ... << args ) << std::endl;
    }
#else
    /// @brief Логирование
    /// @tparam ...Args Аргументы, поддерживающие оператор <<
    /// @param ...args Аргументы для ввода
    /// @note Подключается с помощью define DBG_EN
    /// @note Только С++ 17 
    template <typename... Args> 
    inline void DBG([[maybe_unused]]Args... args){}
#endif
