# Proper tail-call optimization tests

Submit the complete project repository. ACMOJ builds it and runs the root-level
`code` executable. Each input starts with `INTEGRATION`; the remaining text is
evaluated in a fresh environment. Print each non-void result in order.

All 20 points execute at least 120,000 Scheme calls in tail position. They
exercise self recursion, mutual recursion, `if`, `begin`, `let`, `cond`,
`and`/`or`, computed callees, closure calls, mutation, and macro-expanded tail
positions. The depth is deliberately far beyond what ordinary recursive C++
evaluation can safely execute: an implementation that evaluates these calls
by nesting native evaluator calls will exhaust its stack. Expected results are
small and bounded; the tests do not require large integer arithmetic or runtime
stdin input. Each point has a 1-second time limit and a 32 MiB memory limit.
