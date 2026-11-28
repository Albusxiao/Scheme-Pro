//
// Created by Albus on 2026/9/18.
//

#ifndef SCHEME_PRO_READER_H
#define SCHEME_PRO_READER_H
#include <regex>
#include <string>
#include <vector>
namespace Lexer{
    struct CharSets{
    private:
        static const std::bitset<256> INITIAL;
        static const std::bitset<256> DIGITS;
        static const std::bitset<256> SPECIAL_SUBSEQUENT;
        static const std::bitset<256> PECULIAR_IDENTIFIER;
    public:
        CharSets()=delete;
        CharSets(const CharSets&) = delete;
        CharSets& operator=(const CharSets&) = delete;

        [[nodiscard]]static bool is_initial(char ch);
        [[nodiscard]]static bool is_digit(char ch);
        [[nodiscard]]static bool is_special_subsequent(char ch);
        [[nodiscard]]static bool is_peculiar_identifier(char ch);
    };
    enum class TokenType{
        Identifier,
        Number,
        Character,
        String,
        LeftParen,
        RightParen,
        Quote,
        Quasiquote,
        Unquote,
        Dot,
        Eof,
    };
    class Token{
        private:
            TokenType TYPE;
            std::string value;
        public:
            Token(int num,std::string value);
            [[nodiscard]]TokenType getType() const;
            void print(std::ostream&)const;
    };
    /**
     * @brief The Lexer class is responsible for tokenizing the input source code.
     * It breaks down the input into a sequence of tokens that can be processed by the parser.
     */
    class Lexer{
    private:
        static bool validSymbol(const std::string& symbol);
    public:
         std::vector<Token*> tokenize(std::istream& input);
    };
}
#endif //SCHEME_PRO_LEXER_H
