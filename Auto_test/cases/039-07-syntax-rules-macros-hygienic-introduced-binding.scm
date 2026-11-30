; GROUP: 07-syntax-rules-macros
; NAME: hygienic-introduced-binding
; EXPECT: 9
(define-syntax hygienic (syntax-rules () ((hygienic e) (let ((tmp 1)) e))))
(let ((tmp 9)) (hygienic tmp))
