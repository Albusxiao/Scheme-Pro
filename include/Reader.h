//
// Created by Albus on 2026/9/18.
//

#ifndef SCHEME_PRO_READER_H
#define SCHEME_PRO_READER_H
#include <bitset>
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
    private:
        static const std::bitset<256> INITIAL;
        static const std::bitset<256> DIGITS;
        static const std::bitset<256> HEX_DIGITS;
        static const std::bitset<256> SPECIAL_SUBSEQUENT;
        static const std::bitset<256> PECULIAR_IDENTIFIER;
        static const std::bitset<256> DELIMITERS;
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
    enum class Datum_Type
    {
        D_Boolean,
        D_Number,
        D_character,
        D_string,
        D_symbol,
        D_list,
        D_NIL,
        D_vector,
    };
    class DatumBase{
    public:
        Datum_Type type;
        virtual ~DatumBase() = default;
        virtual void write(std::ostream& out) const ;
        [[nodiscard]]Datum_Type getType() const {return type;}
    protected:
        DatumBase(Datum_Type type): type(type) {}
    };
    class Datum{
    public:
        std::shared_ptr<DatumBase> base;
        Datum(DatumBase *);
        Datum* operator->();
        Datum& operator*();
        Datum* get();
    };
    template<typename T,Datum_Type D>
    struct DatumTemplate:DatumBase{
        T value;
        DatumTemplate(T val):DatumBase(D),value(val){};
        void write(std::ostream&) const override;
    };
    using BooleanDatum = DatumTemplate<bool,Datum_Type::D_Boolean>;
    using CharacterDatum = DatumTemplate<char,Datum_Type::D_character>;
    using StringDatum = DatumTemplate<std::string,Datum_Type::D_string>;
    using SymbolDatum = DatumTemplate<std::string,Datum_Type::D_symbol>;
    using IntegerDatum = DatumTemplate<int,Datum_Type::D_Number>;
    // using InexactNumberDatum = DatumTemplate<double,Datum_Type::D_Number>;
    using RationalNumberDatum = DatumTemplate<std::pair<int,int>,Datum_Type::D_Number>;
    using ListDatum = DatumTemplate<std::pair<Datum,Datum>,Datum_Type::D_list>;
    using VectorDatum = DatumTemplate<std::vector<Datum>,Datum_Type::D_vector>;

    struct NilDatum:DatumBase    {
        NilDatum():DatumBase(Datum_Type::D_NIL){};
    };

    class CharStream {
    public:
        explicit CharStream(std::istream&);
        int peek() const;
        int get();
    private:
        std::istream& in_;
        int line_ = 1;
    };
    Datum read_datum(CharStream& stream);

}
#endif