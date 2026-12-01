# Extended interpreter integration tests

Submit the complete project repository. ACMOJ clones it, runs CMake and Make,
then executes the root-level `code` program. Each input starts with
`INTEGRATION`; the remaining text is evaluated as a multi-expression Scheme
program from a fresh global environment. Expressions share definitions and
state. Print each non-void result in order, and print `ERROR` for a failed
expression while continuing with later expressions when possible.

This 110-point package contains the original 90 extended integration cases,
followed by 20 long algorithm challenges translated from C++-style procedures
to Scheme. Each challenge embeds a test corpus as Scheme data and prints the
results as a Scheme list; it does not depend on runtime stdin input. The cases
cover sorting, matrix operations, tree/list algorithms, arithmetic evaluators,
and other recursive procedures. Every input contains 80–200 lines.
