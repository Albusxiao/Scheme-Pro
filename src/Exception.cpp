//
// Created by Albus on 2026/9/20.
//
#include "Exception.h"

namespace scheme_exception
{
    Reader_Error::Reader_Error(const std::string& msg, std::optional<Position> pos):std::runtime_error(msg),position(pos){}
    Fatal_Error::Fatal_Error(const std::string& msg, std::optional<Position> pos)
        : std::runtime_error(msg), position(pos) {}
    Infinite_Loop::Infinite_Loop(const std::string& msg, std::optional<Position> pos)
        : std::runtime_error(msg), position(pos) {}
}
