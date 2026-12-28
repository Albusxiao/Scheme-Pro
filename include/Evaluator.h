#ifndef SCHEME_PRO_EVALUATOR_H
#define SCHEME_PRO_EVALUATOR_H

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "Datum.h"
#include "Frame.h"

namespace AST {
  class ASTNode;
  class ASTNodeBase;
}  // namespace AST

namespace Evaluator {
  struct TailCall {
    Datum_Utility::Datum procedure;
    std::vector<Datum_Utility::Datum> arguments;
    std::shared_ptr<Frame::Env> environment;
  };

  class EvalResult {
   public:
    std::variant<Datum_Utility::Datum, TailCall> result;

    EvalResult(Datum_Utility::Datum);
    EvalResult(TailCall);
    static EvalResult tail_call(Datum_Utility::Datum,
                                std::vector<Datum_Utility::Datum>,
                                std::shared_ptr<Frame::Env>);
  };

  class ProcedureDatum : public Datum_Utility::DatumBase {
   public:
    explicit ProcedureDatum(Datum_Utility::Datum_Type);
    void write(std::ostream&) const override;
    virtual EvalResult apply(const std::vector<Datum_Utility::Datum>&,
                             Frame::Env&) const = 0;
  };

  class PrimitiveProcedure : public ProcedureDatum {
    std::string name;
    std::function<Datum_Utility::Datum(
        const std::vector<Datum_Utility::Datum>&)>
        function;

   public:
    PrimitiveProcedure(std::string,
                       std::function<Datum_Utility::Datum(
                           const std::vector<Datum_Utility::Datum>&)>);
    EvalResult apply(const std::vector<Datum_Utility::Datum>&,
                     Frame::Env&) const override;
  };

  class ClosureProcedure : public ProcedureDatum {
    std::vector<std::string> parameters;
    std::optional<std::string> rest_parameter;
    std::vector<AST::ASTNode> body;
    std::shared_ptr<Frame::Env> captured_environment;

   public:
    ClosureProcedure(std::vector<std::string>, std::optional<std::string>,
                     std::vector<AST::ASTNode>, std::shared_ptr<Frame::Env>);
    EvalResult apply(const std::vector<Datum_Utility::Datum>&,
                     Frame::Env&) const override;
  };
  Datum_Utility::Datum evaluate(const AST::ASTNodeBase&, Frame::Env&,
                                bool tail_position = false);
  Datum_Utility::Datum apply(const Datum_Utility::Datum&,
                             const std::vector<Datum_Utility::Datum>&,
                             Frame::Env&);
  std::shared_ptr<Frame::Env> make_global_environment(Frame::CompileEnv&);
}  // namespace Evaluator

#endif
