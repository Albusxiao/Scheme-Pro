; GROUP: 11-combination-tests
; NAME: letrec-with-and
; EXPECT: #t
(letrec ((positive? (lambda (n) (and (> n 0) #t)))) (positive? 2))
