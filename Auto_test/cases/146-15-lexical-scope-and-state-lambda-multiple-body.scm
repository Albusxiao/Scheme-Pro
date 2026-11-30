; GROUP: 15-lexical-scope-and-state
; NAME: lambda-multiple-body
; EXPECT: 8
((lambda (x) (set! x (+ x 1)) (set! x (* x 2)) x) 3)
