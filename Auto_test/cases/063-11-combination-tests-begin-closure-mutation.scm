; GROUP: 11-combination-tests
; NAME: begin-closure-mutation
; EXPECT: 5
(begin (define make-counter (lambda (n) (lambda () (begin (set! n (+ n 2)) n)))) (define counter (make-counter 1)) (counter) (counter))
