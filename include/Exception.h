//
// Created by Albus on 2026/9/20.
//

#ifndef SCHEME_PRO_EXCEPTION_H
#define SCHEME_PRO_EXCEPTION_H
#include <optional>
#include <stdexcept>
#include<string>
namespace scheme_exception
{
    enum class Position
    {
        Reader,
        Expander,
        Analyzer,
        Evaluator,
    };
    class Fatal_Error:public std::runtime_error
    {
    protected:
        std::optional<Position> position;
    public:
        Fatal_Error(const std::string&,std::optional<Position> ={});
    };
    class Infinite_Loop:public std::runtime_error
    {
    protected:
        std::optional<Position> position;
    public:
        Infinite_Loop(const std::string&,std::optional<Position> ={});
    };
    class Reader_Error:public std::runtime_error
    {
    protected:
        std::optional<Position> position;
    public:
        Reader_Error(const std::string&,std::optional<Position> ={});
    };
    class Tokenizing_Error:public Reader_Error
    {
        using Reader_Error::Reader_Error;
    };
    class Unexpected_Token:public Reader_Error
    {
        using Reader_Error::Reader_Error;
    };
    class Invalid_Token:public Reader_Error
    {
        using Reader_Error::Reader_Error;
    };
    class Reading_Error:public Reader_Error
    {
        using Reader_Error::Reader_Error;
    };
}
#endif //SCHEME_PRO_EXCEPTION_H
