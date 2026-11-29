#include "Reader.h"
#include "Exception.h"
#include <numeric>
#include <iostream>
namespace Lexer
{
    using namespace scheme_exception;
    /**
     * @brief Validates if the given symbol is a valid identifier according to the rules of the Scheme language.
     * @param symbol The symbol to validate.
     * @return True if the symbol is valid, false otherwise.
     * @throws Tokenizing_Error If the symbol is invalid.
     */
    bool validSymbol(const std::string& symbol)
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
        constexpr std::bitset<256> makehexDigits() {
            std::bitset<256> b;
            for (int c = '0'; c <= '9'; ++c) b.set(static_cast<size_t>(c));
            for (int c = 'a'; c <= 'f'; ++c) b.set(static_cast<size_t>(c));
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
        constexpr std::bitset<256> makeDelimiters() {
            std::bitset<256> b;
            constexpr char PECULIAR[]{' ', '(', ')', '\n', '"', ';'};
            for (char c : PECULIAR) b.set(static_cast<size_t>(c));
            return b;
        }
    }
    constexpr std::bitset<256> CharSets::INITIAL =makeInitial();
    constexpr std::bitset<256> CharSets::DIGITS = makeDigits();
    constexpr std::bitset<256> CharSets::SPECIAL_SUBSEQUENT =makeSpecialSubsequent();
    constexpr std::bitset<256> CharSets::PECULIAR_IDENTIFIER=makePeculiar();
    constexpr std::bitset<256> CharSets::HEX_DIGITS =makehexDigits();
    constexpr std::bitset<256> CharSets::DELIMITERS =makeDelimiters();
    bool CharSets::is_digit(char ch)
    {
        return DIGITS.test(ch);
    }

    bool CharSets::is_hex_digit(char ch)
    {
        return HEX_DIGITS.test(ch);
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
    /**
        * @brief Checks if the given character is a valid special subsequent character for an identifier.
        * @param ch The character to check.
        * @return True if the character is a valid special subsequent character, false otherwise.
        * proper special subsequent includes +, -, ., @
        */
    bool CharSets::is_special_subsequent(char ch)
    {
        return SPECIAL_SUBSEQUENT.test(ch);
    }
    /**
        * @brief Checks if the given character is a valid peculiar identifier character.
        * @param ch The character to check.
        * @return True if the character is a valid peculiar identifier character, false otherwise.
        * proper peculiar identifier includes +, -
        */
    bool CharSets::is_peculiar_identifier(char ch)
    {
        return PECULIAR_IDENTIFIER.test(ch);
    }
    bool CharSets::is_delimiter(char ch)
    {
        return DELIMITERS.test(ch);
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
        if (number.empty())throw Unexpected_Token("Empty is not a valid token,something is wrong");
        if (number.length()==1&&!CharSets::is_digit(number[0]))return std::nullopt;
        if (number[0]!='#' && !CharSets::is_digit(number[0])&& number[0]!='-'&& number[0]!='+')return std::nullopt;
        bool sign_set = false,
             radix_set = false,
             // exponent_set = false,
            // exactness_set = false,
            digit_set = false,
            rational_num=false;
        size_t len=number.length();
        int radix=10;
        bool sign=true;
        int Int1=0,Int2=0;
        // double Inexact=0.0;
        for (size_t i=0;i<len;i++)
        {
            if (number[i]=='#' && !digit_set)
            {
                if (i+1 < len)
                {
                    ++i;
                    if (sign_set || digit_set)throw Unexpected_Token("# cannot appear after sign or digit in number: " + number);
                    switch (number[i])
                    {
                    case 'b':{
                        if (!radix_set)
                        {
                            radix_set = true;
                            radix = 2;
                        }
                        else throw Unexpected_Token("Multiple radix specifiers in number: " + number);
                        break;
                    }
                    case 'd':{
                        if (!radix_set)
                        {
                            radix_set = true;
                            radix = 10;
                        }
                        else throw Unexpected_Token("Multiple radix specifiers in number: " + number);
                        break;
                    }
                    case 'x':
                        {
                            if (!radix_set)
                            {
                                radix_set = true;
                                radix = 16;
                            }
                            else throw Unexpected_Token("Multiple radix specifiers in number: " + number);
                            break;
                        }
                    case 'o':
                        {
                            if (!radix_set)
                            {
                                radix_set = true;
                                radix = 8;
                            }
                            else throw Unexpected_Token("Multiple radix specifiers in number: " + number);
                            break;
                        }
                    // case 'e':
                    //     {
                    //         if (!exactness_set)
                    //         {
                    //             exactness_set = true;
                    //             exactness = true;
                    //         }
                    //         else throw Unexpected_Token("Multiple exactness specifiers in number: " + number);
                    //         break;
                    //     }
                    // case 'i':
                    //     {
                    //         if (!exactness_set)
                    //         {
                    //             exactness_set = true;
                    //             exactness = false;
                    //         }
                    //         else throw Unexpected_Token("Multiple exactness specifiers in number: " + number);
                    //         break;
                    //     }
                    default:
                        throw Unexpected_Token("Invalid character in number after #: " + number);
                    }
                }
                else throw Unexpected_Token("No character after #: " + number);
            }
            // else if (number[i]=='#' && digit_set)
            // {
            //     if (!exactness_set || exactness_set && exactness)throw Unexpected_Token("# cannot appear within an exact num: " + number);
            //     if (radix_set)throw Unexpected_Token("Decimal only support 10 as radix: " + number);
            //     Inexact=Int1;
            //     if (i+1<len &&number[i+1]!='e')throw Unexpected_Token("Redundant character after # in inexact number " + number);
            // }
            else if (number[i]=='+'||number[i]=='-')
                {
                    if (digit_set)throw Unexpected_Token("No digit should appear before sign in number: " + number);
                    if (sign_set)throw Unexpected_Token("Multiple signs in number: " + number);
                    sign_set=true;
                    if (number[i]=='-')sign=false;
                }
            else if (digit_check(radix,number[i]))
                    {
                        digit_set=true;
                        // if (!exactness_set|| exactness==true)
                        // {
                            if (!rational_num)
                            {
                                if (radix!=16)Int1=Int1*radix+(number[i]-'0');
                                else Int1=Int1*16+(number[i]>='0'&&number[i]<='9'?number[i]-'0':number[i]-'a'+10);
                            }
                            else
                            {
                                if (radix!=16)Int2=Int2*radix+(number[i]-'0');
                                else Int2=Int2*16+(number[i]>='0'&&number[i]<='9'?number[i]-'0':number[i]-'a'+10);
                            }
                        // }
                        // else
                        // {
                        //     Inexact=Inexact*10+(number[i]-'0');
                        // }
                    }
                    // else if (number[i]=='e')
                    // {
                    //     // if (!exactness_set || exactness_set && exactness)throw Unexpected_Token("Exponent can only appear in inexact num: " + number);                        if (i+1>=len)throw Unexpected_Token("Exponent must be followed by a sign: " + number);
                    //     if (number[i+1]!='+'&&number[i+1]!='-')throw Unexpected_Token("Exponent must be followed by a sign: " + number);
                    //     bool sign_set_exp=number[i+1]=='+';
                    //     if (i+2>=len)throw Unexpected_Token("Exponent must be followed by a sign and at least one digit: " + number);
                    //     exponent_set=true;
                    //     for (int j=i+2;j<len;j++)
                    //     {
                    //         if (!CharSets::is_digit(number[j]))throw Unexpected_Token("Exponent must be followed by a sign and at least one decimal digit: " + number);
                    //         Int2=Int2*10+(number[j]-'0');
                    //     }
                    //     double return_value=Inexact*std::pow(10,sign_set_exp?Int2:-Int2);
                    //     return std::optional< std::variant< double>{}
                    // }
            else if (number[i]=='/')
                        {
                            if (!digit_set)throw Unexpected_Token("Rational number must have a numerator before /: " + number);
                            if (rational_num)throw Unexpected_Token("Multiple / in rational number: " + number);
                            rational_num=true;
                        }
            else throw Unexpected_Token("Invalid character in number: " + number);
                    // else if (number[i]=='.')
        }
        if (!digit_set && !radix_set)return std::nullopt;
        if (radix_set && !digit_set)throw Invalid_Token("Radix specifier must be followed by at least one digit: " + number);

        if (rational_num)
        {
            int gc=std::gcd(Int1,Int2);
            if (Int2==0)throw Invalid_Token("Denominator cannot be zero in rational number: "+number);
            Int1/=gc;
            Int2/=gc;
            std::pair<int,int> r={Int1,Int2};
            if (!sign)r.first=-r.first;
            return r;
        }
        else
        {
            return sign?Int1:-Int1;
        }
    }
}
namespace Reader
{
    using namespace scheme_exception;
    using namespace Lexer;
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

    template <>
    void BooleanDatum::write(std::ostream& out) const
    {
        out << (value ? "#t" : "#f");
    }

    template<>
    void CharacterDatum::write(std::ostream& out) const
    {
        out << "#\\" << value;
    }

    template<>
    void StringDatum::write(std::ostream& out) const
    {
        out << "\"" << value << "\"";
    }

    template<>
    void SymbolDatum::write(std::ostream& out) const
    {
        out << value;
    }

    template<>
    void IntegerDatum::write(std::ostream& out) const
    {
        out << value;
    }

    template<>
    void RationalNumberDatum::write(std::ostream& out) const
    {
        out << value.first << "/" << value.second;
    }

    template<>
    void ListDatum::write(std::ostream& out) const
    {
        out << "(";
        Datum current = Datum(new ListDatum(value));
        while (current.base->getType() == Datum_Type::D_list)
        {
            auto listDatum = std::static_pointer_cast<ListDatum>(current.base);
            listDatum->value.first.base->write(out);
            current = listDatum->value.second;
            if (current.base->getType() == Datum_Type::D_list)
            {
                out << " ";
            }
        }
        if (current.base->getType() != Datum_Type::D_NIL)
        {
            out << " . ";
            current.base->write(out);
        }
        out << ")";
    }
    namespace
    {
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
            throw Invalid_Token("Invalid boolean or character literal");
        }
        Datum read_atom(CharStream &cs)
        {
            std::string token;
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
            while (true) {
                int c = cs.peek();
                if (c == -1) throw Reading_Error("unexpected end of input in list");
                if (c == ')') { cs.get(); break; }
                elements.push_back(read_datum(cs));
            }
            Datum result = Datum(new NilDatum());
            for (auto it : elements| std::ranges::views::reverse) {
                result = Datum(new ListDatum({*it, result}));
            }
            return result;
        }
    }

    Datum read_datum(CharStream &cs)
    {
        switch (cs.peek()) {
        case -1:  throw Reading_Error("unexpected end of input");
        case '(': { cs.get(); return read_list(cs); }
        case ')': throw Reading_Error("unexpected ')'");
        case '\'': { cs.get(); return {new ListDatum({Datum(new SymbolDatum("quote")), read_datum(cs)})}; }
        case '`': { cs.get(); return {new ListDatum({Datum(new SymbolDatum("quasiquote")), read_datum(cs)})}; }
        case ',':
            {
                cs.get();
                if (cs.peek() == '@')
                {
                    cs.get();
                    return {new ListDatum({Datum(new SymbolDatum("unquote-splicing")), read_datum(cs)})};
                }
                else
                {
                    return {new ListDatum({Datum(new SymbolDatum("unquote")), read_datum(cs)})};
                }
            }
        case '"':  return read_string(cs);
        case '#':  return read_boolorchar(cs);
        default:   return read_atom(cs);
        }
    }

}
