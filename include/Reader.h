//
// Created by Albus on 2026/9/18.
//

#ifndef SCHEME_PRO_READER_H
#define SCHEME_PRO_READER_H
#include <iostream>
#include <optional>
#include <string>
#include <utility>
#include <variant>

#include "Datum.h"

namespace Lexer{
    /**
     * @brief The CharSets class provides utility functions for character classification.
     * It defines various character sets used in the lexical analysis of the input source code to ensure
     * the validity of identifiers, numbers, and other tokens according to the Scheme's syntax rules.
     */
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
     * @brief  the following functions are used to validate symbols and numbers in the Scheme language.
     */
    static bool validSymbol(const std::string& symbol);
    static std::optional< std::variant<int,std::pair<int,int>>> validNumber(const std::string& number);
    static bool digit_check(size_t radix,char ch);
}
namespace Reader
{
    using namespace Datum_Utility;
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