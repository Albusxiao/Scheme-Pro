; GROUP: 11-combination-tests
; NAME: recursive-even-factorial
; EXPECT: 720
(letrec ((f (lambda (n) (if (= n 0) 1 (* n (f (- n 1))))))) (f 6))
