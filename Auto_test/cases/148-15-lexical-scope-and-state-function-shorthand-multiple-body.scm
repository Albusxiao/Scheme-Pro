; GROUP: 15-lexical-scope-and-state
; NAME: function-shorthand-multiple-body
; EXPECT: 10
(begin (define (f x) (+ x 1) (* x 2)) (f 5))
