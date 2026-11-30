; GROUP: 11-combination-tests
; NAME: macro-and-short-circuit
; EXPECT: #f
(define-syntax guard (syntax-rules () ((guard x e) (and x e))))
(guard #f (/ 1 0))
