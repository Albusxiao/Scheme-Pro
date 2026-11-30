; GROUP: 11-combination-tests
; NAME: macro-let-and
; EXPECT: 9
(define-syntax unless (syntax-rules () ((unless t e) (if t #f e))))
(let ((x 8)) (unless #f (+ x 1)))
