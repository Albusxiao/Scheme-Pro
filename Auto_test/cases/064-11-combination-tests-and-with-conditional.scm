; GROUP: 11-combination-tests
; NAME: and-with-conditional
; EXPECT: 9
(and (> 4 2) (if #t 9 0))
