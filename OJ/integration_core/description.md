# Core Analyzer integration tests

Submit the complete project repository. ACMOJ clones it, runs CMake and Make,
then executes the root-level `code` program. Each input starts with
`INTEGRATION`; the remaining text is evaluated as a multi-expression Scheme
program from a fresh global environment. Expressions share definitions and
state. Print each non-void result in order, and print `ERROR` for a failed
expression while continuing with later expressions when possible.

This 30-point package uses Analyzer core forms only; it does not depend on
Expander, macros, or derived syntax. Every input contains 80–200 lines.
