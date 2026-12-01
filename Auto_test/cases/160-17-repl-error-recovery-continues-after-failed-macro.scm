; GROUP: 17-repl-error-recovery
; NAME: continues-after-failed-macro
; EXPECT-ERROR: No syntax-rules pattern matched one:
; EXPECT-OUTPUT: 8
(define-syntax one (syntax-rules () ((one) 1)))
(one bad)
8
