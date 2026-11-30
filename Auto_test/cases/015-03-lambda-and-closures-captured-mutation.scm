; GROUP: 03-lambda-and-closures
; NAME: captured-mutation
; EXPECT: 2
(begin (define make (lambda (x) (lambda () (begin (set! x (+ x 1)) x)))) (define c (make 0)) (c) (c))
