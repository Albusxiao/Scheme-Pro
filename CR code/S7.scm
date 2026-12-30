;; 对照组
(define (fact n)
  (if (= n 0) 1 (* n (fact (- n 1)))))              ; ① (fact (- n 1))

(define (fact-tail n acc)
  (if (= n 0) acc (fact-tail (- n 1) (* n acc))))   ; ② (fact-tail ...)

;; 进阶组（用于尾上下文判定；若直接运行需先定义 g）
(define (g n) #f)

(define (f n)
  (if (= n 0)
      #f
      (or (g (- n 1))                               ; ③ (g (- n 1))
          (f (- n 1)))))                            ; ④ (f (- n 1))

(define (h n)
  (cond ((= n 0) 'done)
        ((> n 0) => (lambda (_) (h (- n 1))))))     ; ⑤ (lambda (_) ...) 与内部 (h (- n 1))
