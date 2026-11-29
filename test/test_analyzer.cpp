#include "Analyzer.h"
#include "Evaluator.h"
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

    template<typename Node>
    void check_node(const std::string& source, Frame::CompileEnv& environment,
                    const std::string& message)
    {
        auto node = Analyzer::analyze(read(source), environment);
        check(dynamic_cast<Node*>(node.get()) != nullptr, message);
    }

    void test_core_ast_nodes()
    {
        Frame::CompileEnv compile_environment;
        auto environment = Evaluator::make_global_environment(compile_environment);
        (void)environment;

        check_node<AST::LiteralNode>("17", compile_environment,
                                     "Integer expression must analyze as a literal");
        check_node<AST::QuoteNode>("'(a b)", compile_environment,
                                   "quote must analyze as a quote node");
        check_node<AST::IfNode>("(if #t 1 2)", compile_environment,
                                "if must analyze as a conditional node");
        check_node<AST::CallNode>("(+ 1 2)", compile_environment,
                                  "Application must analyze as a call node");
        check_node<AST::LambdaNode>("(lambda (x . rest) x)", compile_environment,
                                    "lambda must analyze as a lambda node");

        auto definition = Analyzer::analyze(read("(define answer 42)"), compile_environment);
        check(dynamic_cast<AST::DefNode*>(definition.get()) != nullptr,
              "define must analyze as a definition node");
        check_node<AST::SetNode>("(set! answer 43)", compile_environment,
                                 "set! must analyze as an assignment node");
        check_node<AST::VariableNode>("answer", compile_environment,
                                      "Bound identifiers must analyze as variable nodes");
    }

    void test_rejects_malformed_forms()
    {
        Frame::CompileEnv compile_environment;
        auto environment = Evaluator::make_global_environment(compile_environment);
        (void)environment;

        for (const auto& source : {"(if #t 1 2 3)", "(quote a b)",
                                   "(set! missing 1)", "(lambda (x x) x)",
                                   "(define value)", "(unknown 1)"}) {
            bool rejected = false;
            try {
                (void)Analyzer::analyze(read(source), compile_environment);
            } catch (const std::exception&) {
                rejected = true;
            }
            check(rejected, "Analyzer must reject malformed form: " + std::string(source));
        }
    }
}

int main()
{
    try {
        test_core_ast_nodes();
        test_rejects_malformed_forms();
    } catch (const std::exception& error) {
        std::cerr << "Analyzer test failed: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
