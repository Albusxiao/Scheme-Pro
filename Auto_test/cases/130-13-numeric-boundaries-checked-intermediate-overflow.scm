; GROUP: 13-numeric-boundaries
; NAME: checked-intermediate-overflow
; EXPECT-ERROR: Rational result is out of range
(+ -2147483648/2147483647 -2147483648/2147483647)
