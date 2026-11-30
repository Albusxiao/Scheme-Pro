; GROUP: 11-combination-tests
; NAME: letrec-mutual-branch
; EXPECT: 5
(letrec ((f (lambda (n) (if (= n 0) 0 (+ 1 (f (- n 1))))))) (f 5))
