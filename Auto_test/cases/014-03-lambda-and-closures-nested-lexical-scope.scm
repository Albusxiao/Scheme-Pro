; GROUP: 03-lambda-and-closures
; NAME: nested-lexical-scope
; EXPECT: 7
((lambda (x) ((lambda (y) (+ x y)) 4)) 3)
