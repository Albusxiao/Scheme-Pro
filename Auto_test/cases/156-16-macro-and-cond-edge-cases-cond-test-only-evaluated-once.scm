; GROUP: 16-macro-and-cond-edge-cases
; NAME: cond-test-only-evaluated-once
; EXPECT: 1
(begin (define n 0) (cond ((begin (set! n (+ n 1)) n))) n)
