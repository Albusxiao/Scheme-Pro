; GROUP: 11-combination-tests
; NAME: set-inside-and
; EXPECT: 5
(begin (define x 0) (and (begin (set! x 4) #t) (begin (set! x (+ x 1)) x)))
