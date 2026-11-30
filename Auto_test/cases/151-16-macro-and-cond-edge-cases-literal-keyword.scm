; GROUP: 16-macro-and-cond-edge-cases
; NAME: literal-keyword
; EXPECT: 8
(define-syntax choose-key (syntax-rules (key) ((choose-key key value) value) ((choose-key other value) 0)))
(choose-key key 8)
