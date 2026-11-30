; GROUP: 16-macro-and-cond-edge-cases
; NAME: cond-arrow-false-falls-through
; EXPECT: 9
(cond ((begin #f) => (lambda (x) 1)) (else 9))
