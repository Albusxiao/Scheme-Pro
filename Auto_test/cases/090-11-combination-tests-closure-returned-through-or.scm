; GROUP: 11-combination-tests
; NAME: closure-returned-through-or
; EXPECT: 7
(let ((f (or #f (lambda (x) (+ x 2))))) (f 5))
