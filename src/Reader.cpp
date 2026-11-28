#include "Reader.h"
#include "Exception.h"

namespace Lexer
{
    using namespace scheme_exception;
    static constexpr std::string_view to_string(TokenType type) {
        constexpr std::array<std::string_view,static_cast<size_t>(11)> names = {
            "Identifier",
            "Number",
            "Character",
            "String",
            "LeftParen",
            "RightParen",
            "Quote",
            "Quasiquote",
            "Unquote",
            "Dot",
            "Eof",
        };
        auto idx = static_cast<size_t>(type);
        if (idx >= names.size()) {
            throw std::invalid_argument("Invalid SchemeTokenType");
        }
        return names[idx];
    }
    void Token::print(std::ostream& os) const{
        os<<"["<<to_string(TYPE)<<','<<value<<"] ";
    }
    TokenType Token::getType() const
    {
        return TYPE;
    }
    Token::Token(int num, std::string value):TYPE(static_cast<TokenType>(num)), value(std::move(value)) {}

    /**
     * @brief Validates if the given symbol is a valid identifier according to the rules of the Scheme language.
     * @param symbol The symbol to validate.
     * @return True if the symbol is valid, false otherwise.
     * @throws Tokenizing_Error If the symbol is invalid.
     */
    bool Lexer::validSymbol(const std::string& symbol)
    {
        if (symbol.empty())return false;
        if (CharSets::is_peculiar_identifier(symbol[0]))
        {
            if (symbol.length() == 1)return true;
            else throw Tokenizing_Error("Peculiar identifier can only be a single character: " + symbol);
        }
        if (!CharSets::is_initial(symbol[0]))throw Tokenizing_Error("Invalid initial character in identifier: " + symbol);
        for (auto& ch:symbol | std::views::drop(1))
        {
            if (CharSets::is_special_subsequent(ch)||CharSets::is_digit(ch)||CharSets::is_initial(ch))continue;
            else throw Tokenizing_Error("Invalid initial character in identifier: " + symbol);
        }
        return true;
    }
    namespace {
        constexpr std::bitset<256> makeInitial() {
            std::bitset<256> b;
            for (int c = 'a'; c <= 'z'; ++c) b.set(static_cast<size_t>(c));
            for (int c = 'A'; c <= 'Z'; ++c) b.set(static_cast<size_t>(c));
            constexpr char SPECIAL_INITIAL[]{
                '!','$','%','&','*','/',':','<','=','>','?','^','_','~'
            };
            for (char c : SPECIAL_INITIAL) b.set(static_cast<size_t>(c));
            return b;
        }
         constexpr std::bitset<256> makeDigits() {
            std::bitset<256> b;
            for (int c = '0'; c <= '9'; ++c) b.set(static_cast<size_t>(c));
            return b;
        }

        constexpr std::bitset<256> makeSpecialSubsequent() {
            std::bitset<256> b;
            constexpr char SPECIAL_SUB[]{'+', '-', '.', '@'};
            for (char c : SPECIAL_SUB) b.set(static_cast<size_t>(c));
            return b;
        }

        constexpr std::bitset<256> makePeculiar() {
            std::bitset<256> b;
            constexpr char PECULIAR[]{'+', '-'};
            for (char c : PECULIAR) b.set(static_cast<size_t>(c));
            return b;
        }
    }
    constexpr std::bitset<256> CharSets::INITIAL =makeInitial();
    constexpr std::bitset<256> CharSets::DIGITS = makeDigits();
    constexpr std::bitset<256> CharSets::SPECIAL_SUBSEQUENT =makeSpecialSubsequent();
    constexpr std::bitset<256> CharSets::PECULIAR_IDENTIFIER=makePeculiar();

    bool CharSets::is_digit(char ch)
    {
        return DIGITS.test(ch);
    }
    /**
        * @brief Checks if the given character is a valid initial character for an identifier.
        * @param ch The character to check.
        * @return True if the character is a valid initial character, false otherwise.
        * proper initial includes letters and special characters like !, $, %, &, *, /, :, <, =, >, ?, ^, _, ~
        */
    bool CharSets::is_initial(char ch)
    {
        return INITIAL.test(ch);
    }
    bool CharSets::is_special_subsequent(char ch)
    {
        return SPECIAL_SUBSEQUENT.test(ch);
    }
    bool CharSets::is_peculiar_identifier(char ch)
    {
        return PECULIAR_IDENTIFIER.test(ch);
    }

    
}
