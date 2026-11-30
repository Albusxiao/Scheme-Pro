; GROUP: 07-syntax-rules-macros
; NAME: definition-site-reference
; EXPECT: 3
(define-syntax add-one (syntax-rules () ((add-one x) (+ x 1))))
(let ((+ (lambda (a b) 99))) (add-one 2))
