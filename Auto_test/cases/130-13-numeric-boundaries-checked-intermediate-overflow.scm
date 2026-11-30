; GROUP: 13-numeric-boundaries
; NAME: checked-intermediate-overflow
; EXPECT-ERROR: Range_Error
(+ -2147483648/2147483647 -2147483648/2147483647)
