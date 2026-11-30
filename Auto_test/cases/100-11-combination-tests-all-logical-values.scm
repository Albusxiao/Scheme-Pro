; GROUP: 11-combination-tests
; NAME: all-logical-values
; EXPECT: 9
(and (or #f 2) (not #f) (if #t 9 0))
