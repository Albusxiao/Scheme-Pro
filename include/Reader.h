//
// Created by Albus on 2026/9/18.
//

#ifndef SCHEME_PRO_READER_H
#define SCHEME_PRO_READER_H
#include <memory>
#include <string>
#include <vector>
#include <variant>
#include <ranges>

#include "Reader.h"

namespace Reader{
    class DatumBase;
    class Datum;}
namespace Lexer{
    struct CharSets{
    public:
        CharSets()=delete;
        CharSets(const CharSets&) = delete;
        CharSets& operator=(const CharSets&) = delete;

        [[nodiscard]]static bool is_initial(char ch);
        [[nodiscard]]static bool is_digit(char ch);
        [[nodiscard]]static bool is_hex_digit(char ch);
        [[nodiscard]]static bool is_special_subsequent(char ch);
        [[nodiscard]]static bool is_delimiter(char ch);
        [[nodiscard]]static bool is_peculiar_identifier(char ch);
    };
    /**
     * @brief The Lexer class is responsible for tokenizing the input source code.
     * It breaks down the input into a sequence of tokens that can be processed by the parser.
     */
    static bool validSymbol(const std::string& symbol);
    static std::optional< std::variant<int,std::pair<int,int>>> validNumber(const std::string& number);
    static bool digit_check(size_t radix,char ch);
}
namespace Reader
{


    class CharStream {
    public:
        explicit CharStream(std::istream&);
        [[nodiscard]]int peek() const;
        int get();
    private:
        std::istream& in_;
        int line_ = 1;
    };
    Datum read_datum(CharStream& stream);

}
#endif