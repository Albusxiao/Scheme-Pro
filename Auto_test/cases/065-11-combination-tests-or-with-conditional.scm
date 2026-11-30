; GROUP: 11-combination-tests
; NAME: or-with-conditional
; EXPECT: 8
(or #f (if #f 0 8))
