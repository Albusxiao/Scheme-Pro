; GROUP: 11-combination-tests
; NAME: cond-arrow-procedure
; EXPECT: 9
(cond ((+ 2 3) => (lambda (x) (+ x 4))) (else 0))
