; GROUP: 11-combination-tests
; NAME: or-skips-mutation
; EXPECT: 0
(begin (define n 0) (or #t (set! n 1)) n)
