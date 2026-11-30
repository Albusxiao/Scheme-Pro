; GROUP: 08-derived-syntax
; NAME: letrec-factorial
; EXPECT: 120
(letrec ((fact (lambda (n) (if (= n 0) 1 (* n (fact (- n 1))))))) (fact 5))
