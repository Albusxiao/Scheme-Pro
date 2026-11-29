#ifndef SCHEME_PRO_ANALYZER_H
#define SCHEME_PRO_ANALYZER_H
#include "Datum.h"
#include "Frame.h"
namespace Analyzer
{
    using namespace Datum_Utility;
    using namespace Frame;
    class ASTNode
    {
        virtual Datum eval(CompileEnv&) override;
        virtual ~ASTNode() = default;
    };
    class LiteralNode: public ASTNode
    {
        Datum value;
    public:
        LiteralNode(Datum);
        Datum eval(CompileEnv& ) override;
    };
    class VariableNode: public ASTNode
    {
        std::string name;
    public:
        VariableNode(std::string);
        Datum eval(CompileEnv&) override;
    };
    class IfNode:public ASTNode
    {
        std::unique_ptr<ASTNode> condition;
        std::unique_ptr<ASTNode> thenBranch;
        std::unique_ptr<ASTNode> elseBranch;
    public:
        IfNode(std::unique_ptr<ASTNode>, std::unique_ptr<ASTNode>, std::unique_ptr<ASTNode>);
        Datum eval(CompileEnv&) override;
    };
    class DefNode:public ASTNode
    {
        std::string name;
        std::unique_ptr<ASTNode> value;
    public:
        DefNode(std::string, std::unique_ptr<ASTNode>);
        Datum eval(CompileEnv&) override;
    };
    class QuoteNode:public ASTNode
    {
        Datum value;
    public:
        QuoteNode(Datum);
        Datum eval(CompileEnv&) override;
    };
    class SetNode:public ASTNode
    {
        std::string name;
        std::unique_ptr<ASTNode> value;
    public:
        SetNode(std::string, std::unique_ptr<ASTNode>);
        Datum eval(CompileEnv&) override;
    };

}
#endif