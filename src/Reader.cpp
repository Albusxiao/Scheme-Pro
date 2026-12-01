#include "Reader.h"
#include "Datum.h"
#include "Exception.h"
#include <cctype>
#include <cstdint>
#include <limits>
#include <numeric>
#include <iostream>
#include <ranges>
#include <string_view>

namespace Lexer
{
    using namespace SchemeException;
    namespace
    {
        template <typename Pred>
        bool is_ascii(char ch, Pred&& pred)
        {
            const auto value = static_cast<unsigned char>(ch);
            return value <= 0x7f && pred(value) != 0;
        }
        bool is_ascii_alpha(char ch)
        {
            return is_ascii(ch, [](unsigned char c) { return std::isalpha(c); });
        }
        bool is_ascii_digit(char ch)
        {
            return is_ascii(ch, [](unsigned char c) { return std::isdigit(c); });
        }
        bool is_ascii_hex_digit(char ch)
        {
            return is_ascii(ch, [](unsigned char c) { return std::isxdigit(c); });
        }
    }

    /**
     * @brief Validates if the given symbol is a valid identifier according to the rules of the Scheme language.
     * @param symbol The symbol to validate.
     * @return True if the symbol is valid, false otherwise.
     * @throws Tokenizing_Error If the symbol is invalid.
     */
    bool validSymbol(const std::string& symbol)
    {
        if (symbol.empty())return false;
        if (symbol == "...")return true;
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
    bool CharSets::is_digit(char ch)
    {
        return is_ascii_digit(ch);
    }

    bool CharSets::is_hex_digit(char ch)
    {
        return is_ascii_hex_digit(ch);
    }

    /**
        * @brief Checks if the given character is a valid initial character for an identifier.
        * @param ch The character to check.
        * @return True if the character is a valid initial character, false otherwise.
        * proper initial includes letters and special characters like !, $, %, &, *, /, :, <, =, >, ?, ^, _, ~
        */
    bool CharSets::is_initial(char ch)
    {
        constexpr std::string_view SPECIAL_INITIAL = "!$%&*/:<=>?^_~";
        return is_ascii_alpha(ch) || SPECIAL_INITIAL.find(ch) != std::string_view::npos;
    }
    /**
        * @brief Checks if the given character is a valid special subsequent character for an identifier.
        * @param ch The character to check.
        * @return True if the character is a valid special subsequent character, false otherwise.
        * proper special subsequent includes +, -, ., @
        */
    bool CharSets::is_special_subsequent(char ch)
    {
        constexpr std::string_view SPECIAL_SUBSEQUENT = "+-.@";
        return SPECIAL_SUBSEQUENT.find(ch) != std::string_view::npos;
    }
    /**
        * @brief Checks if the given character is a valid peculiar identifier character.
        * @param ch The character to check.
        * @return True if the character is a valid peculiar identifier character, false otherwise.
        * proper peculiar identifier includes +, -
        */
    bool CharSets::is_peculiar_identifier(char ch)
    {
        return ch == '+' || ch == '-';
    }
    bool CharSets::is_delimiter(char ch)
    {
        const auto value = static_cast<unsigned char>(ch);
        if (value <= 0x7f && std::isspace(value)) return true;
        constexpr std::string_view DELIMITERS = "()\";`,'";
        return DELIMITERS.find(ch) != std::string_view::npos;
    }
    bool digit_check(size_t radix,char ch)
    {
        switch (radix)
        {
        case 2:
            return ch=='0'||ch=='1';
        case 8:
            return ch>='0'&&ch<='7';
        case 10:
            return CharSets::is_digit(ch);
        case 16:
            return CharSets::is_hex_digit(ch);
        default:
            throw Unexpected_Token("Invalid radix: "+std::to_string(radix));
        }
    }
    std::optional< std::variant<int,std::pair<int,int>>> validNumber(const std::string& number)
    {
        if (number.empty())
            throw Unexpected_Token("Empty is not a valid token");
        if (number.size() == 1 && (number[0] == '+' || number[0] == '-'))
            return std::nullopt;
        if (number[0] != '#' && !CharSets::is_digit(number[0]) &&
            number[0] != '-' && number[0] != '+')
            return std::nullopt;
        int radix = 10;
        size_t position = 0;
        if (number[0] == '#') {
            if (number.size() < 2)
                throw Invalid_Token("Radix specifier must be followed by a radix");
            switch (number[1]) {
            case 'b': radix = 2; break;
            case 'o': radix = 8; break;
            case 'd': radix = 10; break;
            case 'x': radix = 16; break;
            default: throw Invalid_Token("Invalid radix specifier: " + number);
            }
            position = 2;
        }
        bool negative = false;
        if (position < number.size() &&
            (number[position] == '+' || number[position] == '-')) {
            negative = number[position] == '-';
            ++position;
        }

        const auto parse_integer = [&](bool allow_slash) {
            const int64_t limit = negative
                ? static_cast<int64_t>(std::numeric_limits<int>::min())
                : -static_cast<int64_t>(std::numeric_limits<int>::max());
            int64_t result = 0;
            bool has_digit = false;
            while (position < number.size() &&
                   (!allow_slash || number[position] != '/')) {
                const char character = number[position++];
                if (!digit_check(static_cast<size_t>(radix), character))
                    throw Invalid_Token("Invalid digit in number: " + number);
                const int digit = character >= '0' && character <= '9'
                    ? character - '0'
                    : std::tolower(static_cast<unsigned char>(character)) - 'a' + 10;
                if (result < limit / radix)
                    throw Invalid_Token("Integer is out of range: " + number);
                result *= radix;
                if (result < limit + digit)
                    throw Invalid_Token("Integer is out of range: " + number);
                result -= digit;
                has_digit = true;
            }
            if (!has_digit)
                throw Invalid_Token("Number requires at least one digit: " + number);
            return negative ? result : -result;
        };

        const int64_t numerator = parse_integer(true);
        if (position == number.size())
            return static_cast<int>(numerator);
        if (number[position++] != '/')
            throw Invalid_Token("Invalid character in number: " + number);

        negative = false;
        const int64_t denominator = parse_integer(false);
        if (position != number.size())
            throw Invalid_Token("Invalid character in rational number: " + number);
        if (denominator == 0)
            throw Invalid_Token("Denominator cannot be zero in rational number: " + number);

        const int64_t divisor = std::gcd(numerator, denominator);
        return std::pair<int, int>{
            static_cast<int>(numerator / divisor),
            static_cast<int>(denominator / divisor)};
    }
}
namespace Reader
{
    using namespace SchemeException;
    using namespace Lexer;
    using namespace Datum_Utility;

    CharStream::CharStream(std::istream& input):in_(input){}
    int CharStream::peek() const
    {
        return in_.peek();
    }
    int CharStream::get()
    {
        int c = in_.get();
        if (c == '\n') ++line_;
        return c;
    }


    namespace
    {
        using namespace Datum_Utility;
        void skip_ignored(CharStream& cs)
        {
            while (true)
            {
                int c = cs.peek();
                if (c == -1) return;
                if (std::isspace(static_cast<unsigned char>(c)))
                {
                    cs.get();
                    continue;
                }
                if (c=='\r' || c=='\n')
                {
                    cs.get();
                    continue;
                }
                if (c == ';')
                {
                    while (cs.peek() != -1 && cs.peek() != '\n') cs.get();
                    continue;
                }
                return;
            }
        }

        Datum read_string(CharStream &cs)
        {
            std::string str;
            int c = cs.get();
            if (c != '"') throw Fatal_Error("Readstring is called with a non-quote beginning");
            int step=0;
            while (true) {
                c = cs.get();
                if (c == -1) throw Reading_Error("Unexpected end of input in string");
                if (c == '"') break;
                if (c == '\\') {
                    c = cs.get();
                    if (c == -1) throw Reading_Error("Unexpected end of input in string escape sequence");
                    switch (c) {
                    case 'n': str += '\n'; break;
                    case 't': str += '\t'; break;
                    case '\\': str += '\\'; break;
                    case '"': str += '"'; break;
                    default: throw Invalid_Token("Invalid escape sequence in string");
                    }
                } else {
                    str += static_cast<char>(c);
                }
                ++step;
                if (step>=2e5)throw Infinite_Loop("String is too long, possible infinite loop");
            }
            return Datum{new StringDatum(str)};
        }
        Datum read_atom(CharStream &cs, std::string token);

        Datum read_boolorchar(CharStream &cs)
        {
            int c = cs.get();
            if (c != '#') throw Fatal_Error("Readbooleanorchar is called with a non-# beginning");
            c = cs.get();
            if (c == 't' ||c=='f' )
            {
                if ( cs.peek() == -1|| CharSets::is_delimiter(static_cast<char>(cs.peek())))
                {
                    return Datum{new BooleanDatum(c=='t')};
                }
                throw Invalid_Token("Invalid boolean literal");
            }
            if (c == '\\') {
                c = cs.get();
                if (c == -1) throw Reading_Error("Unexpected end of input in character literal");
                return Datum{new CharacterDatum(static_cast<char>(c))};
            }
            if (c == 'b' || c == 'o' || c == 'd' || c == 'x')
                return read_atom(cs, std::string("#") + static_cast<char>(c));
            throw Invalid_Token("Invalid boolean or character literal");
        }
        Datum read_atom(CharStream &cs, std::string token = {})
        {
            int c = cs.peek();
            while (c != -1 && !CharSets::is_delimiter(static_cast<char>(c))) {
                token += static_cast<char>(cs.get());
                c = cs.peek();
            }
            if (token.empty()) throw Reading_Error("Unexpected end of input while reading atom");
            auto number_result = validNumber(token);
            if (number_result.has_value())
            {
                if (std::holds_alternative<int>(number_result.value()))
                {
                    return Datum{new IntegerDatum(std::get<int>(number_result.value()))};
                }
                else
                {
                    return Datum{new RationalNumberDatum(std::get<std::pair<int,int>>(number_result.value()))};
                }
            }
            else if (validSymbol(token))
            {
                return Datum{new SymbolDatum(token)};
            }
            throw Invalid_Token("Invalid atom: " + token);
        }
        Datum read_list(CharStream &cs)
        {
            std::vector<Datum> elements;
            Datum tail(NilAccessor::nil_datum());
            while (true) {
                skip_ignored(cs);
                int c = cs.peek();
                if (c == -1) throw Reading_Error("unexpected end of input in list");
                if (c == ')') { cs.get(); break; }

                if (c == '.') {
                    cs.get();
                    if (cs.peek() != -1 &&
                        !CharSets::is_delimiter(static_cast<char>(cs.peek()))) {
                        elements.push_back(read_atom(cs, "."));
                        continue;
                    }
                    if (elements.empty()) {
                        throw Reading_Error("improper list must have an element before dot");
                    }

                    skip_ignored(cs);
                    if (cs.peek() == -1 || cs.peek() == ')') {
                        throw Reading_Error("improper list dot must be followed by a datum");
                    }
                    tail = read_datum(cs);
                    skip_ignored(cs);
                    if (cs.peek() != ')') {
                        throw Reading_Error("improper list must have exactly one datum after dot");
                    }
                    cs.get();
                    break;
                }

                elements.push_back(read_datum(cs));
            }
            Datum result = tail;
            for (auto it : elements| std::ranges::views::reverse) {
                result = Datum(new PairDatum({*it, result}));
            }
            return result;
        }

        Datum read_abbreviation(CharStream& cs, const std::string& name)
        {
            Datum operand = read_datum(cs);
            Datum tail(new PairDatum({operand, Datum(NilAccessor::nil_datum())}));
            return {new PairDatum({Datum(new SymbolDatum(name)), tail})};
        }
    }

    Datum read_datum(CharStream &cs)
    {
        skip_ignored(cs);
        switch (cs.peek()) {
        case -1:  throw Reading_Error("unexpected end of input");
        case '(': { cs.get(); return read_list(cs); }
        case ')': throw Reading_Error("unexpected ')'");
        case '\'': { cs.get(); return read_abbreviation(cs, "quote"); }
        case '`': { cs.get(); return read_abbreviation(cs, "quasiquote"); }
        case ',':
            {
                cs.get();
                if (cs.peek() == '@')
                {
                    cs.get();
                    return read_abbreviation(cs, "unquote-splicing");
                }
                else
                {
                    return read_abbreviation(cs, "unquote");
                }
            }
        case '"':  return read_string(cs);
        case '#':  return read_boolorchar(cs);
        default:   return read_atom(cs);
        }
    }

}
