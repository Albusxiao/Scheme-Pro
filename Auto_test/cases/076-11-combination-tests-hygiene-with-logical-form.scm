; GROUP: 11-combination-tests
; NAME: hygiene-with-logical-form
; EXPECT: 8
(define-syntax safe-and (syntax-rules () ((safe-and e ...) (let ((tmp 42)) (and e ...)))))
(let ((tmp 8)) (safe-and #t tmp))
