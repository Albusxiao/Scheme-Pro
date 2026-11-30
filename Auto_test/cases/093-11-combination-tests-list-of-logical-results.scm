; GROUP: 11-combination-tests
; NAME: list-of-logical-results
; EXPECT: (1 2 #f)
(list (and #t 1) (or #f 2) (and #f 3))
