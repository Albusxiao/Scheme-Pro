; GROUP: 11-combination-tests
; NAME: macro-comparison-cond
; EXPECT: 7
(define-syntax positive (syntax-rules () ((positive x) (> x 0))))
(cond ((positive 3) 7) (else 8))
