(define x 1)
(define y 2)

;; 输出 1
(let ((x 10) (y (+ x 5)))
  (let ((x (+ y 1)))
    (set! y (+ x y))
    (set! x (+ x 100))
    (list x y)))
