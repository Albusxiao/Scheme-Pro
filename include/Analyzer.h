#ifndef SCHEME_PRO_ANALYZER_H
#define SCHEME_PRO_ANALYZER_H
namespace analyzer
{
    class AstBase
    {
        virtual Datum eval
        virtual ~AstBase() = default;
    };
}
#endif