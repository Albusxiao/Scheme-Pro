; GROUP: 03-lambda-and-closures
; NAME: rest-only-parameter
; EXPECT: 8
((lambda args (car args)) 8 9)
