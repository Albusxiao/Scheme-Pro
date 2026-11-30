; GROUP: 11-combination-tests
; NAME: closure-returned-through-and
; EXPECT: 12
((and #t (lambda (x) (* x 3))) 4)
