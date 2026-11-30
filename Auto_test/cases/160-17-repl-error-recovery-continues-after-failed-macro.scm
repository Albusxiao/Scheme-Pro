; GROUP: 17-repl-error-recovery
; NAME: continues-after-failed-macro
; EXPECT-ERROR: Expander error
; EXPECT-OUTPUT: 8
(define-syntax one (syntax-rules () ((one) 1)))
(one bad)
8
