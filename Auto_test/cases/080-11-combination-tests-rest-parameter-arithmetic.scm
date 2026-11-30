; GROUP: 11-combination-tests
; NAME: rest-parameter-arithmetic
; EXPECT: 17
((lambda (x . rest) (+ x (car rest))) 10 7 3)
