(list
  (pair? '(a . (b c)))
  (list? '(a . (b c)))
  (list? '(a b . c))
  (eq? '() (cdr '(a)))
  (eq? (list 1) (list 1))
  (equal? 2 4/2)
  (eq? 2 4/2)
  (car (cdr '(1 . (2 . 3)))))
