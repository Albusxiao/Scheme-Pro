#ifndef SCHEME_PRO_EVALUATOR_H
#define SCHEME_PRO_EVALUATOR_H

#include "Datum.h"
#include "Frame.h"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace AST {
    class ASTNodeBase;
}

namespace Evaluator {
    using namespace Datum_Utility;

    class ProcedureDatum : public DatumBase {
    public:
        explicit ProcedureDatum(Datum_Type);
        void write(std::ostream&) const override;
        virtual Datum apply(const std::vector<Datum>&, Frame::Env&) const = 0;
    };

    class PrimitiveProcedure : public ProcedureDatum {
        std::string name;
        std::function<Datum(const std::vector<Datum>&)> function;
    public:
        PrimitiveProcedure(std::string, std::function<Datum(const std::vector<Datum>&)>);
        Datum apply(const std::vector<Datum>&, Frame::Env&) const override;
    };

    class ClosureProcedure : public ProcedureDatum {
        std::vector<std::string> parameters;
        std::optional<std::string> rest_parameter;
        std::vector<std::shared_ptr<AST::ASTNodeBase>> body;
        std::shared_ptr<Frame::Env> captured_environment;
    public:
        ClosureProcedure(std::vector<std::string>, std::optional<std::string>,
                         std::vector<std::shared_ptr<AST::ASTNodeBase>>,
                         std::shared_ptr<Frame::Env>);
        Datum apply(const std::vector<Datum>&, Frame::Env&) const override;
    };

    Datum apply(const Datum&, const std::vector<Datum>&, Frame::Env&);
    std::shared_ptr<Frame::Env> make_global_environment(Frame::CompileEnv&);
}

#endif
