#include "Analyzer.h"
#include "Evaluator.h"
#include "Expander.h"
#include "Reader.h"

#include <cstdio>
#include <iostream>
#include <optional>
#include <string>

#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

int main()
{
    Frame::CompileEnv compile_environment;
    auto runtime_environment = Evaluator::make_global_environment(compile_environment);
    Expander::Expander expander;
    Reader::CharStream input(std::cin);

    const bool interactive =
#ifdef _WIN32
        _isatty(_fileno(stdin)) != 0;
#else
        isatty(fileno(stdin)) != 0;
#endif

    while (true) {
        if (interactive) std::cout << "scheme> " << std::flush;
        if (input.peek() == -1) break;
        if (!interactive) std::cout << "scheme> " << std::flush;

        std::optional<Datum_Utility::Datum> source;
        try {
            source = Reader::read_datum(input);
        } catch (const std::exception& error) {
            if (input.peek() == -1 &&
                std::string(error.what()) == "unexpected end of input")
                break;
            std::cerr << "Reader error: " << error.what() << '\n';
            while (input.peek() != -1 && input.get() != '\n') {}
            continue;
        }

        try {
            auto expanded = expander.expand_top_level(*source);
            if (!expanded) continue;

            expander.register_aliases(compile_environment);
            const auto expression = Analyzer::analyze(*expanded, compile_environment);
            const auto result = Evaluator::evaluate(*expression.get(), *runtime_environment, true);
            if (result.getType() != Datum_Utility::Datum_Type::D_Void) {
                result.base->write(std::cout);
                std::cout << '\n';
            }
        } catch (const std::exception& error) {
            std::cerr << "Error: " << error.what() << '\n';
        }
    }
    return 0;
}
