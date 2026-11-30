; GROUP: 15-lexical-scope-and-state
; NAME: rest-empty-list
; EXPECT: #t
((lambda (x . rest) (null? rest)) 1)
