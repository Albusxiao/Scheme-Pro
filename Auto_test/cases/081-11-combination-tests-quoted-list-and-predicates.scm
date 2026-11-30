; GROUP: 11-combination-tests
; NAME: quoted-list-and-predicates
; EXPECT: #t
(and (pair? '(a b)) (list? '(a b)))
