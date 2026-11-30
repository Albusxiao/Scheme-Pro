; GROUP: 11-combination-tests
; NAME: single-evaluation-cond-test
; EXPECT: 1
(begin (define n 0) (cond ((begin (set! n (+ n 1)) n) n)) n)
