; GROUP: 16-macro-and-cond-edge-cases
; NAME: literal-nonmatch
; EXPECT: 0
(define-syntax choose-key (syntax-rules (key) ((choose-key key value) value) ((choose-key other value) 0)))
(choose-key nope 8)
