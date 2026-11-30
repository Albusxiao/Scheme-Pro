; GROUP: 07-syntax-rules-macros
; NAME: ellipsis-template
; EXPECT: (1 2 3)
(define-syntax make-list (syntax-rules () ((make-list x ...) (list x ...))))
(make-list 1 2 3)
