//
// Created by Albus on 2026/9/20.
//
#include "Exception.h"

namespace scheme_exception
{
    const char* Tokenizing_Error::what() const noexcept
    {
        std::string full_message = "[Tokenizing Error]:" + message;
        return full_message.c_str();
    }
}