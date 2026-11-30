; GROUP: 11-combination-tests
; NAME: nested-and-or
; EXPECT: 7
(and (or #f 2) (or #f 7))
