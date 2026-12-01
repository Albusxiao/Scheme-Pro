#ifndef SCHEME_PRO_ANALYZER_H
#define SCHEME_PRO_ANALYZER_H

/**
 * @file Analyzer.h
 * @brief This file contains the declaration of the Analyzer namespace and its functions.
 * The Analyzer namespace is responsible for analyzing the abstract syntax tree (AST) of a Scheme program.
 * It provides functions to analyze different types of AST nodes and generate corresponding evaluation results.
 */
#include "Datum.h"
#include "Evaluator.h"
#include "Frame.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace AST {

    using namespace Datum_Utility;
    using namespace Frame;
    /**
     * @brief Base class for all AST nodes.
     * @param eval Evaluates the AST node in the given environment and returns the evaluation result.
     * @param tail_position Indicates whether the node is in a tail context.
     */
    class ASTNodeBase {
    public:
        virtual ~ASTNodeBase() = default;
        virtual Evaluator::EvalResult eval(Env&, bool tail_position) const = 0;
    };

    /**
     * @brief Represents an AST node in the abstract syntax tree.
     */
    class ASTNode {
    public:
        std::shared_ptr<ASTNodeBase> root;
        explicit ASTNode(std::shared_ptr<ASTNodeBase>);
        ASTNodeBase* operator->() const;
        ASTNodeBase& operator*() const;
        [[nodiscard]]ASTNodeBase* get() const;
    };
    /**
     * @brief Represents a literal value in the abstract syntax tree.
     * This class is used to represent literal values such as numbers, strings, and booleans in the AST.
     * It stores the literal value as a Datum.
     */
    class LiteralNode : public ASTNodeBase {
        Datum value;
    public:
        explicit LiteralNode(Datum);
        Evaluator::EvalResult eval(Env&, bool) const override;
    };
    /**
     * @brief Represents a variable reference in the abstract syntax tree.
     * This class is used to represent variable references in the AST.
     * It stores the variable name and its position relevant to the environment.
     */
    class VariableNode : public ASTNodeBase {
        int depth;
        int index;
        std::string var_name;
    public:
        VariableNode(const std::string&, CompileEnv&);
        Evaluator::EvalResult eval(Env&, bool) const override;
    };

    /**
     * @brief Represents an if expression in the abstract syntax tree.
     * This class is used to represent if expressions in the AST.
     * It stores the condition, then branch, and else branch of the 'if 'expression.
     */
    class IfNode : public ASTNodeBase {
        std::shared_ptr<ASTNodeBase> condition;
        std::shared_ptr<ASTNodeBase> thenBranch;
        std::shared_ptr<ASTNodeBase> elseBranch;
    public:
        IfNode(std::shared_ptr<ASTNodeBase>, std::shared_ptr<ASTNodeBase>,
               std::shared_ptr<ASTNodeBase>);
        Evaluator::EvalResult eval(Env&, bool) const override;
    };
    /**
     * @brief Represents a define expression in the abstract syntax tree.
     * This class is used to represent define expressions in the AST.
     * It stores the variable name and the value to be defined.
     */
    class DefNode : public ASTNodeBase {
        int depth;
        int index;
        std::string name;
        std::shared_ptr<ASTNodeBase> value;
    public:
        DefNode(std::string, std::shared_ptr<ASTNodeBase>, CompileEnv&);
        Evaluator::EvalResult eval(Env&, bool) const override;
    };

    /**
     * @brief Represents a quote expression in the abstract syntax tree.
     * This class is used to represent quote expressions in the AST.
     * It stores the quoted value as a Datum.
     */
    class QuoteNode : public ASTNodeBase {
        Datum value;
    public:
        explicit QuoteNode(Datum);
        Evaluator::EvalResult eval(Env&, bool) const override;
    };

    /**
     * @brief Represents a set! expression in the abstract syntax tree.
     * This class is used to represent set! expressions in the AST.
     * It stores the variable name and the value to be set.
     * @attention the variable must be defined in the environment, otherwise an error will be thrown.
     */
    class SetNode : public ASTNodeBase {
        int depth;
        int index;
        std::string name;
        std::shared_ptr<ASTNodeBase> value;
    public:
        SetNode(std::string, std::shared_ptr<ASTNodeBase>, CompileEnv&);
        Evaluator::EvalResult eval(Env&, bool) const override;
    };
    /**
     * @brief Represents a call expression in the abstract syntax tree.
     * This class is used to represent function calls in the AST.
     * It stores the function being called and the arguments passed to the function.
     * @attention the function must be a procedure, otherwise an error will be thrown.
     */
    class CallNode : public ASTNodeBase {
        std::shared_ptr<ASTNodeBase> function;
        std::vector<std::shared_ptr<ASTNodeBase>> arguments;
    public:
        CallNode(std::shared_ptr<ASTNodeBase>,
                 std::vector<std::shared_ptr<ASTNodeBase>>);
        Evaluator::EvalResult eval(Env&, bool) const override;
    };

    /**
     * @brief Represents a lambda expression in the abstract syntax tree.
     * This class is used to represent lambda expressions in the AST.
     * It stores the parameters, rest parameter, and body of the lambda.
     */
    class LambdaNode : public ASTNodeBase {
        std::vector<std::string> parameters;
        std::optional<std::string> rest_parameter;
        std::vector<std::shared_ptr<ASTNodeBase>> body;
    public:
        LambdaNode(std::vector<std::string>, std::optional<std::string>,
                   std::vector<std::shared_ptr<ASTNodeBase>>);
        Evaluator::EvalResult eval(Env&, bool) const override;
    };
    /**
     * @brief Represents a "begin" expression in the abstract syntax tree.
     * This class is used to represent begin expressions in the AST.
     * It stores a sequence of expressions to be evaluated in order.
     */
    class SequenceNode : public ASTNodeBase {
        std::vector<std::shared_ptr<ASTNodeBase>> expressions;
    public:
        explicit SequenceNode(std::vector<std::shared_ptr<ASTNodeBase>>);
        Evaluator::EvalResult eval(Env&, bool) const override;
    };
}

namespace Analyzer {
    using namespace AST;
    ASTNode analyze(const Datum&,CompileEnv&);
}

#endif
