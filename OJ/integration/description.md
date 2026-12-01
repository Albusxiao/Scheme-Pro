# Full interpreter acceptance tests

Submit the complete project repository. ACMOJ clones it, runs CMake and Make,
then executes the root-level `code` program. Each input starts with
`INTEGRATION`; the remaining text is evaluated as a multi-expression Scheme
program from a fresh global environment. Expressions share definitions and
state. Print each non-void result in order, and print `ERROR` for a failed
expression while continuing with later expressions when possible.

This task exercises the complete Reader → Expander → Analyzer → Evaluator
pipeline, including syntax-rules, ellipses, hygiene, `let`, `letrec`, `cond`,
combined programs, and error recovery. Expander is not assessed as a separate
task.
