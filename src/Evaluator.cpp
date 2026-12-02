#include "Evaluator.h"

#include "Analyzer.h"
#include "Exception.h"

#include <cstdint>
#include <iostream>
#include <numeric>
#include <ranges>
#include <sstream>
#include <utility>

namespace {
    using namespace Datum_Utility;
    using SchemeException::Evaluator_Error;

    struct Rational {
        std::int64_t numerator;
        std::int64_t denominator;
    };

    Rational number_value(const Datum& value)
    {
        if (value.getType() == Datum_Type::D_Integer)
            return {std::static_pointer_cast<IntegerDatum>(value.base)->value, 1};
        if (value.getType() == Datum_Type::D_Rational) {
            const auto number =
                std::static_pointer_cast<RationalNumberDatum>(value.base)->value;
            return {number.first, number.second};
        }
        throw Evaluator_Error("Expected a number");
    }

    Datum make_number(Rational value)
    {
        if (value.denominator == 0)
            throw Evaluator_Error("Division by zero");
        if (value.denominator < 0) {
            value.numerator = -value.numerator;
            value.denominator = -value.denominator;
        }
        const auto divisor = std::gcd(value.numerator, value.denominator);
        value.numerator /= divisor;
        value.denominator /= divisor;
        if (value.denominator == 1) {
            if (value.numerator < INT32_MIN || value.numerator > INT32_MAX)
                throw Evaluator_Error("Integer result is out of range");
            return {new IntegerDatum(static_cast<int>(value.numerator))};
        }
        if (value.numerator < INT32_MIN || value.numerator > INT32_MAX ||
            value.denominator > INT32_MAX)
            throw Evaluator_Error("Rational result is out of range");
        return {
            new RationalNumberDatum({
        static_cast<int>(value.numerator), static_cast<int>(value.denominator)})
        };
    }

    void require_arity(const std::string& name, const std::vector<Datum>& args,
                       size_t minimum, size_t maximum)
    {
        if (args.size() < minimum || args.size() > maximum)
            throw Evaluator_Error(name + ": wrong number of arguments");
    }

    Datum make_list(const std::vector<Datum>& values)
    {
        Datum result(NilAccessor::nil_datum());
        for (auto value :values|std::ranges::views::reverse)
            result = Datum(new PairDatum({*value, result}));
        return result;
    }

    bool is_proper_list(const Datum& value)
    {
        Datum current = value;
        while (current.getType() == Datum_Type::D_Pair)
            current = std::static_pointer_cast<PairDatum>(current.base)->value.second;
        return current.getType() == Datum_Type::D_NIL;
    }

    bool eq(const Datum& left, const Datum& right)
    {
        if (left.base == right.base) return true;
        if (left.getType() != right.getType()) return false;
        switch (left.getType()) {
        case Datum_Type::D_Integer:
            return std::static_pointer_cast<IntegerDatum>(left.base)->value ==
                   std::static_pointer_cast<IntegerDatum>(right.base)->value;
        case Datum_Type::D_Boolean:
            return std::static_pointer_cast<BooleanDatum>(left.base)->value ==
                   std::static_pointer_cast<BooleanDatum>(right.base)->value;
        case Datum_Type::D_Symbol:
            return std::static_pointer_cast<SymbolDatum>(left.base)->value ==
                   std::static_pointer_cast<SymbolDatum>(right.base)->value;
        default:
            return false;
        }
    }

    bool equal(const Datum& left, const Datum& right)
    {
        std::vector<std::pair<Datum, Datum>> pending{{left, right}};
        while (!pending.empty()) {
            auto [a, b] = std::move(pending.back());
            pending.pop_back();
            if (eq(a, b)) continue;

            const auto a_type = a.getType();
            const auto b_type = b.getType();
            const bool a_number = a_type == Datum_Type::D_Integer ||
                                  a_type == Datum_Type::D_Rational;
            const bool b_number = b_type == Datum_Type::D_Integer ||
                                  b_type == Datum_Type::D_Rational;
            if (a_number && b_number) {
                const auto x = number_value(a);
                const auto y = number_value(b);
                if (x.numerator * y.denominator != y.numerator * x.denominator)
                    return false;
            } else if (a_type != b_type) {
                return false;
            } else if (a_type == Datum_Type::D_Character) {
                if (std::static_pointer_cast<CharacterDatum>(a.base)->value !=
                    std::static_pointer_cast<CharacterDatum>(b.base)->value)
                    return false;
            } else if (a_type == Datum_Type::D_String) {
                if (std::static_pointer_cast<StringDatum>(a.base)->value !=
                    std::static_pointer_cast<StringDatum>(b.base)->value)
                    return false;
            } else if (a_type == Datum_Type::D_Pair) {
                const auto& x = std::static_pointer_cast<PairDatum>(a.base)->value;
                const auto& y = std::static_pointer_cast<PairDatum>(b.base)->value;
                pending.emplace_back(x.first, y.first);
                pending.emplace_back(x.second, y.second);
            } else {
                return false;
            }
        }
        return true;
    }

    Datum primitive(const std::string& name,
                    std::function<Datum(const std::vector<Datum>&)> function)
    {
        return {new Evaluator::PrimitiveProcedure(name, std::move(function))};
    }

    Datum run(Evaluator::EvalResult result)
    {
        while (std::holds_alternative<Evaluator::TailCall>(result.result)) {
            auto call = std::get<Evaluator::TailCall>(std::move(result.result));
            if (call.procedure.getType() != Datum_Type::D_Primitive &&
                call.procedure.getType() != Datum_Type::D_Closure)
                throw Evaluator_Error("Attempted to call a non-procedure");
            const auto callable =
                std::static_pointer_cast<Evaluator::ProcedureDatum>(call.procedure.base);
            result = callable->apply(call.arguments, *call.environment);
        }
        return std::get<Datum>(std::move(result.result));
    }
}

namespace Evaluator {
    using namespace AST;
    EvalResult::EvalResult(Datum value) : result(std::move(value)) {}
    EvalResult::EvalResult(TailCall call) : result(std::move(call)) {}
    EvalResult EvalResult::tail_call(Datum procedure, std::vector<Datum> arguments,
                                     std::shared_ptr<Env> environment)
    {
        return TailCall{std::move(procedure), std::move(arguments),std::move(environment)};
    }
    ProcedureDatum::ProcedureDatum(Datum_Type type) : DatumBase(type) {}

    void ProcedureDatum::write(std::ostream& out) const
    {
        out << "#<procedure>";
    }

    PrimitiveProcedure::PrimitiveProcedure(
        std::string name, std::function<Datum(const std::vector<Datum>&)> function)
        : ProcedureDatum(Datum_Type::D_Primitive), name(std::move(name)),
          function(std::move(function)) {}

    EvalResult PrimitiveProcedure::apply(const std::vector<Datum>& arguments,
                                         Env&) const
    {
        return function(arguments);
    }
    ClosureProcedure::ClosureProcedure(
        std::vector<std::string> parameters, std::optional<std::string> rest_parameter,
        std::vector<ASTNode> body,
        std::shared_ptr<Env> captured_environment)
        : ProcedureDatum(Datum_Type::D_Closure), parameters(std::move(parameters)),
          rest_parameter(std::move(rest_parameter)), body(std::move(body)),
          captured_environment(std::move(captured_environment)) {}

    EvalResult ClosureProcedure::apply(const std::vector<Datum>& arguments,
                                       Env&) const
    {
        if ((!rest_parameter && arguments.size() != parameters.size()) ||
            (rest_parameter && arguments.size() < parameters.size()))
            throw Evaluator_Error("Procedure called with the wrong number of arguments");

        auto call_environment = std::make_shared<Env>(captured_environment);
        for (size_t i = 0; i < parameters.size(); ++i)
            call_environment->add(arguments[i]);
        if (rest_parameter) {
            std::vector<Datum> rest(arguments.begin() +
                static_cast<std::ptrdiff_t>(parameters.size()), arguments.end());
            call_environment->add(make_list(rest));
        }

        for (size_t i = 0; i + 1 < body.size(); ++i)
            (void)evaluate(*body[i], *call_environment);
        return body.back()->eval(*call_environment, true);
    }

    Datum evaluate(const ASTNodeBase& expression, Env& environment,
                   bool tail_position)
    {
        return run(expression.eval(environment, tail_position));
    }

    Datum apply(const Datum& procedure, const std::vector<Datum>& arguments,Env& env)
    {
        if (procedure.getType() != Datum_Type::D_Primitive &&
            procedure.getType() != Datum_Type::D_Closure)
            throw Evaluator_Error("Attempted to call a non-procedure");
        const auto callable = std::static_pointer_cast<ProcedureDatum>(procedure.base);
        return run(callable->apply(arguments, env));
    }

    std::shared_ptr<Frame::Env> make_global_environment(Frame::CompileEnv& compile_env)
    {
        auto environment = std::make_shared<Frame::Env>();
        auto define = [&compile_env, &environment](
                          const std::string& name,
                          std::function<Datum(const std::vector<Datum>&)> function) {
            if (compile_env.resolve(name).first == 0)
                throw Evaluator_Error("Duplicate primitive binding: " + name);
            const auto address = compile_env.add(name);
            environment->set(address.first, address.second,
                             primitive(name, std::move(function)));
        };

        define("+", [](const std::vector<Datum>& args) {
            Rational result{0, 1};
            for (const auto& arg : args) {
                const auto value = number_value(arg);
                result = {result.numerator * value.denominator +
                              value.numerator * result.denominator,
                          result.denominator * value.denominator};
            }
            return make_number(result);
        });
        define("*", [](const std::vector<Datum>& args) {
            Rational result{1, 1};
            for (const auto& arg : args) {
                const auto value = number_value(arg);
                result = {result.numerator * value.numerator,
                          result.denominator * value.denominator};
            }
            return make_number(result);
        });
        define("-", [](const std::vector<Datum>& args) {
            require_arity("-", args, 1, SIZE_MAX);
            auto result = number_value(args.front());
            if (args.size() == 1) result.numerator = -result.numerator;
            else for (size_t i = 1; i < args.size(); ++i) {
                const auto value = number_value(args[i]);
                result = {result.numerator * value.denominator -
                              value.numerator * result.denominator,
                          result.denominator * value.denominator};
            }
            return make_number(result);
        });
        define("/", [](const std::vector<Datum>& args) {
            require_arity("/", args, 1, SIZE_MAX);
            auto result = number_value(args.front());
            if (args.size() == 1)
                std::swap(result.numerator, result.denominator);
            else for (size_t i = 1; i < args.size(); ++i) {
                const auto value = number_value(args[i]);
                if (value.numerator == 0) throw Evaluator_Error("Division by zero");
                result = {result.numerator * value.denominator,
                          result.denominator * value.numerator};
            }
            return make_number(result);
        });

        const auto compare = [](const std::vector<Datum>& args,
                                const std::string& operation) {
            require_arity(operation, args, 2, SIZE_MAX);
            for (size_t i = 1; i < args.size(); ++i) {
                const auto left = number_value(args[i - 1]);
                const auto right = number_value(args[i]);
                const auto a = left.numerator * right.denominator;
                const auto b = right.numerator * left.denominator;
                const bool valid = operation == "=" ? a == b :
                    operation == "<" ? a < b :
                    operation == ">" ? a > b :
                    operation == "<=" ? a <= b : a >= b;
                if (!valid) return Datum(new BooleanDatum(false));
            }
            return Datum(new BooleanDatum(true));
        };
        define("=", [compare](const std::vector<Datum>& args) { return compare(args, "="); });
        define("<", [compare](const std::vector<Datum>& args) { return compare(args, "<"); });
        define(">", [compare](const std::vector<Datum>& args) { return compare(args, ">"); });
        define("<=", [compare](const std::vector<Datum>& args) { return compare(args, "<="); });
        define(">=", [compare](const std::vector<Datum>& args) { return compare(args, ">="); });

        define("cons", [](const std::vector<Datum>& args) {
            require_arity("cons", args, 2, 2);
            return Datum(new PairDatum({args[0], args[1]}));
        });
        define("car", [](const std::vector<Datum>& args) {
            require_arity("car", args, 1, 1);
            if (args[0].getType() != Datum_Type::D_Pair)
                throw Evaluator_Error("car expects a pair");
            return std::static_pointer_cast<PairDatum>(args[0].base)->value.first;
        });
        define("cdr", [](const std::vector<Datum>& args) {
            require_arity("cdr", args, 1, 1);
            if (args[0].getType() != Datum_Type::D_Pair)
                throw Evaluator_Error("cdr expects a pair");
            return std::static_pointer_cast<PairDatum>(args[0].base)->value.second;
        });
        define("list", [](const std::vector<Datum>& args) { return make_list(args); });

        define("pair?", [](const std::vector<Datum>& args) {
            require_arity("pair?", args, 1, 1);
            return Datum(new BooleanDatum(args[0].getType() == Datum_Type::D_Pair));
        });
        define("null?", [](const std::vector<Datum>& args) {
            require_arity("null?", args, 1, 1);
            return Datum(new BooleanDatum(args[0].getType() == Datum_Type::D_NIL));
        });
        define("list?", [](const std::vector<Datum>& args) {
            require_arity("list?", args, 1, 1);
            return Datum(new BooleanDatum(is_proper_list(args[0])));
        });
        define("not", [](const std::vector<Datum>& args) {
            require_arity("not", args, 1, 1);
            const bool false_value = args[0].getType() == Datum_Type::D_Boolean &&
                !std::static_pointer_cast<BooleanDatum>(args[0].base)->value;
            return Datum(new BooleanDatum(false_value));
        });
        define("boolean?", [](const std::vector<Datum>& args) {
            require_arity("boolean?", args, 1, 1);
            return Datum(new BooleanDatum(args[0].getType() == Datum_Type::D_Boolean));
        });
        define("number?", [](const std::vector<Datum>& args) {
            require_arity("number?", args, 1, 1);
            const auto type = args[0].getType();
            return Datum(new BooleanDatum(type == Datum_Type::D_Integer ||
                                          type == Datum_Type::D_Rational));
        });
        define("symbol?", [](const std::vector<Datum>& args) {
            require_arity("symbol?", args, 1, 1);
            return Datum(new BooleanDatum(args[0].getType() == Datum_Type::D_Symbol));
        });
        define("eq?", [](const std::vector<Datum>& args) {
            require_arity("eq?", args, 2, 2);
            return Datum(new BooleanDatum(eq(args[0], args[1])));
        });
        define("equal?", [](const std::vector<Datum>& args) {
            require_arity("equal?", args, 2, 2);
            return Datum(new BooleanDatum(equal(args[0], args[1])));
        });
        define("display", [](const std::vector<Datum>& args) {
            require_arity("display", args, 1, 1);
            if (args[0].getType() == Datum_Type::D_String)
                std::cout << std::static_pointer_cast<StringDatum>(args[0].base)->value;
            else args[0].base->write(std::cout);
            return Datum(new VoidDatum());
        });
        define("write", [](const std::vector<Datum>& args) {
            require_arity("write", args, 1, 1);
            args[0].base->write(std::cout);
            return Datum(new VoidDatum());
        });
        define("newline", [](const std::vector<Datum>& args) {
            require_arity("newline", args, 0, 0);
            std::cout << '\n';
            return Datum(new VoidDatum());
        });
        return environment;
    }
}
