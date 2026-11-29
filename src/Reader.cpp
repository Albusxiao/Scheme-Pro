#include "Reader.h"
#include "Exception.h"
#include <cctype>
#include <numeric>
#include <iostream>
#include <string_view>
namespace Lexer
{
    using namespace scheme_exception;
    namespace
    {
        bool is_ascii_alpha(char ch)
        {
            const auto value = static_cast<unsigned char>(ch);
            return value <= 0x7f && std::isalpha(value);
        }

        bool is_ascii_digit(char ch)
        {
            const auto value = static_cast<unsigned char>(ch);
            return value <= 0x7f && std::isdigit(value);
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
        const auto value = static_cast<unsigned char>(ch);
        return value <= 0x7f && std::isxdigit(value);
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
                                else Int1=Int1*16+(std::isdigit(static_cast<unsigned char>(number[i]))
                                    ? number[i]-'0'
                                    : std::tolower(static_cast<unsigned char>(number[i]))-'a'+10);
                            }
                            else
                            {
                                if (radix!=16)Int2=Int2*radix+(number[i]-'0');
                                else Int2=Int2*16+(std::isdigit(static_cast<unsigned char>(number[i]))
                                    ? number[i]-'0'
                                    : std::tolower(static_cast<unsigned char>(number[i]))-'a'+10);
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
    void DatumBase::write(std::ostream&) const
    {
        throw std::logic_error("Writing is not supported for this datum type");
    }

    Datum::Datum(DatumBase* datum):base(datum){}
    Datum* Datum::operator->(){return this;}
    Datum& Datum::operator*(){return *this;}
    Datum* Datum::get(){return this;}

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

    void NilDatum::write(std::ostream& out) const
    {
        out << "()";
    }
    namespace
    {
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
            Datum tail(new NilDatum());
            while (true) {
                skip_ignored(cs);
                int c = cs.peek();
                if (c == -1) throw Reading_Error("unexpected end of input in list");
                if (c == ')') { cs.get(); break; }

                if (c == '.') {
                    cs.get();
                    if (cs.peek() != -1 &&
                        !CharSets::is_delimiter(static_cast<char>(cs.peek()))) {
                        throw Reading_Error("dot must be a separate token in list");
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
                result = Datum(new ListDatum({*it, result}));
            }
            return result;
        }

        Datum read_abbreviation(CharStream& cs, const std::string& name)
        {
            Datum operand = read_datum(cs);
            Datum tail(new ListDatum({operand, Datum(new NilDatum())}));
            return {new ListDatum({Datum(new SymbolDatum(name)), tail})};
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
