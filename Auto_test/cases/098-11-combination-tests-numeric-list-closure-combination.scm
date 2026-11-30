; GROUP: 11-combination-tests
; NAME: numeric-list-closure-combination
; EXPECT: 6
(let ((xs (list 2 3 4))) ((lambda (a b) (* a b)) (car xs) (car (cdr xs))))
