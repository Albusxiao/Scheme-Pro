#ifndef SCHEME_PRO_ANALYZER_H
#define SCHEME_PRO_ANALYZER_H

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

    class ASTNodeBase {
    public:
        virtual ~ASTNodeBase() = default;
        virtual Evaluator::EvalResult eval(Env&, bool tail_position) const = 0;
    };

    class ASTNode {
    public:
        std::shared_ptr<ASTNodeBase> root;
        explicit ASTNode(std::shared_ptr<ASTNodeBase>);
        explicit ASTNode(std::unique_ptr<ASTNodeBase>);
        ASTNodeBase* operator->() const;
        ASTNodeBase& operator*() const;
        ASTNodeBase* get() const;
    };

    class LiteralNode : public ASTNodeBase {
        Datum value;
    public:
        explicit LiteralNode(Datum);
        Evaluator::EvalResult eval(Env&, bool) const override;
    };

    class VariableNode : public ASTNodeBase {
        int depth;
        int index;
        std::string var_name;
    public:
        VariableNode(const std::string&, CompileEnv&);
        Evaluator::EvalResult eval(Env&, bool) const override;
    };

    class IfNode : public ASTNodeBase {
        std::shared_ptr<ASTNodeBase> condition;
        std::shared_ptr<ASTNodeBase> thenBranch;
        std::shared_ptr<ASTNodeBase> elseBranch;
    public:
        IfNode(std::shared_ptr<ASTNodeBase>, std::shared_ptr<ASTNodeBase>,
               std::shared_ptr<ASTNodeBase>);
        Evaluator::EvalResult eval(Env&, bool) const override;
    };

    class DefNode : public ASTNodeBase {
        int depth;
        int index;
        std::string name;
        std::shared_ptr<ASTNodeBase> value;
    public:
        DefNode(std::string, std::shared_ptr<ASTNodeBase>, CompileEnv&);
        Evaluator::EvalResult eval(Env&, bool) const override;
    };

    class QuoteNode : public ASTNodeBase {
        Datum value;
    public:
        explicit QuoteNode(Datum);
        Evaluator::EvalResult eval(Env&, bool) const override;
    };

    class SetNode : public ASTNodeBase {
        int depth;
        int index;
        std::string name;
        std::shared_ptr<ASTNodeBase> value;
    public:
        SetNode(std::string, std::shared_ptr<ASTNodeBase>, CompileEnv&);
        Evaluator::EvalResult eval(Env&, bool) const override;
    };

    class CallNode : public ASTNodeBase {
        std::shared_ptr<ASTNodeBase> function;
        std::vector<std::shared_ptr<ASTNodeBase>> arguments;
    public:
        CallNode(std::shared_ptr<ASTNodeBase>,
                 std::vector<std::shared_ptr<ASTNodeBase>>);
        Evaluator::EvalResult eval(Env&, bool) const override;
    };

    class LambdaNode : public ASTNodeBase {
        std::vector<std::string> parameters;
        std::optional<std::string> rest_parameter;
        std::vector<std::shared_ptr<ASTNodeBase>> body;
    public:
        LambdaNode(std::vector<std::string>, std::optional<std::string>,
                   std::vector<std::shared_ptr<ASTNodeBase>>);
        Evaluator::EvalResult eval(Env&, bool) const override;
    };

    class SequenceNode : public ASTNodeBase {
        std::vector<std::shared_ptr<ASTNodeBase>> expressions;
    public:
        explicit SequenceNode(std::vector<std::shared_ptr<ASTNodeBase>>);
        Evaluator::EvalResult eval(Env&, bool) const override;
    };
}

namespace Analyzer {
    AST::ASTNode analyze(const Datum_Utility::Datum&, Frame::CompileEnv&);
}

#endif
