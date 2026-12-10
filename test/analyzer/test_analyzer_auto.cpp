#include "Analyzer.h"
#include "Exception.h"
#include "Evaluator.h"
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
        {"call-list-primitive", "(list 1 2 3)", "CallNode"},
        {"reject-malformed-if", "(if #t 1 2 3)", "Incorrect_Form", true},
        {"reject-quote-arity", "(quote a b)", "Incorrect_Form", true},
        {"reject-empty-begin", "(begin)", "Incorrect_Form", true},
        {"reject-duplicate-formals", "(lambda (x x) x)", "Incorrect_Form", true},
        {"reject-unbound-variable", "not-defined", "Analyzer_Error", true},
        {"reject-unbound-set", "(set! missing 1)", "Analyzer_Error", true},
        {"reject-missing-lambda-body", "(lambda (x))", "Incorrect_Form", true},
        {"reject-empty-application", "()", "Analyzer_Error", true},
        {"reject-malformed-formals", "(lambda (x . 1) x)", "Incorrect_Form", true},
        {"reject-definition-inside-lambda",
         "(lambda (x) (define y x))", "Incorrect_Form", true},
        {"reject-duplicate-definition",
         "(define value 1) (define value 2)", "Double_Definition", true},
        {"reject-define-arity", "(define value 1 2)", "Incorrect_Form", true},
        {"reject-set-arity", "(set! value)", "Incorrect_Form", true},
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
#undef CHECK_NODE
        return "UnknownNode";
    }

    bool matches_error(const SchemeException::Analyzer_Error& error,
                       const std::string& expected)
    {
        if (expected == "Incorrect_Form")
            return dynamic_cast<const SchemeException::Incorrect_Form*>(&error) != nullptr;
        if (expected == "Double_Definition")
            return dynamic_cast<const SchemeException::Double_Definition*>(&error) != nullptr;
        return expected == "Analyzer_Error";
    }

    bool run_case(const TestCase& test)
    {
        Frame::CompileEnv compile_environment;
        auto runtime_environment = Evaluator::make_global_environment(compile_environment);
        (void)runtime_environment;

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
            if (test.expects_error && matches_error(error, test.expected)) return true;
            std::cerr << "FAIL " << test.name << ": unexpected Analyzer error: "
                      << error.what() << '\n';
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
