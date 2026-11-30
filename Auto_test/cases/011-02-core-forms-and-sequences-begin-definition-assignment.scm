; GROUP: 02-core-forms-and-sequences
; NAME: begin-definition-assignment
; EXPECT: 5
(begin (define x 4) (set! x 5) x)
