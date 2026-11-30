; GROUP: 11-combination-tests
; NAME: and-list-predicate-with-letrec
; EXPECT: #t
(letrec ((valid? (lambda (xs) (and (pair? xs) (list? xs))))) (valid? '(a b)))
