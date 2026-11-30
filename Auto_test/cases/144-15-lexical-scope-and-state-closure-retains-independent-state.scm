; GROUP: 15-lexical-scope-and-state
; NAME: closure-retains-independent-state
; EXPECT: 14
(begin (define make (lambda (x) (lambda () (begin (set! x (+ x 1)) x)))) (define a (make 0)) (define b (make 10)) (a) (b) (+ (a) (b)))
