; GROUP: 11-combination-tests
; NAME: nested-ellipsis-map-shape
; EXPECT: 4
(define-syntax matrix (syntax-rules () ((matrix ((x ...) ...)) (list (list x ...) ...))))
(let ((m (matrix ((1 2) (3 4 5))))) (car (cdr (car (cdr m)))))
