#include "Reader.h"

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {
    struct TestCase {
        const char* name;
        const char* source;
        const char* expected;
        bool expects_error = false;
    };

    const std::vector<TestCase> cases{
        {"boolean-true", "#t", "#t"},
        {"boolean-false", "#f", "#f"},
        {"integer-zero", "0", "0"},
        {"integer-positive", "123", "123"},
        {"integer-negative", "-456", "-456"},
        {"integer-minimum", "-2147483648", "-2147483648"},
        {"integer-maximum", "2147483647", "2147483647"},
        {"radix-binary", "#b101010", "42"},
        {"radix-octal", "#o52", "42"},
        {"radix-decimal", "#d42", "42"},
        {"radix-hexadecimal", "#x2A", "42"},
        {"rational-basic", "3/4", "3/4"},
        {"rational-normalized", "6/8", "3/4"},
        {"rational-zero", "0/7", "0/1"},
        {"rational-integer-value", "8/4", "2/1"},
        {"rational-negative-numerator", "-3/2", "-3/2"},
        {"rational-binary", "#b101/10", "5/2"},
        {"rational-hexadecimal", "#x10/4", "4/1"},
        {"character-lowercase", "#\\a", "#\\a"},
        {"character-uppercase", "#\\Z", "#\\Z"},
        {"character-digit", "#\\7", "#\\7"},
        {"empty-string", "\"\"", "\"\""},
        {"plain-string", "\"hello\"", "\"hello\""},
        {"string-with-space", "\"hello world\"", "\"hello world\""},
        {"symbol-basic", "alpha", "alpha"},
        {"symbol-punctuation", "set!", "set!"},
        {"symbol-ellipsis", "...", "..."},
        {"symbol-period", "alpha.beta", "alpha.beta"},
        {"empty-list", "()", "()"},
        {"proper-list", "(a b c)", "(a b c)"},
        {"nested-list", "(a (b c) d)", "(a (b c) d)"},
        {"dotted-list", "(a b . c)", "(a b . c)"},
        {"nested-dotted-tail", "(a . (b . c))", "(a b . c)"},
        {"quote-abbreviation", "'x", "(quote x)"},
        {"quasiquote-abbreviation", "`(a b)", "(quasiquote (a b))"},
        {"unquote-abbreviation", ",x", "(unquote x)"},
        {"line-comment", "; ignored\n42", "42"},
        {"comment-in-list", "(a ; ignored\n b)", "(a b)"},
        {"reject-invalid-boolean", "#tfoo", "", true},
        {"reject-zero-denominator", "1/0", "", true},
    };

    bool run_case(const TestCase& test)
    {
        try {
            std::istringstream input(test.source);
            Reader::CharStream stream(input);
            const auto datum = Reader::read_datum(stream);
            if (test.expects_error) {
                std::cerr << "FAIL " << test.name << ": expected a Reader error\n";
                return false;
            }
            std::ostringstream output;
            datum.base->write(output);
            if (output.str() != test.expected) {
                std::cerr << "FAIL " << test.name << ": expected `"
                          << test.expected << "`, got `" << output.str() << "`\n";
                return false;
            }
            return true;
        } catch (const std::exception& error) {
            if (test.expects_error) return true;
            std::cerr << "FAIL " << test.name << ": unexpected exception: "
                      << error.what() << '\n';
            return false;
        }
    }
}

int main()
{
    int passed = 0;
    for (const auto& test : cases) {
        if (run_case(test)) {
            ++passed;
            std::cout << "PASS " << test.name << '\n';
        }
    }
    std::cout << passed << '/' << cases.size() << " Reader tests passed\n";
    return passed == static_cast<int>(cases.size()) ? 0 : 1;
}
