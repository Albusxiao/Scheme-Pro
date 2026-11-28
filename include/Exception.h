//
// Created by Albus on 2026/9/20.
//

#ifndef SCHEME_PRO_EXCEPTION_H
#define SCHEME_PRO_EXCEPTION_H
#include <stdexcept>
#include<string>
namespace scheme_exception
{
    class Tokenizing_Error:public std::runtime_error
    {
    public:
        Tokenizing_Error(const std::string &message):std::runtime_error(message){}
    };
}
#endif //SCHEME_PRO_EXCEPTION_H
