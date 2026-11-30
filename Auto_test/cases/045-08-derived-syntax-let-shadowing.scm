; GROUP: 08-derived-syntax
; NAME: let-shadowing
; EXPECT: 2
(let ((x 1)) (let ((x 2)) x))
