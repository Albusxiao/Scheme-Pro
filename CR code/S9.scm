(define-syntax safe-add
  (syntax-rules ()
    ((safe-add a b)
     (let ((tmp a))
       (or #f (+ tmp b))))))

(let ((tmp 100)
      (+ (lambda (u v) (* u v))))
  (safe-add tmp (+ 2 3)))
