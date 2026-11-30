; GROUP: 11-combination-tests
; NAME: macro-or-short-circuit
; EXPECT: 5
(define-syntax choose (syntax-rules () ((choose x y) (or x y))))
(choose 5 (/ 1 0))
