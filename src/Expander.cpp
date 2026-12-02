#include "Expander.h"

#include "Exception.h"
#include "Reader.h"

#include <algorithm>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace {
    using namespace Datum_Utility;
    using SchemeException::Expander_Error;

    struct DatumList {
        std::vector<Datum> elements;
        Datum tail;
    };
    /**
     * @brief Splits a list datum into its elements and tail.
     * @param list The list datum to split.
     * @return A DatumList containing the elements and tail of the list.
     */
    DatumList split_list(const Datum& list)
    {
        DatumList result{{}, Datum(NilAccessor::nil_datum())};
        Datum current = list;
        while (current.getType() == Datum_Type::D_Pair) {
            const auto pair = std::static_pointer_cast<PairDatum>(current.base);
            result.elements.push_back(pair->value.first);
            current = pair->value.second;
        }
        result.tail = current;
        return result;
    }

    Datum make_list(const std::vector<Datum>& elements,
                    Datum tail = Datum(NilAccessor::nil_datum()))
    {
        for (auto item = elements.rbegin(); item != elements.rend(); ++item)
            tail = Datum(new PairDatum({*item, tail}));
        return tail;
    }

    bool is_symbol(const Datum& value, const std::string& name)
    {
        return value.getType() == Datum_Type::D_Symbol &&
            std::static_pointer_cast<SymbolDatum>(value.base)->value == name;
    }

    std::string symbol_name(const Datum& value, const std::string& context)
    {
        if (value.getType() != Datum_Type::D_Symbol)
            throw Expander_Error(context + " expects an identifier");
        return std::static_pointer_cast<SymbolDatum>(value.base)->value;
    }

    Datum make_symbol(const std::string& name)
    {
        return {new SymbolDatum(name)};
    }

    Datum read_one(const std::string& source)
    {
        std::istringstream input(source);
        Reader::CharStream stream(input);
        return Reader::read_datum(stream);
    }

    bool datum_equal(const Datum& left, const Datum& right)
    {
        if (left.getType() != right.getType()) return false;
        switch (left.getType()) {
        case Datum_Type::D_Symbol:
            return std::static_pointer_cast<SymbolDatum>(left.base)->value ==
                   std::static_pointer_cast<SymbolDatum>(right.base)->value;
        case Datum_Type::D_Integer:
            return std::static_pointer_cast<IntegerDatum>(left.base)->value ==
                   std::static_pointer_cast<IntegerDatum>(right.base)->value;
        case Datum_Type::D_Boolean:
            return std::static_pointer_cast<BooleanDatum>(left.base)->value ==
                   std::static_pointer_cast<BooleanDatum>(right.base)->value;
        case Datum_Type::D_NIL:
            return true;
        default:
            return left.base == right.base;
        }
    }

    struct CapturedValue {
        std::vector<size_t> path;
        Datum value;
    };

    struct Capture {
        std::vector<CapturedValue> values;
        std::map<std::vector<size_t>, size_t> repetition_counts;
    };
    using Captures = std::unordered_map<std::string, Capture>;

    struct Rule {
        Datum pattern;
        Datum replacement;
    };

    struct SyntaxRules {
        std::string name;
        std::unordered_set<std::string> literals;
        std::vector<Rule> rules;
    };

    bool match_pattern(const Datum&, const Datum&, const SyntaxRules&, Captures&,
                       const std::vector<size_t>&);

    void initialize_repeated_variables(const Datum& pattern, const SyntaxRules& syntax,
                                       Captures& captures,
                                       const std::vector<size_t>& path,
                                       size_t repetitions)
    {
        if (pattern.getType() == Datum_Type::D_Symbol) {
            const auto& name = std::static_pointer_cast<SymbolDatum>(pattern.base)->value;
            if (name != "_" && name != "..." && name != syntax.name &&
                !syntax.literals.contains(name)) {
                captures[name].repetition_counts.insert_or_assign(path, repetitions);
            }
            return;
        }
        if (pattern.getType() != Datum_Type::D_Pair) return;
        const auto parts = split_list(pattern);
        for (const auto& item : parts.elements)
            initialize_repeated_variables(item, syntax, captures, path, repetitions);
        initialize_repeated_variables(parts.tail, syntax, captures, path, repetitions);
    }

    bool match_sequence_from(const DatumList& pattern, const DatumList& input,
                             const SyntaxRules& syntax, Captures& captures,
                                 const std::vector<size_t>& path,
                                 size_t pattern_index, size_t input_index)
    {
        if (pattern_index == pattern.elements.size()) {
            if (input_index != input.elements.size()) return false;
            if (pattern.tail.getType() != Datum_Type::D_NIL)
                return match_pattern(pattern.tail, input.tail, syntax, captures,
                                     path);
            return input.tail.getType() == Datum_Type::D_NIL;
        }

        const bool repeated = pattern_index + 1 < pattern.elements.size() &&
            is_symbol(pattern.elements[pattern_index + 1], "...");
        if (!repeated) {
            if (input_index >= input.elements.size() ||
                !match_pattern(pattern.elements[pattern_index],
                               input.elements[input_index], syntax, captures,
                               path))
                return false;
            return match_sequence_from(pattern, input, syntax, captures,
                                       path, pattern_index + 1, input_index + 1);
        }

        size_t minimum_suffix = 0;
        for (size_t suffix = pattern_index + 2;
             suffix < pattern.elements.size(); ++suffix) {
            if (suffix + 1 < pattern.elements.size() &&
                is_symbol(pattern.elements[suffix + 1], "...")) {
                ++suffix;
                continue;
            }
            ++minimum_suffix;
        }
        if (input.elements.size() < input_index + minimum_suffix) return false;
        const size_t maximum_repetitions =
            input.elements.size() - input_index - minimum_suffix;
        for (size_t count = maximum_repetitions + 1; count > 0; --count) {
            const size_t repetitions = count - 1;
            Captures trial = captures;
            initialize_repeated_variables(pattern.elements[pattern_index],
                                          syntax, trial, path, repetitions);
            bool matched = true;
            for (size_t offset = 0; offset < repetitions; ++offset) {
                auto repeated_path = path;
                repeated_path.push_back(offset);
                if (!match_pattern(pattern.elements[pattern_index],
                                   input.elements[input_index + offset], syntax,
                                   trial, repeated_path)) {
                    matched = false;
                    break;
                }
            }
            if (matched && match_sequence_from(
                    pattern, input, syntax, trial, path,
                    pattern_index + 2, input_index + repetitions)) {
                captures = std::move(trial);
                return true;
            }
        }
        return false;
    }

    bool match_sequence(const DatumList& pattern, const DatumList& input,
                       const SyntaxRules& syntax, Captures& captures,
                       const std::vector<size_t>& path)
    {
        return match_sequence_from(pattern, input, syntax, captures,
                                   path, 0, 0);
    }

    bool match_pattern(const Datum& pattern, const Datum& input,
                       const SyntaxRules& syntax, Captures& captures,
                       const std::vector<size_t>& path)
    {
        if (pattern.getType() == Datum_Type::D_Symbol) {
            const auto name = std::static_pointer_cast<SymbolDatum>(pattern.base)->value;
            if (name == "_") return true;
            if (name == "...") return false;
            if (syntax.literals.contains(name) || name == syntax.name)
                return is_symbol(input, name);

            auto& capture = captures[name];
            const auto found = std::find_if(
                capture.values.begin(), capture.values.end(),
                [&path](const CapturedValue& value) { return value.path == path; });
            if (found != capture.values.end())
                return datum_equal(found->value, input);
            capture.values.push_back({path, input});
            return true;
        }

        if (pattern.getType() != Datum_Type::D_Pair)
            return datum_equal(pattern, input);
        if (input.getType() != Datum_Type::D_Pair) return false;
        return match_sequence(split_list(pattern), split_list(input), syntax, captures,
                              path);
    }

    void collect_captured_variables(const Datum& value, const Captures& captures,
                                   std::unordered_set<std::string>& result)
    {
        if (value.getType() == Datum_Type::D_Symbol) {
            const auto& name = std::static_pointer_cast<SymbolDatum>(value.base)->value;
            if (captures.contains(name)) result.insert(name);
            return;
        }
        if (value.getType() != Datum_Type::D_Pair) return;
        const auto parts = split_list(value);
        for (const auto& item : parts.elements)
            collect_captured_variables(item, captures, result);
        collect_captured_variables(parts.tail, captures, result);
    }

    Datum substitute(const Datum&, const Captures&, const std::vector<size_t>&,
                     std::unordered_map<std::string, std::string>&, uint64_t,
                     std::unordered_map<std::string, std::string>&);

    size_t repetition_size(const Datum& template_item, const Captures& captures,
                           const std::vector<size_t>& path)
    {
        std::unordered_set<std::string> variables;
        collect_captured_variables(template_item, captures, variables);
        std::optional<size_t> count;
        for (const auto& name : variables) {
            const auto& capture = captures.at(name);
            std::optional<size_t> variable_count;
            const auto declared = capture.repetition_counts.find(path);
            if (declared != capture.repetition_counts.end()) {
                variable_count = declared->second;
            } else {
                std::set<size_t> indices;
                for (const auto& value : capture.values) {
                    if (value.path.size() > path.size() &&
                        std::equal(path.begin(), path.end(), value.path.begin()))
                        indices.insert(value.path[path.size()]);
                }
                if (!indices.empty()) variable_count = *indices.rbegin() + 1;
            }
            if (!variable_count) continue;
            if (count && *count != *variable_count)
                throw Expander_Error("Inconsistent lengths in syntax-rules template ellipsis");
            count = *variable_count;
        }
        if (!count)
            throw Expander_Error("Template ellipsis has no repeated pattern variable");
        return *count;
    }

    Datum substitute(const Datum& value, const Captures& captures,
                     const std::vector<size_t>& path,
                     std::unordered_map<std::string, std::string>& introduced,
                     uint64_t scope,
                     std::unordered_map<std::string, std::string>& aliases)
    {
        if (value.getType() == Datum_Type::D_Symbol) {
            const auto& name = std::static_pointer_cast<SymbolDatum>(value.base)->value;
            const auto found = captures.find(name);
            if (found != captures.end()) {
                const CapturedValue* selected = nullptr;
                for (const auto& candidate : found->second.values) {
                    if (candidate.path.size() <= path.size() &&
                        std::equal(candidate.path.begin(), candidate.path.end(),
                                   path.begin()) &&
                        (!selected || candidate.path.size() > selected->path.size()))
                        selected = &candidate;
                }
                if (!selected)
                    throw Expander_Error("Repeated pattern variable used outside ellipsis: " + name);
                return selected->value;
            }

            static const std::unordered_set<std::string> core_syntax = {
                "quote", "if", "lambda", "begin", "define", "set!", "define-syntax",
                "syntax-rules", "else", "=>"
            };
            if (core_syntax.contains(name)) return value;
            const auto known = introduced.find(name);
            if (known != introduced.end()) return make_symbol(known->second);
            const std::string unique = "\x01macro" + std::to_string(scope) + ":" + name;
            introduced.emplace(name, unique);
            aliases.insert_or_assign(unique, name);
            return make_symbol(unique);
        }
        if (value.getType() != Datum_Type::D_Pair) return value;

        const auto parts = split_list(value);
        std::vector<Datum> expanded;
        for (size_t i = 0; i < parts.elements.size(); ++i) {
            if (i + 1 < parts.elements.size() &&
                is_symbol(parts.elements[i + 1], "...")) {
                const size_t count = repetition_size(parts.elements[i], captures, path);
                for (size_t index = 0; index < count; ++index)
                {
                    auto repeated_path = path;
                    repeated_path.push_back(index);
                    expanded.push_back(substitute(parts.elements[i], captures,
                                                  repeated_path, introduced, scope, aliases));
                }
                ++i;
            } else {
                expanded.push_back(substitute(parts.elements[i], captures, path,
                                              introduced, scope, aliases));
            }
        }
        const Datum tail = parts.tail.getType() == Datum_Type::D_NIL
            ? parts.tail
            : substitute(parts.tail, captures, path, introduced, scope, aliases);
        return make_list(expanded, tail);
    }

    void parse_syntax_rules(const Datum& name_datum, const Datum& specification,
                            std::unordered_map<std::string, SyntaxRules>& macros)
    {
        SyntaxRules syntax;
        syntax.name = symbol_name(name_datum, "define-syntax");
        const auto parts = split_list(specification);
        if (parts.tail.getType() != Datum_Type::D_NIL || parts.elements.size() < 3 ||
            !is_symbol(parts.elements[0], "syntax-rules"))
            throw Expander_Error("define-syntax requires a syntax-rules specification");

        const auto literal_list = split_list(parts.elements[1]);
        if (literal_list.tail.getType() != Datum_Type::D_NIL)
            throw Expander_Error("syntax-rules literals must be a proper list");
        for (const auto& literal : literal_list.elements)
            syntax.literals.insert(symbol_name(literal, "syntax-rules"));
        syntax.literals.insert(syntax.name);

        for (size_t i = 2; i < parts.elements.size(); ++i) {
            const auto clause = split_list(parts.elements[i]);
            if (clause.tail.getType() != Datum_Type::D_NIL || clause.elements.size() != 2)
                throw Expander_Error("Each syntax-rules clause must contain a pattern and template");
            syntax.rules.push_back({clause.elements[0], clause.elements[1]});
        }
        macros.insert_or_assign(syntax.name, std::move(syntax));
    }
}

namespace Expander {
    struct Expander::Impl {
        std::unordered_map<std::string, SyntaxRules> macros;
        std::unordered_map<std::string, std::string> aliases;
        bool definitions_open = true;
        uint64_t next_scope = 1;
        size_t expansion_depth = 0;

        Impl()
        {
            add_builtin("(define-syntax cond (syntax-rules (else =>) "
                        "((cond) (if #f #f)) "
                        "((cond (else e1 e2 ...)) (begin e1 e2 ...)) "
                        "((cond (test => proc) clause ...) "
                        "(let ((tmp test)) (if tmp (proc tmp) (cond clause ...)))) "
                        "((cond (test) clause ...) "
                        "(let ((tmp test)) (if tmp tmp (cond clause ...)))) "
                        "((cond (test e1 e2 ...) clause ...) "
                        "(if test (begin e1 e2 ...) (cond clause ...)))))");
            add_builtin("(define-syntax let (syntax-rules () "
                        "((let ((name value) ...) body ...) "
                        "((lambda (name ...) body ...) value ...))))");
            add_builtin("(define-syntax letrec (syntax-rules () "
                        "((letrec ((name value) ...) body ...) "
                        "(let ((name #f) ...) (set! name value) ... body ...))))");
            add_builtin("(define-syntax and (syntax-rules () "
                        "((and) #t) "
                        "((and test) test) "
                        "((and test rest ...) (if test (and rest ...) #f))))");
            add_builtin("(define-syntax or (syntax-rules () "
                        "((or) #f) "
                        "((or test) test) "
                        "((or test rest ...) "
                        "(let ((tmp test)) (if tmp tmp (or rest ...))))))");
        }

        void add_builtin(const std::string& source)
        {
            const auto definition = split_list(read_one(source));
            if (definition.elements.size() != 3)
                throw Expander_Error("Invalid built-in syntax rule");
            parse_syntax_rules(definition.elements[1], definition.elements[2], macros);
        }

        std::string canonical_name(const std::string& name) const
        {
            const auto found = aliases.find(name);
            return found == aliases.end() ? name : found->second;
        }

        Datum expand(const Datum& form)
        {
            if (form.getType() != Datum_Type::D_Pair) return form;
            const auto list = split_list(form);
            if (list.elements.empty()) return form;
            const std::string macro_name = list.elements[0].getType() == Datum_Type::D_Symbol
                ? canonical_name(std::static_pointer_cast<SymbolDatum>(list.elements[0].base)->value)
                : std::string{};
            const auto macro = macros.find(macro_name);
            if (macro != macros.end()) {
                if (++expansion_depth > 1000) {
                    --expansion_depth;
                    throw Expander_Error("Macro expansion exceeded the recursion limit");
                }
                for (const auto& rule : macro->second.rules) {
                    Captures captures;
                    auto normalized = list;
                    normalized.elements[0] = make_symbol(macro_name);
                    if (!match_pattern(rule.pattern, make_list(normalized.elements,
                                                               normalized.tail),
                                       macro->second, captures, {}))
                        continue;
                    std::unordered_map<std::string, std::string> introduced;
                    const Datum transformed = substitute(
                        rule.replacement, captures, {}, introduced,
                        next_scope++, aliases);
                    Datum result = expand(transformed);
                    --expansion_depth;
                    return result;
                }
                --expansion_depth;
                std::ostringstream printed;
                form.base->write(printed);
                throw Expander_Error("No syntax-rules pattern matched " + macro_name +
                                     ": " + printed.str());
            }

            if (is_symbol(list.elements[0], "quote")) return form;
            std::vector<Datum> expanded;
            expanded.reserve(list.elements.size());
            for (const auto& element : list.elements)
                expanded.push_back(expand(element));
            const Datum tail = list.tail.getType() == Datum_Type::D_NIL
                ? list.tail : expand(list.tail);
            return make_list(expanded, tail);
        }

        std::optional<Datum> expand_top_level(const Datum& form)
        {
            const auto list = form.getType() == Datum_Type::D_Pair
                ? split_list(form) : DatumList{{}, Datum(NilAccessor::nil_datum())};
            const bool define_syntax = !list.elements.empty() &&
                is_symbol(list.elements.front(), "define-syntax");
            if (define_syntax) {
                if (!definitions_open)
                    throw Expander_Error("define-syntax is only allowed in the definition section");
                if (list.tail.getType() != Datum_Type::D_NIL || list.elements.size() != 3)
                    throw Expander_Error("define-syntax expects a name and a syntax-rules form");
                parse_syntax_rules(list.elements[1], list.elements[2], macros);
                return std::nullopt;
            }

            const bool definition = !list.elements.empty() &&
                is_symbol(list.elements.front(), "define");
            if (!definition) definitions_open = false;
            return expand(form);
        }
    };

    Expander::Expander() : impl_(std::make_unique<Impl>()) {}
    Expander::~Expander() = default;
    Expander::Expander(Expander&&) noexcept = default;
    Expander& Expander::operator=(Expander&&) noexcept = default;

    std::optional<Datum> Expander::expand_top_level(
        const Datum& form)
    {
        return impl_->expand_top_level(form);
    }

    void Expander::register_aliases(Frame::CompileEnv& environment) const
    {
        for (const auto& [introduced, original] : impl_->aliases)
            environment.add_alias(introduced, original);
    }
}
