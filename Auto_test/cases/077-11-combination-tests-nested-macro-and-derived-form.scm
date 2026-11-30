; GROUP: 11-combination-tests
; NAME: nested-macro-and-derived-form
; EXPECT: 26
(define-syntax twice (syntax-rules () ((twice x) (let ((v x)) (+ v v)))))
(twice 13)
