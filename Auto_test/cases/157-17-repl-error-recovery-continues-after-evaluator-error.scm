; GROUP: 17-repl-error-recovery
; NAME: continues-after-evaluator-error
; EXPECT-ERROR: Type_Error
; EXPECT-OUTPUT: 5
(car 1)
(+ 2 3)
