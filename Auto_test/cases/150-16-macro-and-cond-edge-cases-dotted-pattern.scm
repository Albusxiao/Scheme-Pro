; GROUP: 16-macro-and-cond-edge-cases
; NAME: dotted-pattern
; EXPECT: (a . b)
(define-syntax head-tail (syntax-rules () ((head-tail (x . y)) (quote (x . y)))))
(head-tail (a . b))
