; GROUP: 07-syntax-rules-macros
; NAME: simple-macro
; EXPECT: 5
(define-syntax inc (syntax-rules () ((inc x) (+ x 1))))
(inc 4)
