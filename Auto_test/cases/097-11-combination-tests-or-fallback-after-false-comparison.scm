; GROUP: 11-combination-tests
; NAME: or-fallback-after-false-comparison
; EXPECT: #t
(or (< 3 2) (>= 3 3) (/ 1 0))
