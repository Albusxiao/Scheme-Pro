; GROUP: 03-lambda-and-closures
; NAME: dotted-rest-parameter
; EXPECT: 9
((lambda (first . rest) (car rest)) 8 9 10)
