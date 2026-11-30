; GROUP: 02-core-forms-and-sequences
; NAME: function-definition-shorthand
; EXPECT: 5
(begin (define (f x) (+ x 1)) (f 4))
