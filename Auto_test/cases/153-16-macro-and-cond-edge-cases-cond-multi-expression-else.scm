; GROUP: 16-macro-and-cond-edge-cases
; NAME: cond-multi-expression-else
; EXPECT: 5
(cond (#f 1) (else 4 5))
