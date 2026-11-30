; GROUP: 11-combination-tests
; NAME: lambda-body-sequence-and
; EXPECT: 7
((lambda (x) (begin (set! x (+ x 1)) (and x (+ x 2)))) 4)
