; GROUP: 16-macro-and-cond-edge-cases
; NAME: zero-count-ellipsis
; EXPECT: ()
(define-syntax gather (syntax-rules () ((gather x ...) (list x ...))))
(gather)
