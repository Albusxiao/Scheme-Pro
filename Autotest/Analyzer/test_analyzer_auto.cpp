#include "Analyzer.h"
#include "Exception.h"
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
        {"literal-boolean-true", "#t", "LiteralNode"},
        {"literal-boolean-false", "#f", "LiteralNode"},
        {"literal-integer", "42", "LiteralNode"},
        {"literal-rational", "3/4", "LiteralNode"},
        {"literal-string", "\"scheme\"", "LiteralNode"},
        {"literal-character", "#\\x", "LiteralNode"},
        {"quote-symbol", "'hello", "QuoteNode"},
        {"quote-proper-list", "'(a b c)", "QuoteNode"},
        {"quote-dotted-list", "'(a . b)", "QuoteNode"},
        {"if-true-branch", "(if #t 1 2)", "IfNode"},
        {"if-false-branch", "(if #f 1 2)", "IfNode"},
        {"if-number-is-true", "(if 0 1 2)", "IfNode"},
        {"if-without-alternative", "(if #f 1)", "IfNode"},
        {"begin-last-result", "(begin 1 2 3)", "SequenceNode"},
        {"and-empty", "(and)", "AndNode"},
        {"or-empty", "(or)", "OrNode"},
        {"and-last-value", "(and #t 17)", "AndNode"},
        {"and-short-circuit", "(and #f (/ 1 0))", "AndNode"},
        {"or-first-truthy-value", "(or #f 9 (/ 1 0))", "OrNode"},
        {"or-all-false", "(or #f #f)", "OrNode"},
        {"lambda-single-argument", "(lambda (x) x)", "LambdaNode"},
        {"lambda-multiple-arguments", "(lambda (x y) (+ x y))", "LambdaNode"},
        {"lambda-rest-only", "(lambda args (car args))", "LambdaNode"},
        {"lambda-dotted-rest", "(lambda (x . rest) (car rest))", "LambdaNode"},
        {"lambda-multiple-body", "(lambda (x) (+ x 1) (* x 2))", "LambdaNode"},
        {"lambda-lexical-capture", "(lambda (x) (lambda (y) (+ x y)))", "LambdaNode"},
        {"primitive-call", "(+ 1 2 3)", "CallNode"},
        {"nested-procedure-call", "(+ (* 2 3) (- 9 4))", "CallNode"},
        {"define-and-reference", "(define answer 42) answer", "VariableNode"},
        {"set-existing-variable", "(define value 1) (set! value 8)", "SetNode"},
        {"function-definition-shorthand",
         "(define (square x) (* x x)) (square 7)", "CallNode"},
        {"recursive-function",
         "(define (fact n) (if (= n 0) 1 (* n (fact (- n 1))))) (fact 5)", "CallNode"},
        {"and-returns-last-expression", "(and 1 2 3)", "AndNode"},
        {"or-does-not-evaluate-tail", "(or 1 (/ 1 0))", "OrNode"},
        {"call-list-primitive", "(list 1 2 3)", "CallNode"},
        {"reject-malformed-if", "(if #t 1 2 3)", "Incorrect_Form", true},
        {"reject-quote-arity", "(quote a b)", "Incorrect_Form", true},
        {"reject-empty-begin", "(begin)", "Incorrect_Form", true},
        {"reject-duplicate-formals", "(lambda (x x) x)", "Incorrect_Form", true},
        {"reject-unbound-variable", "not-defined", "Unbound_Variable_Error", true},
    };

    std::string node_type(const AST::ASTNode& node)
    {
#define CHECK_NODE(Type) if (dynamic_cast<AST::Type*>(node.get())) return #Type
        CHECK_NODE(LiteralNode);
        CHECK_NODE(VariableNode);
        CHECK_NODE(IfNode);
        CHECK_NODE(DefNode);
        CHECK_NODE(QuoteNode);
        CHECK_NODE(SetNode);
        CHECK_NODE(CallNode);
        CHECK_NODE(LambdaNode);
        CHECK_NODE(SequenceNode);
        CHECK_NODE(AndNode);
        CHECK_NODE(OrNode);
#undef CHECK_NODE
        return "UnknownNode";
    }

    bool run_case(const TestCase& test)
    {
        Frame::CompileEnv compile_environment;
        for (const auto* name : {"+", "-", "*", "/", "=", "<", ">", "<=", ">=",
                                 "cons", "car", "cdr", "list"})
            compile_environment.add(name);

        std::istringstream input(test.source);
        Reader::CharStream stream(input);
        try {
            std::string actual = "UnknownNode";
            while (true) {
                input >> std::ws;
                if (input.peek() == std::char_traits<char>::eof()) break;
                auto expression = Reader::read_datum(stream);
                actual = node_type(Analyzer::analyze(expression, compile_environment));
            }
            if (test.expects_error) {
                std::cerr << "FAIL " << test.name << ": expected Analyzer error "
                          << test.expected << '\n';
                return false;
            }
            if (actual != test.expected) {
                std::cerr << "FAIL " << test.name << ": expected "
                          << test.expected << ", got " << actual << '\n';
                return false;
            }
            return true;
        } catch (const SchemeException::Analyzer_Error& error) {
            if (test.expects_error && std::string(test.expected) == error.category())
                return true;
            std::cerr << "FAIL " << test.name << ": unexpected Analyzer error ["
                      << error.category() << "]: " << error.what() << '\n';
            return false;
        } catch (const std::exception& error) {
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
    std::cout << passed << '/' << cases.size() << " Analyzer tests passed\n";
    return passed == static_cast<int>(cases.size()) ? 0 : 1;
}
