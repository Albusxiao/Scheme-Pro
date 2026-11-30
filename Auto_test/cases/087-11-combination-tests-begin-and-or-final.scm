; GROUP: 11-combination-tests
; NAME: begin-and-or-final
; EXPECT: 8
(begin (define x 3) (and (> x 0) (or #f (+ x 5))))
