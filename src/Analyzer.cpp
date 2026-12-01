#include "Analyzer.h"

#include "Evaluator.h"
#include "Exception.h"

#include <algorithm>
#include <unordered_set>
#include <utility>

namespace {
    using namespace Datum_Utility;
    using namespace SchemeException;
    /**
     * @brief Extracts the elements of a proper list from a Datum.(Paired form)
     * @param list The Datum representing the list.
     * @return A vector containing the elements of the list.
     * @throws Incorrect_Form If the Datum is not a proper list.
     */
    std::vector<Datum> list_elements(const Datum& list, const std::string& form)
    {
        std::vector<Datum> result;
        Datum current = list;
        while (current.getType() == Datum_Type::D_Pair) {
            const auto pair = std::static_pointer_cast<PairDatum>(current.base);
            result.push_back(pair->value.first);
            current = pair->value.second;
        }
        if (current.getType() != Datum_Type::D_NIL)
            throw Incorrect_Form(form + " must be a proper list", Position::Analyzer);
        return result;
    }
    /**
     * @brief Extracts the name of a symbol from a Datum.
     * @param datum The Datum representing the symbol.
     * @param form The name of the form being analyzed (for error reporting).
     * @return The name of the symbol as a string.
     * @throws Incorrect_Form If the Datum is not a symbol.
     */
    std::string symbol_name(const Datum& datum, const std::string& form)
    {
        if (datum.getType() != Datum_Type::D_Symbol)
            throw Incorrect_Form(form + " expects an identifier", Position::Analyzer);
        return std::static_pointer_cast<SymbolDatum>(datum.base)->value;
    }

    Datum make_symbol(const std::string& name)
    {
        return {new SymbolDatum(name)};
    }

    Datum make_list(const std::vector<Datum>& items)
    {
        Datum result(NilAccessor::nil_datum());
        for (auto item = items.rbegin(); item != items.rend(); ++item)
            result = Datum(new PairDatum({*item, result}));
        return result;
    }

    std::pair<std::vector<std::string>, std::optional<std::string>>
    parse_formals(const Datum& formals)
    {
        std::vector<std::string> required;
        std::optional<std::string> rest;
        std::unordered_set<std::string> seen;
        Datum current = formals;
        while (current.getType() == Datum_Type::D_Pair) {
            const auto pair = std::static_pointer_cast<PairDatum>(current.base);
            const auto name = symbol_name(pair->value.first, "lambda");
            if (!seen.insert(name).second)
                throw Incorrect_Form("lambda parameter is duplicated: " + name,
                                     Position::Analyzer);
            required.push_back(name);
            current = pair->value.second;
        }
        if (current.getType() == Datum_Type::D_Symbol) {
            rest = std::static_pointer_cast<SymbolDatum>(current.base)->value;
            if (!seen.insert(*rest).second)
                throw Incorrect_Form("lambda rest parameter is duplicated: " + *rest,
                                     Position::Analyzer);
        } else if (current.getType() != Datum_Type::D_NIL) {
            throw Incorrect_Form("lambda parameter list must be proper or dotted",
                                 Position::Analyzer);
        }
        return {std::move(required), std::move(rest)};
    }

    std::shared_ptr<AST::ASTNodeBase> analyze_lambda(
        const Datum& formals, const std::vector<Datum>& body, Frame::CompileEnv& env)
    {
        if (body.empty())
            throw Incorrect_Form("lambda requires at least one body expression",
                                 Position::Analyzer);
        auto [parameters, rest_parameter] = parse_formals(formals);
        std::vector<std::string> locals = parameters;
        if (rest_parameter) locals.push_back(*rest_parameter);
        Frame::CompileEnv lambda_env(&env, locals);
        std::vector<std::shared_ptr<AST::ASTNodeBase>> analyzed_body;
        analyzed_body.reserve(body.size());
        for (const auto& expression : body)
            analyzed_body.push_back(Analyzer::analyze(expression, lambda_env).root);
        return std::make_shared<AST::LambdaNode>(
            std::move(parameters), std::move(rest_parameter), std::move(analyzed_body));
    }
}

namespace AST {
    ASTNode::ASTNode(std::shared_ptr<ASTNodeBase> value) : root(std::move(value)) {}
    ASTNodeBase* ASTNode::operator->() const { return root.get(); }
    ASTNodeBase& ASTNode::operator*() const { return *root; }
    ASTNodeBase* ASTNode::get() const { return root.get(); }

    LiteralNode::LiteralNode(Datum value) : value(std::move(value)) {}
    Evaluator::EvalResult LiteralNode::eval(Env&, bool) const { return value; }

    VariableNode::VariableNode(const std::string& name, CompileEnv& env)
        : var_name(name)
    {
        const auto address = env.resolve(name);
        if (address.first < 0)
            throw Analyzer_Error("Unbound variable: " + name, Position::Analyzer);
        depth = address.first;
        index = address.second;
    }

    Evaluator::EvalResult VariableNode::eval(Env& env, bool) const
    {
        return env.get(depth, index);
    }

    IfNode::IfNode(std::shared_ptr<ASTNodeBase> cond,
                   std::shared_ptr<ASTNodeBase> then_branch,
                   std::shared_ptr<ASTNodeBase> else_branch)
        : condition(std::move(cond)), thenBranch(std::move(then_branch)),
          elseBranch(std::move(else_branch)) {}

    Evaluator::EvalResult IfNode::eval(Env& env, bool tail_position) const
    {
        const Datum test = Evaluator::evaluate(*condition, env);
        const bool false_value = test.getType() == Datum_Type::D_Boolean &&
            !std::static_pointer_cast<BooleanDatum>(test.base)->value;
        return false_value ? elseBranch->eval(env, tail_position)
                           : thenBranch->eval(env, tail_position);
    }

    DefNode::DefNode(std::string name, std::shared_ptr<ASTNodeBase> value,
                     CompileEnv& env)
        : name(std::move(name)), value(std::move(value))
    {
        const auto address = env.resolve(this->name);
        if (address.first < 0)
            throw Analyzer_Error("Internal error: definition binding was not reserved",
                                 Position::Analyzer);
        depth = address.first;
        index = address.second;
    }

    Evaluator::EvalResult DefNode::eval(Env& env, bool) const
    {
        Datum result = Evaluator::evaluate(*value, env);
        env.set(depth, index, result);
        return Datum(new VoidDatum());
    }

    QuoteNode::QuoteNode(Datum value) : value(std::move(value)) {}
    Evaluator::EvalResult QuoteNode::eval(Env&, bool) const { return value; }

    SetNode::SetNode(std::string name, std::shared_ptr<ASTNodeBase> value,
                     CompileEnv& env)
        : name(std::move(name)), value(std::move(value))
    {
        const auto address = env.resolve(this->name);
        if (address.first < 0)
            throw Analyzer_Error("set!: unbound variable: " + this->name,
                                 Position::Analyzer);
        depth = address.first;
        index = address.second;
    }

    Evaluator::EvalResult SetNode::eval(Env& env, bool) const
    {
        Datum result = Evaluator::evaluate(*value, env);
        env.set(depth, index, result);
        return Datum(new VoidDatum());
    }

    CallNode::CallNode(std::shared_ptr<ASTNodeBase> function,
                       std::vector<std::shared_ptr<ASTNodeBase>> arguments)
        : function(std::move(function)), arguments(std::move(arguments)) {}

    Evaluator::EvalResult CallNode::eval(Env& env, bool tail_position) const
    {
        Datum procedure = Evaluator::evaluate(*function, env);
        std::vector<Datum> values;
        values.reserve(arguments.size());
        for (const auto& argument : arguments)
            values.push_back(Evaluator::evaluate(*argument, env));
        if (tail_position)
            return Evaluator::EvalResult::tail_call(
                std::move(procedure), std::move(values), env.shared_from_this());
        return Evaluator::apply(procedure, values, env);
    }

    LambdaNode::LambdaNode(std::vector<std::string> parameters,
                           std::optional<std::string> rest_parameter,
                           std::vector<std::shared_ptr<ASTNodeBase>> body)
        : parameters(std::move(parameters)), rest_parameter(std::move(rest_parameter)),
          body(std::move(body)) {}

    Evaluator::EvalResult LambdaNode::eval(Env& env, bool) const
    {
        return Datum(new Evaluator::ClosureProcedure(
            parameters, rest_parameter, body, env.shared_from_this()));
    }

    SequenceNode::SequenceNode(std::vector<std::shared_ptr<ASTNodeBase>> expressions)
        : expressions(std::move(expressions)) {}

    Evaluator::EvalResult SequenceNode::eval(Env& env, bool tail_position) const
    {
        Datum result(new VoidDatum());
        for (size_t i = 0; i < expressions.size(); ++i) {
            if (i + 1 == expressions.size())
                return expressions[i]->eval(env, tail_position);
            result = Evaluator::evaluate(*expressions[i], env);
        }
        return result;
    }
}

namespace Analyzer {
    using namespace AST;
    using namespace Datum_Utility;
    using namespace SchemeException;

    ASTNode analyze(const Datum& value, CompileEnv& env)
    {
        switch (value.getType()) {
        case Datum_Type::D_Boolean:
        case Datum_Type::D_Integer:
        case Datum_Type::D_Rational:
        case Datum_Type::D_Character:
        case Datum_Type::D_String:
        case Datum_Type::D_Void:
            return ASTNode(std::make_shared<LiteralNode>(value));
        case Datum_Type::D_Symbol:
            return ASTNode(std::make_shared<VariableNode>(
                std::static_pointer_cast<SymbolDatum>(value.base)->value, env));
        case Datum_Type::D_Pair:
            break;
        default:
            throw Analyzer_Error("Unsupported datum type for analysis", Position::Analyzer);
        }

        const auto form = list_elements(value, "expression");
        if (form.empty())
            throw Incorrect_Form("The empty list is not an expression", Position::Analyzer);

        const std::string* keyword = nullptr;
        if (form[0].getType() == Datum_Type::D_Symbol)
            keyword = &std::static_pointer_cast<SymbolDatum>(form[0].base)->value;

        if (keyword && *keyword == "quote") {
            if (form.size() != 2)
                throw Incorrect_Form("quote expects exactly one datum", Position::Analyzer);
            return ASTNode(std::make_shared<QuoteNode>(form[1]));
        }

        if (keyword && *keyword == "if") {
            if (form.size() != 3 && form.size() != 4)
                throw Incorrect_Form("if expects two or three operands", Position::Analyzer);
            auto condition = analyze(form[1], env).root;
            auto consequent = analyze(form[2], env).root;
            auto alternative = form.size() == 4
                ? analyze(form[3], env).root
                : std::make_shared<LiteralNode>(Datum(new VoidDatum()));
            return ASTNode(std::make_shared<IfNode>(
                std::move(condition), std::move(consequent), std::move(alternative)));
        }

        if (keyword && *keyword == "lambda") {
            if (form.size() < 3)
                throw Incorrect_Form("lambda expects formals and a body", Position::Analyzer);
            std::vector<Datum> body(form.begin() + 2, form.end());
            return ASTNode(analyze_lambda(form[1], body, env));
        }

        if (keyword && *keyword == "begin") {
            if (form.size() < 2)
                throw Incorrect_Form("begin requires at least one expression", Position::Analyzer);
            std::vector<std::shared_ptr<ASTNodeBase>> expressions;
            expressions.reserve(form.size() - 1);
            for (size_t i = 1; i < form.size(); ++i)
                expressions.push_back(analyze(form[i], env).root);
            return ASTNode(std::make_shared<SequenceNode>(std::move(expressions)));
        }

        if (keyword && *keyword == "define") {
            if (!env.is_global())
                throw Incorrect_Form("define is only supported at top level", Position::Analyzer);
            if (form.size() < 3)
                throw Incorrect_Form("define requires a name and a value", Position::Analyzer);

            std::string name;
            Datum expression(new VoidDatum());
            if (form[1].getType() == Datum_Type::D_Symbol) {
                if (form.size() != 3)
                    throw Incorrect_Form("define expects exactly one value", Position::Analyzer);
                name = symbol_name(form[1], "define");
                expression = form[2];
            } else if (form[1].getType() == Datum_Type::D_Pair) {
                const auto signature = std::static_pointer_cast<PairDatum>(form[1].base)->value;
                name = symbol_name(signature.first, "define");
                std::vector<Datum> body(form.begin() + 2, form.end());
                std::vector<Datum> lambda{make_symbol("lambda"), signature.second};
                lambda.insert(lambda.end(), body.begin(), body.end());
                expression = make_list(lambda);
            } else {
                throw Incorrect_Form("define expects an identifier or function signature",
                                     Position::Analyzer);
            }

            if (env.resolve(name).first == 0)
                throw Double_Definition("Variable " + name + " is already defined",
                                        Position::Analyzer);
            env.add(name);
            try {
                auto analyzed_value = analyze(expression, env).root;
                return ASTNode(std::make_shared<DefNode>(
                    name, std::move(analyzed_value), env));
            } catch (...) {
                env.remove_last();
                throw;
            }
        }

        if (keyword && *keyword == "set!") {
            if (form.size() != 3)
                throw Incorrect_Form("set! expects an identifier and a value",
                                     Position::Analyzer);
            const std::string name = symbol_name(form[1], "set!");
            return ASTNode(std::make_shared<SetNode>(
                name, analyze(form[2], env).root, env));
        }

        auto function = analyze(form[0], env).root;
        std::vector<std::shared_ptr<ASTNodeBase>> arguments;
        arguments.reserve(form.size() - 1);
        for (size_t i = 1; i < form.size(); ++i)
            arguments.push_back(analyze(form[i], env).root);
        return ASTNode(std::make_shared<CallNode>(
            std::move(function), std::move(arguments)));
    }
}
