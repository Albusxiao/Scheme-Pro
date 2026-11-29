//
// Created by Albus on 2026/11/29.
//

#ifndef SCHEME_PRO_DATUM_H
#define SCHEME_PRO_DATUM_H
#include <iostream>
#include <memory>
#include <string>
#include <vector>
namespace Datum_Utility
{
    enum class Datum_Type
    {
        D_Boolean,
        D_Integer,
        D_Rational,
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
    using IntegerDatum = DatumTemplate<int,Datum_Type::D_Integer>;
    // using InexactNumberDatum = DatumTemplate<double,Datum_Type::D_Number>;
    using RationalNumberDatum = DatumTemplate<std::pair<int,int>,Datum_Type::D_Rational>;
    using PairDatum = DatumTemplate<std::pair<Datum,Datum>,Datum_Type::D_list>;

    using VectorDatum = DatumTemplate<std::vector<Datum>,Datum_Type::D_vector>;

    struct NilDatum:DatumBase    {
        NilDatum():DatumBase(Datum_Type::D_NIL){};
        void write(std::ostream& out) const override;
    };
}
#endif //SCHEME_PRO_DATUM_H
