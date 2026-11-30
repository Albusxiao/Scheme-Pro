; GROUP: 15-lexical-scope-and-state
; NAME: set-nearest-shadow
; EXPECT: 3
(let ((x 1)) (let ((x 2)) (begin (set! x 3) x)))
