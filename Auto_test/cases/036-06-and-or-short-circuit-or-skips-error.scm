; GROUP: 06-and-or-short-circuit
; NAME: or-skips-error
; EXPECT: 17
(or 17 (/ 1 0))
