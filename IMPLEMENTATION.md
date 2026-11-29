# Scheme-Pro implementation notes

## Pipeline

The interpreter processes each datum in four stages: `Reader` builds a `Datum` tree,
`Expander` rewrites derived syntax, `Analyzer` creates AST nodes with lexical
addresses, and `Evaluator` runs the AST against a persistent environment. `main.cpp`
connects those stages in a read-eval-print loop. Definitions and macro declarations
remain available to later input forms in the same session.

`CompileEnv` assigns each identifier a frame depth and slot index. Runtime `Env`
frames use the same layout, and closures retain their defining environment. The
analyzer handles literals, variables, `quote`, `if`, `begin`, `define`, `set!`,
`lambda`, and procedure applications. Lambdas accept proper, dotted, and rest-only
parameter lists; top-level procedure-definition shorthand is also supported.

`Expander` accepts top-level `define-syntax` declarations during the leading
definition section. Definitions use `syntax-rules` literal lists, pattern/template
variables, and nested ellipses. Template-introduced identifiers get per-expansion names;
free introduced references resolve through the macro's global definition
environment, preventing capture by use-site locals. Literal identifiers currently
match by spelling rather than lexical binding identity. The derived `cond`, `let`, and
`letrec` forms are installed as syntax rules. `Evaluator` implements lexical
closures, mutation, conditionals, sequence evaluation, exact integer/rational
arithmetic, list primitives, predicates, and basic output procedures.

## Tests and running

Build and run all checks from the repository root:

```sh
cmake -S . -B cmake-build-debug
cmake --build cmake-build-debug
ctest --test-dir cmake-build-debug --output-on-failure
```

The separate `reader`, `analyzer`, `expander`, and `evaluator` test targets cover
datum parsing, AST shape and invalid forms, macro rules/hygiene/derived syntax,
and runtime behavior. Run `cmake-build-debug/SCHEME_INT` for the interactive
interpreter.

## Source changes

- `CMakeLists.txt`: compiles `Datum.cpp`, registers all four test executables with
  CTest, and keeps the interpreter executable linked to the shared library.
- `Datum.h` / `Datum.cpp`: standardizes datum type names, adds shared-pointer
  construction and type inspection, implements readable primitive/pair/void
  values, and makes the empty-list datum a shared singleton.
- `Exception.h` / `Exception.cpp`: adds analyzer diagnostics plus evaluator and
  expander error types.
- `Frame.h` / `Frame.cpp`: completes compile-time lexical-address resolution and
  adds shared runtime frames with indexed lookup and assignment. Macro-introduced
  aliases resolve to their definition-site global bindings.
- `Reader.cpp` / `test_reader.cpp`: recognizes `...` as a syntax-rules token and
  reuses the singleton empty list; reader tests also verify ellipsis parsing.
- `Analyzer.h` / `Analyzer.cpp`: replaces the partial analyzer with polymorphic,
  evaluable AST nodes, lexical-scope handling, validation for core forms, and
  procedure-call/lambda analysis.
- `Expander.h` / `Expander.cpp`: implements leading top-level `define-syntax`,
  nested `syntax-rules` matching/substitution, fresh introduced identifiers, and the
  `cond`, `let`, and `letrec` rules.
- `Evaluator.h` / `Evaluator.cpp`: adds primitive and closure procedures, lexical
  calls, captured environments, core numeric/list/output primitives, and the
  initial global environment.
- `main.cpp`: adds the persistent interactive read-expand-analyze-evaluate loop.
- `test/test_analyzer.cpp`, `test/test_Expander.cpp`, and
  `test/test_evaluator.cpp`: add focused tests for the three new interpreter
  layers; the existing Reader tests include the syntax-rules token case.
