; GROUP: 10-error-categories
; NAME: malformed-if
; EXPECT-ERROR: if expects two or three operands
(if #t 1 2 3)
