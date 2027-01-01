(define x 100)
(define (make-pair x)
  (cons
    (lambda (y)
      (set! x (+ x y))
      ((lambda (x) (+ x y)) (* x 2)))
    (lambda () x)))

(define p (make-pair 3))

;; 输出 1
(let ((x 999))
  (list ((car p) 4) ((cdr p)) ((car p) 1) ((cdr p)) x))

;; 输出 2
x
