; GROUP: 17-repl-error-recovery
; NAME: continues-after-analyzer-error
; EXPECT-ERROR: if expects two or three operands
; EXPECT-OUTPUT: 6
(if #t 1 2 3)
6
