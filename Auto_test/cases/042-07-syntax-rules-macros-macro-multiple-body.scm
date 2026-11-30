; GROUP: 07-syntax-rules-macros
; NAME: macro-multiple-body
; EXPECT: 6
(define-syntax when (syntax-rules () ((when t body ...) (if t (begin body ...) #f))))
(when #t 1 2 6)
