; GROUP: 15-lexical-scope-and-state
; NAME: parallel-let-initializers
; EXPECT: 10
(let ((x 10)) (let ((x 1) (y x)) y))
