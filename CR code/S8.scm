(define y 'y)
(define h y)
(set! y
  (lambda (y)
    (let ((h 'h))
      (if (eq? y h)
          (list y 'i)
          (begin
            (set! y (lambda (y) (y h)))
            (lambda (h) (y h)))))))

(set! y ((y y) y))
y
