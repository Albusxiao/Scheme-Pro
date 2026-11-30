; GROUP: 11-combination-tests
; NAME: ellipsis-with-rest-list
; EXPECT: 4
(define-syntax collect (syntax-rules () ((collect x ...) (list x ...))))
(let ((xs (collect 2 4 6))) (car (cdr xs)))
