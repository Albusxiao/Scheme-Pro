; GROUP: 11-combination-tests
; NAME: and-side-effect-order
; EXPECT: 2
(begin (define n 0) (and (begin (set! n 1) #t) (begin (set! n (+ n 1)) n)) n)
