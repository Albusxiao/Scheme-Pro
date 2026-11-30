; GROUP: 11-combination-tests
; NAME: closure-let-and-arithmetic
; EXPECT: 11
(let ((offset 3)) ((lambda (x) (+ x offset)) 8))
