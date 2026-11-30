; GROUP: 11-combination-tests
; NAME: set-inside-or-skipped
; EXPECT: 0
(begin (define x 0) (or 6 (set! x 9)) x)
