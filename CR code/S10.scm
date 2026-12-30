(define-syntax bad-or
  (syntax-rules ()
    ((bad-or a b) (if a a b))))

(define-syntax good-or
  (syntax-rules ()
    ((good-or a b) (let ((tmp a)) (if tmp tmp b)))))

(define (fn-or a b) (if a a b))

(define n 0)
(define (bump v) (set! n (+ n 1)) v)

;; 输出 1
(list (bad-or (bump 5) (/ 1 0)) n)

(set! n 0)
;; 输出 2
(list (good-or (bump 5) (/ 1 0)) n)

(set! n 0)
;; 输出 3 & 输出 4
(fn-or (bump 5) (/ 1 0))
n
