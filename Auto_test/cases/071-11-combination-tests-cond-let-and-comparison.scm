; GROUP: 11-combination-tests
; NAME: cond-let-and-comparison
; EXPECT: 10
(let ((x 4)) (cond ((< x 3) 0) ((= x 4) (+ x 6)) (else 1)))
