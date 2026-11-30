; GROUP: 11-combination-tests
; NAME: macro-template-multiple-repetitions
; EXPECT: ((1 . 2) (3 . 4))
(define-syntax pair-up (syntax-rules () ((pair-up (a b) ...) (list (cons a b) ...))))
(pair-up (1 2) (3 4))
