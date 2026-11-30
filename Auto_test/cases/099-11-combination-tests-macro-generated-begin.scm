; GROUP: 11-combination-tests
; NAME: macro-generated-begin
; EXPECT: 7
(define-syntax sequence (syntax-rules () ((sequence e ...) (begin e ...))))
(sequence 1 2 (+ 3 4))
