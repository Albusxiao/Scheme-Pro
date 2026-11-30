; GROUP: 15-lexical-scope-and-state
; NAME: let-shadow-does-not-mutate-parent
; EXPECT: 5
(begin (define x 5) (let ((x 9)) x) x)
