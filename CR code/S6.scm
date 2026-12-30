(define c 0)

(define r1
  (or (begin (set! c (+ c 1)) #f)
      (and (begin (set! c (+ c 10)) 0)
           (begin (set! c (+ c 20)) '()))
      (begin (set! c (+ c 100)) 99)))

(define r2
  (cond ((begin (set! c (+ c 1)) #f) 'a)
        ((begin (set! c (+ c 2)) 5) => (lambda (v) (* v v)))
        (else (set! c (+ c 1000)) 0)))

(list r1 r2 c)
