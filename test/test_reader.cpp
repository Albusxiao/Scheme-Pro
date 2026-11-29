#include "Reader.h"

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
    using namespace Reader;

    void check(bool condition, const std::string& message)
    {
        if (!condition) throw std::runtime_error(message);
    }

    Datum read(const std::string& source)
    {
        std::istringstream input(source);
        CharStream stream(input);
        return read_datum(stream);
    }

    template<typename DatumType>
    auto datum_value(const Datum& datum, Datum_Type expected_type)
    {
        check(datum.base->getType() == expected_type, "Unexpected datum type");
        return std::static_pointer_cast<DatumType>(datum.base)->value;
    }

    std::pair<Datum, Datum> pair_value(const Datum& datum)
    {
        check(datum.base->getType() == Datum_Type::D_Pair, "Expected a list pair");
        return std::static_pointer_cast<PairDatum>(datum.base)->value;
    }

    void check_symbol(const Datum& datum, const std::string& expected)
    {
        check(datum.base->getType() == Datum_Type::D_Symbol, "Expected a symbol");
        check(std::static_pointer_cast<SymbolDatum>(datum.base)->value == expected,
              "Unexpected symbol value");
    }

    void check_reader_error(const std::string& source)
    {
        bool threw = false;
        try {
            (void)read(source);
        } catch (const std::exception&) {
            threw = true;
        }
        check(threw, "Expected reader to reject malformed input: " + source);
    }

    void check_abbreviation(const std::string& source, const std::string& name,
                            const std::string& expected_symbol)
    {
        const auto outer = pair_value(read(source));
        check_symbol(outer.first, name);
        const auto body = pair_value(outer.second);
        check_symbol(body.first, expected_symbol);
        check(body.second.base->getType() == Datum_Type::D_NIL,
              "Abbreviation must expand to a proper two-element list");
    }

    void test_booleans()
    {
        check(datum_value<BooleanDatum>(read("#t"), Datum_Type::D_Boolean), "Expected #t");
        check(!datum_value<BooleanDatum>(read("#f"), Datum_Type::D_Boolean), "Expected #f");
        const auto list = pair_value(read("(#t #f)"));
        check(datum_value<BooleanDatum>(list.first, Datum_Type::D_Boolean),
              "Expected first list value #t");
        const auto second = pair_value(list.second);
        check(!datum_value<BooleanDatum>(second.first, Datum_Type::D_Boolean),
              "Expected second list value #f");
        check(second.second.base->getType() == Datum_Type::D_NIL, "Expected proper boolean list");
    }

    void test_character_classes()
    {
        using Lexer::CharSets;
        check(CharSets::is_initial('a') && CharSets::is_initial('Z'),
              "ASCII letters should be valid symbol initials");
        check(CharSets::is_initial('!') && CharSets::is_special_subsequent('@'),
              "Scheme-specific identifier punctuation should be recognized");
        check(CharSets::is_digit('7') && CharSets::is_hex_digit('A'),
              "ctype-backed digit checks should recognize ASCII digits");
        check(CharSets::is_peculiar_identifier('+') && !CharSets::is_peculiar_identifier('*'),
              "Only plus and minus should be peculiar identifiers");
        for (char whitespace : {' ', '\t', '\n', '\r', '\f', '\v'})
            check(CharSets::is_delimiter(whitespace), "ASCII whitespace should delimit tokens");
        check(CharSets::is_delimiter('\'') && CharSets::is_delimiter(','),
              "Quote punctuation should delimit tokens");

    }

    void test_strings_and_characters()
    {
        check(datum_value<StringDatum>(read("\"hello\""), Datum_Type::D_String) == "hello",
              "String contents should be preserved");
        check(datum_value<StringDatum>(read("\"line\\n\\t\\\\\\\"\""), Datum_Type::D_String) ==
                  "line\n\t\\\"",
              "String escapes should be decoded");
        check(datum_value<CharacterDatum>(read("#\\x"), Datum_Type::D_Character) == 'x',
              "Character literal should be read");
    }

    void test_lists()
    {
        const auto empty = read("()");
        check(empty.base->getType() == Datum_Type::D_NIL, "Expected empty list");

        const auto outer = pair_value(read("(alpha (beta) gamma)"));
        check_symbol(outer.first, "alpha");
        const auto nested = pair_value(outer.second);
        const auto nested_item = pair_value(nested.first);
        check_symbol(nested_item.first, "beta");
        check(nested_item.second.base->getType() == Datum_Type::D_NIL,
              "Expected nested one-element list");
        const auto final_item = pair_value(nested.second);
        check_symbol(final_item.first, "gamma");
        check(final_item.second.base->getType() == Datum_Type::D_NIL,
              "Expected proper three-element list");

        const auto commented = pair_value(read("(alpha ; ignored comment\n beta)"));
        check_symbol(commented.first, "alpha");
        check_symbol(pair_value(commented.second).first, "beta");

        const auto improper = pair_value(read("(alpha beta . gamma)"));
        check_symbol(improper.first, "alpha");
        const auto improper_tail = pair_value(improper.second);
        check_symbol(improper_tail.first, "beta");
        check_symbol(improper_tail.second, "gamma");

        const auto dotted_nested = pair_value(read("(alpha . (beta . gamma))"));
        check_symbol(dotted_nested.first, "alpha");
        const auto nested_tail = pair_value(dotted_nested.second);
        check_symbol(nested_tail.first, "beta");
        check_symbol(nested_tail.second, "gamma");

        const auto dotted_symbol = pair_value(read("(alpha.beta)"));
        check_symbol(dotted_symbol.first, "alpha.beta");

        std::ostringstream printed;
        read("(alpha beta . gamma)").base->write(printed);
        check(printed.str() == "(alpha beta . gamma)",
              "Improper list should print with a dotted tail");

        check_reader_error("(. alpha)");
        check_reader_error("(alpha .)");
        check_reader_error("(alpha . beta gamma)");
        check_reader_error("(alpha . beta . gamma)");
        check_reader_error("(.alpha)");
    }

    void test_quote_abbreviations()
    {
        check_abbreviation("'alpha", "quote", "alpha");
        check_abbreviation("`alpha", "quasiquote", "alpha");
        check_abbreviation(",alpha", "unquote", "alpha");
        check_abbreviation(",@alpha", "unquote-splicing", "alpha");

        const auto quoted_list = pair_value(read("'(alpha beta)"));
        check_symbol(quoted_list.first, "quote");
        const auto quoted_body = pair_value(quoted_list.second);
        const auto quoted_items = pair_value(quoted_body.first);
        check_symbol(quoted_items.first, "alpha");
        check_symbol(pair_value(quoted_items.second).first, "beta");
        check(quoted_body.second.base->getType() == Datum_Type::D_NIL,
              "Quoted list should be the sole quote operand");
    }

    void test_syntax_rules_ellipsis()
    {
        check_symbol(read("..."), "...");
        const auto pattern = pair_value(read("(name ...)"));
        check_symbol(pair_value(pattern.second).first, "...");
    }
}

int main()
{
    try {
        test_booleans();
        test_character_classes();
        test_strings_and_characters();
        test_lists();
        test_quote_abbreviations();
        test_syntax_rules_ellipsis();
    } catch (const std::exception& error) {
        std::cerr << "Reader test failed: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
