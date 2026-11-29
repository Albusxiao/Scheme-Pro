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

    Datum evaluate(const std::string& source, Expander::Expander& expander,
                   Frame::CompileEnv& compile_environment, Frame::Env& environment)
    {
        auto expanded = expander.expand_top_level(read(source));
        if (!expanded) return Datum(new VoidDatum());
        expander.register_aliases(compile_environment);
        return Analyzer::analyze(*expanded, compile_environment).get()->eval(environment);
    }

    void expect_integer(const Datum& value, int expected, const std::string& message)
    {
        check(value.getType() == Datum_Type::D_Integer, message + " (not an integer)");
        check(std::static_pointer_cast<IntegerDatum>(value.base)->value == expected, message);
    }

    void test_closures_and_lexical_scope()
    {
        Expander::Expander expander;
        Frame::CompileEnv compile_environment;
        auto environment = Evaluator::make_global_environment(compile_environment);

        (void)evaluate("(define make-counter "
                       "(lambda (start) (lambda () (set! start (+ start 1)) start)))",
                       expander, compile_environment, *environment);
        (void)evaluate("(define counter (make-counter 0))",
                       expander, compile_environment, *environment);
        expect_integer(evaluate("(counter)", expander, compile_environment, *environment),
                       1, "Closure must retain and mutate its lexical environment");
        expect_integer(evaluate("(counter)", expander, compile_environment, *environment),
                       2, "Captured mutation must persist between calls");

        expect_integer(evaluate("((lambda (x) ((lambda (y) (+ x y)) 4)) 3)",
                                expander, compile_environment, *environment),
                       7, "Nested closures must use lexical rather than dynamic scope");
        expect_integer(evaluate("((lambda args (car args)) 8 9)",
                                expander, compile_environment, *environment),
                       8, "Rest-only lambda parameters must collect arguments");
        expect_integer(evaluate("((lambda (first . rest) (car rest)) 8 9 10)",
                                expander, compile_environment, *environment),
                       9, "Dotted lambda parameters must collect remaining arguments");
        expect_integer(evaluate("(if 0 5 6)", expander, compile_environment, *environment),
                       5, "Only #f is false in Scheme conditionals");
    }

    void test_primitives_and_errors()
    {
        Expander::Expander expander;
        Frame::CompileEnv compile_environment;
        auto environment = Evaluator::make_global_environment(compile_environment);

        const auto quotient = evaluate("(/ 6 4)", expander,
                                       compile_environment, *environment);
        check(quotient.getType() == Datum_Type::D_Rational,
              "Exact division must retain a rational result");
        check(std::static_pointer_cast<RationalNumberDatum>(quotient.base)->value ==
                  std::pair<int, int>(3, 2),
              "Exact division must reduce the resulting fraction");
        const auto pair = evaluate("(cons 1 '(2 3))", expander,
                                   compile_environment, *environment);
        check(pair.getType() == Datum_Type::D_Pair, "cons must return a pair");

        bool rejected = false;
        try {
            (void)evaluate("(1 2)", expander, compile_environment, *environment);
        } catch (const std::exception&) {
            rejected = true;
        }
        check(rejected, "Calling a non-procedure must report an error");

        rejected = false;
        try {
            (void)evaluate("((lambda (x) x))", expander,
                           compile_environment, *environment);
        } catch (const std::exception&) {
            rejected = true;
        }
        check(rejected, "Procedure arity mismatches must report an error");
    }
}

int main()
{
    try {
        test_closures_and_lexical_scope();
        test_primitives_and_errors();
    } catch (const std::exception& error) {
        std::cerr << "Evaluator test failed: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
