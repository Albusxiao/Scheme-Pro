; GROUP: 11-combination-tests
; NAME: or-preserves-first-nonboolean
; EXPECT: (x y)
(or #f '(x y) (/ 1 0))
