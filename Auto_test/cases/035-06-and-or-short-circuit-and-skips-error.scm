; GROUP: 06-and-or-short-circuit
; NAME: and-skips-error
; EXPECT: #f
(and #t #f (/ 1 0))
