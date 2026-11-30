; GROUP: 07-syntax-rules-macros
; NAME: nested-ellipsis
; EXPECT: ((1 2) (3 4))
(define-syntax rows (syntax-rules () ((rows ((x ...) ...)) (list (list x ...) ...))))
(rows ((1 2) (3 4)))
