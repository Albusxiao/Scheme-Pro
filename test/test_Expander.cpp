#include "Analyzer.h"
#include "Evaluator.h"
#include "Expander.h"
#include "Reader.h"

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
    using namespace Datum_Utility;

    void check(bool condition, const std::string& message)
    {
        if (!condition) throw std::runtime_error(message);
    }

    Datum read(const std::string& source)
    {
        std::istringstream input(source);
        Reader::CharStream stream(input);
        return Reader::read_datum(stream);
    }

    int evaluate(const std::string& source, Expander::Expander& expander,
                 Frame::CompileEnv& compile_environment, Frame::Env& environment)
    {
        std::optional<Datum> expanded;
        try {
            expanded = expander.expand_top_level(read(source));
        } catch (const std::exception& error) {
            throw std::runtime_error(source + ": " + error.what());
        }
        if (!expanded) return 0;
        expander.register_aliases(compile_environment);
        const auto ast = Analyzer::analyze(*expanded, compile_environment);
        const auto result = Evaluator::evaluate(*ast, environment, true);
        check(result.getType() == Datum_Type::D_Integer, "Expected integer result from " + source);
        return std::static_pointer_cast<IntegerDatum>(result.base)->value;
    }

    void test_derived_rules_and_hygiene()
    {
        Expander::Expander expander;
        Frame::CompileEnv compile_environment;
        auto environment = Evaluator::make_global_environment(compile_environment);

        (void)evaluate("(define-syntax when (syntax-rules () "
                       "((when test body ...) (if test (begin body ...) #f))))",
                       expander, compile_environment, *environment);
        (void)evaluate("(define-syntax hygienic (syntax-rules () "
                       "((hygienic expr) (let ((tmp 1)) expr))))",
                       expander, compile_environment, *environment);
        (void)evaluate("(define-syntax inc (syntax-rules () "
                       "((inc value) (+ value 1))))",
                       expander, compile_environment, *environment);

        check(evaluate("(let ((x 2) (y 3)) (+ x y))", expander,
                       compile_environment, *environment) == 5,
              "let must bind multiple variables");
        check(evaluate("(letrec ((fact (lambda (n) (if (= n 0) 1 "
                       "(* n (fact (- n 1))))))) (fact 5))",
                       expander, compile_environment, *environment) == 120,
              "letrec must support recursive procedures");
        check(evaluate("(cond ((= 1 2) 10) ((= 2 2) 20) (else 30))",
                       expander, compile_environment, *environment) == 20,
              "cond must select the first true clause");
        check(evaluate("(cond ((+ 1 1)) (else 9))", expander,
                       compile_environment, *environment) == 2,
              "cond test-only clauses must return the test value");
        check(evaluate("(when #t (+ 2 3))", expander,
                       compile_environment, *environment) == 5,
              "define-syntax must expand ellipsis patterns and templates");
        check(evaluate("(let ((tmp 2)) (hygienic tmp))", expander,
                       compile_environment, *environment) == 2,
              "Introduced bindings must not capture use-site identifiers");
        check(evaluate("(let ((+ (lambda (a b) 99))) (inc 2))", expander,
                       compile_environment, *environment) == 3,
              "Introduced references must retain their definition-site binding");
    }

    void test_macro_definition_position()
    {
        Expander::Expander expander;
        (void)expander.expand_top_level(read("(define value 1)"));
        (void)expander.expand_top_level(read("value"));
        bool rejected = false;
        try {
            (void)expander.expand_top_level(read(
                "(define-syntax late (syntax-rules () ((late) 1)))"));
        } catch (const std::exception&) {
            rejected = true;
        }
        check(rejected, "define-syntax must be rejected after the definition section");
    }

    void test_nested_ellipsis()
    {
        Expander::Expander expander;
        const auto definition = read(
            "(define-syntax rows (syntax-rules () "
            "((rows ((item ...) ...)) (list (list item ...) ...))))");
        check(!expander.expand_top_level(definition),
              "Nested ellipsis macro definition must be accepted");

        const auto expanded = expander.expand_top_level(
            read("(rows ((1 2) (3 4 5)))"));
        check(expanded.has_value(), "Nested ellipsis invocation must expand");

        Frame::CompileEnv compile_environment;
        auto environment = Evaluator::make_global_environment(compile_environment);
        expander.register_aliases(compile_environment);
        const auto ast = Analyzer::analyze(*expanded, compile_environment);
        const auto result = Evaluator::evaluate(*ast, *environment, true);
        check(result.getType() == Datum_Type::D_Pair,
              "Nested ellipsis result must be a list of rows");
        const auto rows = std::static_pointer_cast<PairDatum>(result.base)->value;
        const auto integers = [](Datum list) {
            std::vector<int> values;
            while (list.getType() == Datum_Type::D_Pair) {
                const auto pair = std::static_pointer_cast<PairDatum>(list.base);
                check(pair->value.first.getType() == Datum_Type::D_Integer,
                      "Expanded row must contain integers");
                values.push_back(
                    std::static_pointer_cast<IntegerDatum>(pair->value.first.base)->value);
                list = pair->value.second;
            }
            check(list.getType() == Datum_Type::D_NIL, "Expanded row must be a proper list");
            return values;
        };
        check(integers(rows.first) == std::vector<int>({1, 2}) &&
                  rows.second.getType() == Datum_Type::D_Pair &&
                  integers(std::static_pointer_cast<PairDatum>(rows.second.base)->value.first) ==
                      std::vector<int>({3, 4, 5}),
              "Nested ellipses must preserve each repeated row");
    }
}

int main()
{
    try {
        test_derived_rules_and_hygiene();
        test_macro_definition_position();
        test_nested_ellipsis();
    } catch (const std::exception& error) {
        std::cerr << "Expander test failed: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
