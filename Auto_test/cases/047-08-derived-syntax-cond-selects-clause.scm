; GROUP: 08-derived-syntax
; NAME: cond-selects-clause
; EXPECT: 20
(cond ((= 1 2) 10) ((= 2 2) 20) (else 30))
