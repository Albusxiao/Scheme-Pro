#!/usr/bin/env python3
"""Generate the ACMOJ full-interpreter Integration acceptance package."""

from __future__ import annotations

import argparse
import json
import re
import subprocess
from dataclasses import dataclass
from fractions import Fraction
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent
OJ = ROOT / "OJ"
SCHEMA = "https://acm.sjtu.edu.cn/OnlineJudge/static/assets/problem-config.schema.json?v=20260913"


@dataclass(frozen=True)
class Case:
    group: str
    name: str
    source: str
    expected: str


SEQUENCE_PROBE_NAME = "__oj_sequence_probe"
STRESS_NAME = "__oj_stress_binding"


def nested_list(depth: int, leaf: str = "0") -> str:
    return "(" * depth + leaf + ")" * depth


def nested_additions(depth: int) -> str:
    expression = "0"
    for _ in range(depth):
        expression = f"(+ 1 {expression})"
    return expression


def append_reader_stress_cases() -> None:
    wide_values = " ".join(str(value) for value in range(128))
    READER_CASES.extend([
        Case("compound", "wide-list-128", f"({wide_values})", f"({wide_values})"),
        Case("compound", "nested-list-depth-48", nested_list(48), nested_list(48)),
        Case(
            "compound",
            "nested-dotted-tail-depth-32",
            nested_list(32, "(a . b)"),
            nested_list(32, "(a . b)"),
        ),
        Case(
            "abbreviations-comments",
            "nested-quotes-depth-32",
            "'" * 32 + "terminal",
            "(quote " * 32 + "terminal" + ")" * 32,
        ),
        Case(
            "abbreviations-comments",
            "many-sequential-datums-64",
            "\n".join(str(value) for value in range(64)),
            "\n".join(str(value) for value in range(64)),
        ),
        Case(
            "malformed",
            "invalid-datum-after-valid-prefix",
            "1\n(a b)\n(. invalid)",
            "1\n(a b)\nERROR",
        ),
    ])


def append_analyzer_stress_cases() -> None:
    ANOTHER_WIDE_CALL = " ".join("1" for _ in range(96))
    ANALYZER_CASES.extend([
        Case("lambda-and-calls", "nested-call-depth-64", nested_additions(64), "Call"),
        Case("lambda-and-calls", "wide-call-96-arguments", f"(list {ANOTHER_WIDE_CALL})", "Call"),
        Case(
            "lambda-and-calls",
            "deeply-nested-lambda-32",
            "(lambda (x) " * 32 + "x" + ")" * 32,
            "Lambda",
        ),
        Case(
            "core-and-binding",
            "long-definition-and-reference-chain",
            "\n".join(
                [f"(define __oj_chain_0 0)"]
                + [f"(define __oj_chain_{i} (+ __oj_chain_{i - 1} 1))"
                   for i in range(1, 65)]
                + ["__oj_chain_64"]
            ),
            "\n".join(["Define"] * 65 + ["Variable"]),
        ),
        Case(
            "malformed-forms",
            "bad-form-between-valid-forms",
            "(+ 1 2)\n(if #t 1 2 3)\n(lambda (x) x)",
            "Call\nERROR\nLambda",
        ),
    ])


def append_evaluator_stress_cases() -> None:
    EVALUATOR_CASES.extend([
        Case(
            "numeric-primitives",
            "nested-arithmetic-depth-64",
            nested_additions(64),
            "64",
        ),
        Case(
            "pairs-and-predicates",
            "wide-list-128-proper-list-check",
            f"(list? (list {' '.join(str(value) for value in range(128))}))",
            "#t",
        ),
        Case(
            "closures-and-state",
            "recursive-sum-100",
            "(define __oj_sum100 (lambda (n) (if (= n 0) 0 (+ n (__oj_sum100 (- n 1))))))\n"
            "(__oj_sum100 100)",
            "5050",
        ),
        Case(
            "closures-and-state",
            "independent-closures-and-shadowing",
            "(define __oj_make (lambda (n) (lambda () (set! n (+ n 1)) n)))\n"
            "(define __oj_left (__oj_make 0))\n"
            "(define __oj_right (__oj_make 10))\n"
            "(__oj_left)\n(__oj_right)\n(__oj_left)\n"
            "((lambda (x) ((lambda (x) (+ x 1)) (+ x 2))) 10)",
            "1\n11\n2\n13",
        ),
        Case(
            "errors",
            "multiple-errors-recover-between-valid-results",
            "(+ 1 2)\n(car 1)\n(+ 3 4)\n(/ 1 0)\n(+ 5 6)",
            "3\nERROR\n7\nERROR\n11",
        ),
    ])


INTEGRATION_CASES = [
    Case(
        "core",
        "definition-sequence-and-mutation",
        "(define base 7)\n"
        "(define (combine x) (begin (set! base (+ base x)) (* base 2)))\n"
        "(combine 3)\nbase\n(combine -2)\nbase",
        "20\n10\n16\n8",
    ),
    Case(
        "core",
        "nested-conditionals-and-sequence-values",
        "(define score 17)\n"
        "(if (> score 10) (begin (set! score (- score 4)) score) 0)\n"
        "(if (= score 13) (+ score 29) -1)\nscore",
        "13\n42\n13",
    ),
    Case(
        "closures",
        "closure-captures-and-lexical-shadowing",
        "(define make-adder (lambda (x) (lambda (y) (+ x y))))\n"
        "(define add-10 (make-adder 10))\n"
        "(let ((x 100)) (add-10 x))\n"
        "(add-10 5)\n"
        "((lambda (x) ((lambda (x) (+ x 1)) (+ x 2))) 10)",
        "110\n15\n13",
    ),
    Case(
        "closures",
        "variadic-procedure-and-list-rest",
        "(define pack (lambda (first second . tail) (cons first (cons second tail))))\n"
        "(pack 1 2 3 4 5)\n"
        "((lambda args (car (cdr (cdr args)))) 'a 'b 'c 'd)",
        "(1 2 3 4 5)\nc",
    ),
    Case(
        "numbers",
        "radix-rationals-and-comparison-chains",
        "(define total (+ #b1010 #o12 #x10 #d4))\n"
        "total\n"
        "(/ (+ 1/2 1/3) 5/6)\n"
        "(< 1/3 1/2 2/3)\n"
        "(= (* 3/7 14/9) 2/3)",
        "40\n1\n#t\n#t",
    ),
    Case(
        "numbers",
        "rational-stateful-accumulation",
        "(define balance 1/6)\n"
        "(set! balance (+ balance 1/4))\n"
        "balance\n"
        "(set! balance (* balance 12))\n"
        "balance",
        "5/12\n5",
    ),
    Case(
        "data",
        "dotted-pairs-with-irregular-whitespace",
        "\t(define tree\t'\t( root\t( left . leaf )\n"
        "\v\t (right\f2  3) )) ; comment after the definition\n"
        "\n"
        "(car\t tree)\n"
        "(car (car\t(cdr tree)))\n"
        "(list? (cdr\t tree))\n"
        "(list?\t(cdr (car (cdr\t tree))))",
        "root\nleft\n#t\n#f",
    ),
    Case(
        "data",
        "list-construction-and-symbol-equality",
        "(define tail (cons 'last '()))\n"
        "(define values (cons 1 (cons 2 tail)))\n"
        "(car (cdr values))\n"
        "(cdr (cdr values))\n"
        "(eq? 'same 'same)\n"
        "(list? (cons 1 (cons 2 '())))",
        "2\n(last)\n#t\n#t",
    ),
    Case(
        "logical",
        "short-circuit-preserves-effects-and-values",
        "(define ticks 0)\n"
        "(and #t (begin (set! ticks (+ ticks 1)) 'kept) 9)\n"
        "(or #f 0 (begin (set! ticks (+ ticks 10)) 99))\n"
        "(and #f (set! ticks 100))\n"
        "ticks",
        "9\n0\n#f\n1",
    ),
    Case(
        "logical",
        "nested-short-circuit-with-closures",
        "(define calls 0)\n"
        "(define touch (lambda (x) (set! calls (+ calls 1)) x))\n"
        "(or (and #f (touch 1)) (and #t (touch 'ready)))\n"
        "(and #t (or #f (touch 8)))\n"
        "calls",
        "ready\n8\n2",
    ),
    Case(
        "macros",
        "syntax-rules-hygienic-introduced-name",
        "(define-syntax with-temp "
        "(syntax-rules () ((with-temp expr) (let ((tmp 1)) expr))))\n"
        "(define tmp 50)\n"
        "(let ((tmp 9)) (with-temp tmp))\n"
        "(with-temp (+ tmp 1))\n"
        "tmp",
        "9\n51\n50",
    ),
    Case(
        "macros",
        "macro-definition-site-reference",
        "(define-syntax add-one "
        "(syntax-rules () ((add-one x) (+ x 1))))\n"
        "(define plus-99 (lambda (a b) 99))\n"
        "(let ((+ plus-99)) (add-one 2))\n"
        "(add-one 41)",
        "3\n42",
    ),
    Case(
        "macros",
        "nested-ellipsis-expands-matrix",
        "(define-syntax rows "
        "(syntax-rules () ((rows ((x ...) ...)) (list (list x ...) ...))))\n"
        "(define matrix (rows ((1 2 3) (4 5) (6))))\n"
        "(car (cdr matrix))\n"
        "(car (cdr (car matrix)))\n"
        "(list? matrix)",
        "(4 5)\n2\n#t",
    ),
    Case(
        "macros",
        "macro-generated-sequence-and-repeated-arguments",
        "(define-syntax evaluate-all "
        "(syntax-rules () ((evaluate-all e ...) (begin e ...))))\n"
        "(define accumulated 0)\n"
        "(evaluate-all (set! accumulated (+ accumulated 1)) "
        "(set! accumulated (+ accumulated 2)) accumulated)\n"
        "accumulated",
        "3\n3",
    ),
    Case(
        "derived",
        "parallel-let-shadowing-and-nested-let",
        "(define x 10)\n"
        "(let ((x 2) (y (+ x 3))) (+ x y))\n"
        "(let ((x 4)) (let ((x (+ x 1)) (z x)) (+ x z)))\n"
        "x",
        "15\n9\n10",
    ),
    Case(
        "derived",
        "letrec-mutual-recursion",
        "(define parity "
        "(letrec ((even (lambda (n) (if (= n 0) #t (odd (- n 1))))) "
        "(odd (lambda (n) (if (= n 0) #f (even (- n 1)))))) even))\n"
        "(parity 40)\n"
        "(parity 41)\n"
        "(letrec ((sum (lambda (n) (if (= n 0) 0 (+ n (sum (- n 1))))))) "
        "(sum 20))",
        "#t\n#f\n210",
    ),
    Case(
        "derived",
        "cond-arrow-single-evaluation-and-fallback",
        "(define attempts 0)\n"
        "(cond ((begin (set! attempts (+ attempts 1)) #f) 10) "
        "((begin (set! attempts (+ attempts 1)) 7) => (lambda (v) (+ v 5))) "
        "(else 0))\n"
        "attempts\n"
        "(cond ((= 1 2) 8) ((= 2 3) 9) (else 42))",
        "12\n2\n42",
    ),
    Case(
        "errors",
        "runtime-error-does-not-stop-later-forms",
        "(define recovery 4)\n"
        "(* recovery recovery)\n"
        "(car 1)\n"
        "(set! recovery (+ recovery 3))\n"
        "recovery",
        "16\nERROR\n7",
    ),
    Case(
        "errors",
        "analyzer-error-recovery-with-existing-bindings",
        "(define stable 11)\n"
        "(if #t 1 2 3)\n"
        "(+ stable 1)\n"
        "(set! stable 20)\n"
        "stable",
        "ERROR\n12\n20",
    ),
    Case(
        "combinations",
        "deeply-nested-parser-and-evaluator",
        nested_additions(48) + "\n"
        + "(define deep-data '" + nested_list(12, "7") + ")\n"
        + ("(car " * 12 + "deep-data" + ")" * 12),
        "48\n7",
    ),
    Case(
        "combinations",
        "wide-call-and-recursive-list-fold",
        "(define wide-total (+ "
        + " ".join(str(value) for value in range(1, 33))
        + "))\n"
        "(define fold "
        "(letrec ((walk (lambda (xs acc) "
        "(if (null? xs) acc (walk (cdr xs) (+ acc (car xs))))))) walk))\n"
        "(fold (list "
        + " ".join(str(value) for value in range(1, 33))
        + ") 0)\n"
        "wide-total",
        "528\n528",
    ),
    Case(
        "combinations",
        "macro-cond-letrec-and-state-together",
        "(define-syntax choose "
        "(syntax-rules () ((choose test yes no) (if test yes no))))\n"
        "(define counter 0)\n"
        "(define result "
        "(letrec ((walk (lambda (n) "
        "(choose (= n 0) counter "
        "(begin (set! counter (+ counter 1)) (walk (- n 1))))))) "
        "(walk 25)))\n"
        "result\ncounter",
        "25\n25",
    ),
    Case(
        "state",
        "separate-closures-retain-independent-state",
        "(define make-counter "
        "(lambda (n) (lambda (step) (set! n (+ n step)) n)))\n"
        "(define left (make-counter 0))\n"
        "(define right (make-counter 100))\n"
        "(left 2)\n(right 5)\n(left 3)\n(right 7)\n"
        "(left 0)\n(right 0)",
        "2\n105\n5\n112\n5\n112",
    ),
    Case(
        "state",
        "captured-assignment-respects-shadowed-binding",
        "(define value 1)\n"
        "(define change "
        "(let ((value 10)) (lambda (delta) (set! value (+ value delta)) value)))\n"
        "(change 5)\n"
        "value\n"
        "(change -2)",
        "15\n1\n13",
    ),
]


def append_more_integration_cases() -> None:
    nested_application = "37"
    for argument in range(24):
        nested_application = f"((lambda (x) {nested_application}) {argument})"
    wide_arguments = " ".join(str(value) for value in range(1, 49))
    deep_if = "99"
    for boundary in range(24, 0, -1):
        deep_if = f"(if (= {boundary} 24) {boundary} {deep_if})"
    nested_capture = "(+ captured " + " ".join("1" for _ in range(24)) + ")"
    for index in range(24):
        nested_capture = f"(let ((layer{index} {index})) (+ {nested_capture} layer{index}))"
    nested_list_source = "'" + nested_list(24, "terminal")
    nested_list_expected = nested_list(24, "terminal")
    INTEGRATION_CASES.extend([
        Case(
            "core",
            "deep-conditional-chain-with-mutation",
            "(define selected 24)\n"
            + deep_if + "\n"
            "(set! selected (- selected 1))\n"
            "(if (= selected 23) (+ selected 19) 0)",
            "24\n42",
        ),
        Case(
            "core",
            "nested-begin-sequences-preserve-final-value",
            "(define sequence-state 0)\n"
            "(begin (set! sequence-state (+ sequence-state 1)) "
            "(begin (set! sequence-state (+ sequence-state 2)) "
            "(begin (set! sequence-state (+ sequence-state 4)) sequence-state)))\n"
            "sequence-state",
            "7\n7",
        ),
        Case(
            "closures",
            "deeply-nested-lambda-application",
            nested_application,
            "37",
        ),
        Case(
            "closures",
            "captured-binding-through-many-lexical-frames",
            "(define capture-builder "
            "(lambda (captured) "
            + nested_capture
            + "))\n"
            "(capture-builder 5)",
            str(5 + sum(range(24)) + 24),
        ),
        Case(
            "numbers",
            "long-exact-rational-expression",
            "(define fraction 1/97)\n"
            "(set! fraction (+ fraction 12/97))\n"
            "fraction\n"
            "(* fraction 97)\n"
            "(= (/ (* 7/13 39/14) 3/2) 1)",
            "13/97\n13\n#t",
        ),
        Case(
            "numbers",
            "wide-primitive-call-with-rationals",
            f"(+ {wide_arguments})\n"
            f"(* {' '.join('1' for _ in range(36))})\n"
            "(< -3/2 -1/2 0 1/2 3/2)",
            "1176\n1\n#t",
        ),
        Case(
            "numbers",
            "nested-arithmetic-under-shadowed-operators",
            "(define arithmetic-result "
            + nested_additions(80)
            + ")\n"
            "(let ((+ (lambda (x y) (- x y)))) arithmetic-result)\n"
            "(+ arithmetic-result 2)",
            "80\n82",
        ),
        Case(
            "data",
            "deeply-nested-quoted-datum",
            f"{nested_list_source}\n"
            "(eq? (car (car '((same)))) 'same)\n"
            "(list? (cdr '(a b c)))",
            f"{nested_list_expected}\n#t\n#t",
        ),
        Case(
            "data",
            "recursive-tree-sum-with-improper-tail",
            "(define tree-sum "
            "(lambda (xs) (if (null? xs) 0 "
            "(+ (car xs) (tree-sum (cdr xs))))))\n"
            "(tree-sum (list 2 3 5 7 11 13 17 19))\n"
            "(list? (cons 1 (cons 2 'end)))\n"
            "(car (cdr (cons 'head (cons 'tail 'end))))",
            "77\n#f\ntail",
        ),
        Case(
            "logical",
            "long-and-chain-stops-before-side-effect",
            "(define and-count 0)\n"
            "(and #t #t #t #t #t #t #t #t #t #t "
            "(begin (set! and-count (+ and-count 1)) 'done))\n"
            "(and #t #t #t #f (set! and-count 99))\n"
            "and-count",
            "done\n#f\n1",
        ),
        Case(
            "logical",
            "long-or-chain-returns-first-truthy-value",
            "(define or-count 0)\n"
            "(or #f #f #f #f #f (begin (set! or-count (+ or-count 1)) 'found) "
            "(set! or-count 90))\n"
            "or-count\n"
            "(or #f #f 0)",
            "found\n1\n0",
        ),
        Case(
            "macros",
            "hygienic-macro-under-many-nested-bindings",
            "(define-syntax protect "
            "(syntax-rules () ((protect expr) (let ((temporary 9)) expr))))\n"
            "(define temporary 70)\n"
            "(let ((temporary 80)) "
            "(let ((temporary 90)) "
            "(protect (+ temporary 1))))\n"
            "temporary",
            "91\n70",
        ),
        Case(
            "macros",
            "nested-macros-expand-through-derived-forms",
            "(define-syntax twice "
            "(syntax-rules () ((twice expr) (+ expr expr))))\n"
            "(define-syntax surround "
            "(syntax-rules () ((surround expr) (let ((x expr)) (+ x x)))))\n"
            "(surround (cond ((= 4 4) 21) (else 0)))\n"
            "(surround (let ((n 6)) (* n 7)))",
            "42\n84",
        ),
        Case(
            "macros",
            "ellipsis-builds-long-argument-list",
            "(define-syntax make-list "
            "(syntax-rules () ((make-list x ...) (list x ...))))\n"
            "(define built (make-list "
            + " ".join(str(value) for value in range(1, 25))
            + "))\n"
            "(car (cdr (cdr built)))\n"
            "(list? built)\n"
            "(car (cdr (cdr (cdr (cdr (cdr built))))))",
            "3\n#t\n6",
        ),
        Case(
            "macros",
            "macro-literal-keyword-does-not-match-variable",
            "(define-syntax select "
            "(syntax-rules (else) "
            "((select else value) value) "
            "((select test value) (if test value 0))))\n"
            "(select else 17)\n"
            "(select #f 23)",
            "17\n0",
        ),
        Case(
            "derived",
            "deeply-nested-let-binding-scopes",
            "(let ((x0 1)) "
            "(let ((x1 (+ x0 1))) (let ((x2 (+ x1 2))) "
            "(let ((x3 (+ x2 3))) (let ((x4 (+ x3 4))) "
            "(let ((x5 (+ x4 5))) (+ x5 26)))))))\n"
            "(let ((x 10) (y 20) (z 30)) (+ x y z))",
            "42\n60",
        ),
        Case(
            "derived",
            "letrec-fibonacci-mutual-and-self-calls",
            "(define fibonacci "
            "(letrec ((fib (lambda (n) "
            "(if (< n 2) n (+ (fib (- n 1)) (fib (- n 2))))))) fib))\n"
            "(fibonacci 12)\n"
            "(letrec ((sum (lambda (n acc) "
            "(if (= n 0) acc (sum (- n 1) (+ acc n)))))) (sum 40 0))",
            "144\n820",
        ),
        Case(
            "derived",
            "cond-long-fallthrough-and-test-only-clause",
            "(define probes 0)\n"
            "(cond ((= 1 2) 10) ((= 2 3) 20) ((= 3 4) 30) "
            "((begin (set! probes (+ probes 1)) 'hit)))\n"
            "probes\n"
            "(cond ((= 9 10) 0) (else 42))",
            "hit\n1\n42",
        ),
        Case(
            "errors",
            "several-runtime-errors-between-state-updates",
            "(define resilient 2)\n"
            "(set! resilient (+ resilient 3))\n"
            "(/ 1 0)\n"
            "(car '())\n"
            "(set! resilient (* resilient 7))\n"
            "resilient",
            "ERROR\nERROR\n35",
        ),
        Case(
            "errors",
            "bad-expanded-form-followed-by-valid-macro",
            "(define-syntax identity "
            "(syntax-rules () ((identity x) x)))\n"
            "(if #t 1 2 3)\n"
            "(identity (+ 20 22))\n"
            "(define after-error 8)\n"
            "after-error",
            "ERROR\n42\n8",
        ),
        Case(
            "combinations",
            "macro-expansion-inside-deep-recursive-computation",
            "(define-syntax at-zero "
            "(syntax-rules () ((at-zero n base recursive) "
            "(if (= n 0) base recursive))))\n"
            "(define count-down "
            "(lambda (n) (at-zero n 0 (+ 1 (count-down (- n 1))))))\n"
            "(count-down 45)\n"
            "(at-zero 0 (let ((x 12)) (+ x x)) 999)",
            "45\n24",
        ),
        Case(
            "combinations",
            "long-recursive-fold-of-heterogeneous-values",
            "(define fold-numbers "
            "(lambda (xs acc) (if (null? xs) acc "
            "(fold-numbers (cdr xs) (+ acc (car xs))))))\n"
            "(fold-numbers (list 1/2 1/3 1/6 1 2 3 4 5 6 7 8 9) 0)\n"
            "(fold-numbers (list #x10 #o10 #b10 #d10) 0)",
            "46\n36",
        ),
        Case(
            "combinations",
            "nested-closures-macros-and-short-circuit",
            "(define-syntax choose-value "
            "(syntax-rules () ((choose-value test value) (and test value))))\n"
            "(define make-checker "
            "(lambda (limit) (lambda (x) "
            "(choose-value (< x limit) (or #f (+ x limit))))))\n"
            "(define check-50 (make-checker 50))\n"
            "(check-50 30)\n"
            "(check-50 70)",
            "80\n#f",
        ),
        Case(
            "combinations",
            "deep-list-of-pairs-selected-through-recursion",
            "(define pair-sum "
            "(lambda (xs) (if (null? xs) 0 "
            "(+ (+ (car (car xs)) (cdr (car xs))) (pair-sum (cdr xs))))))\n"
            "(pair-sum '((1 . 2) (3 . 4) (5 . 6) (7 . 8) "
            "(9 . 10) (11 . 12) (13 . 14) (15 . 16)))",
            "136",
        ),
        Case(
            "state",
            "closure-mutates-deeply-captured-variable",
            "(define outer-state 10)\n"
            "(define nested-mutator "
            "(let ((middle 20)) (let ((inner 30)) "
            "(lambda (delta) "
            "(set! outer-state (+ outer-state delta)) "
            "(set! middle (+ middle delta)) "
            "(set! inner (+ inner delta)) "
            "(+ outer-state middle inner)))))\n"
            "(nested-mutator 2)\n"
            "outer-state\n"
            "(nested-mutator 3)",
            "66\n12\n75",
        ),
        Case(
            "state",
            "closures-share-one-cell-but-not-other-cells",
            "(define make-pair-of-actions "
            "(lambda (n) (cons (lambda () (set! n (+ n 1)) n) "
            "(lambda () (set! n (* n 2)) n))))\n"
            "(define actions (make-pair-of-actions 3))\n"
            "((car actions))\n"
            "((cdr actions))\n"
            "((car actions))",
            "4\n8\n9",
        ),
    ])


append_more_integration_cases()


def build_core_stress_workload(seed: int, profile: int) -> tuple[str, str]:
    """Build 80 distinct, bounded core-language expressions and their results."""
    lines: list[str] = []
    results: list[str] = []
    name = f"__oj_long_{seed}"

    if profile == 0:
        for index in range(80):
            left = (seed * 13 + index * 7) % 19 - 9
            right = (seed * 5 + index * 11) % 17 - 8
            match (seed + index) % 4:
                case 0:
                    lines.append(f"(+ (* {left} 2) {right})")
                    results.append(str(left * 2 + right))
                case 1:
                    lines.append(f"(- (* {left} 3) {right})")
                    results.append(str(left * 3 - right))
                case 2:
                    lines.append(f"(if (= {left} {left}) (+ {left} {right}) 0)")
                    results.append(str(left + right))
                case _:
                    lines.append(
                        f"((lambda (x y) (+ (* x 2) y)) {left} {right})"
                    )
                    results.append(str(left * 2 + right))
    elif profile == 1:
        for index in range(80):
            left = (seed * 3 + index * 5) % 23 - 11
            right = (seed * 7 + index * 2) % 21 - 10
            if (seed + index) % 3 == 0:
                lines.append(
                    f"(if (< {left} {right}) (+ {left} {right}) "
                    f"(- {left} {right}))"
                )
                value = left + right if left < right else left - right
            elif (seed + index) % 3 == 1:
                lines.append(
                    f"(if #f (* {left} {right}) "
                    f"((lambda (n) (+ n {right})) {left}))"
                )
                value = left + right
            else:
                lines.append(
                    f"(begin (+ {left} {right}) "
                    f"(if (= {left} {right}) 0 (* {left} {right})))"
                )
                value = 0 if left == right else left * right
            results.append(str(value))
    elif profile == 2:
        for index in range(80):
            value = (seed + index * 3) % 17 - 8
            extra = (seed * 2 + index * 5) % 13 - 6
            lines.append(
                f"((lambda (x) ((lambda (x) (+ x {extra})) (* x 2))) {value})"
            )
            results.append(str(value * 2 + extra))
    elif profile == 3:
        for index in range(80):
            first = (seed + index * 2) % 31
            second = (seed * 3 + index * 7) % 29
            match (seed + index) % 4:
                case 0:
                    lines.append(f"(car (cons {first} (list {second})))")
                    results.append(str(first))
                case 1:
                    lines.append(f"(cdr (cons {first} (list {second})))")
                    results.append(f"({second})")
                case 2:
                    lines.append(f"(list? (cons {first} (cons {second} '())))")
                    results.append("#t")
                case _:
                    lines.append(f"(pair? (cons {first} {second}))")
                    results.append("#t")
    elif profile == 4:
        lines.append(f"(define {name} 0)")
        for index in range(26):
            step = (seed + index * 3) % 9 - 4
            lines.append(f"(set! {name} (+ {name} {step}))")
            lines.append(f"(if (= {name} {sum((seed + j * 3) % 9 - 4 for j in range(index + 1))}) {name} -1)")
            lines.append(f"((lambda (old) (+ old {index})) {name})")
            state = sum((seed + j * 3) % 9 - 4 for j in range(index + 1))
            results.extend([str(state), str(state + index)])
        lines.append(f"(begin (set! {name} (+ {name} 1)) {name})")
        final_state = sum((seed + j * 3) % 9 - 4 for j in range(26)) + 1
        results.append(str(final_state))
    elif profile == 5:
        lines.append(
            f"(define ({name}-sum n) "
            f"(if (= n 0) 0 (+ n ({name}-sum (- n 1)))))"
        )
        for index in range(79):
            number = (seed + index * 3) % 16
            lines.append(f"({name}-sum {number})")
            results.append(str(number * (number + 1) // 2))
    elif profile == 6:
        initial = seed % 13 - 6
        lines.extend([
            f"(define {name}-make (lambda (n) "
            f"(lambda (step) (set! n (+ n step)) n)))",
            f"(define {name}-counter ({name}-make {initial}))",
        ])
        state = initial
        for index in range(78):
            step = (seed + index * 5) % 7 - 3
            state += step
            lines.append(f"({name}-counter {step})")
            results.append(str(state))
    elif profile == 7:
        for index in range(80):
            value = (seed + index * 11) % 101 - 50
            lines.append(
                f"(if #t ((lambda (x) (+ x {index % 9})) {value}) "
                f"(/ 1 0))"
            )
            results.append(str(value + index % 9))
    elif profile == 8:
        lines.append(
            f"(define {name}-first "
            f"(lambda (x . rest) (+ x (car rest))))"
        )
        for index in range(79):
            first = (seed + index * 7) % 37 - 18
            second = (seed * 3 + index * 5) % 31 - 15
            lines.append(f"({name}-first {first} {second})")
            results.append(str(first + second))
    elif profile == 9:
        for index in range(80):
            value = (seed + index * 3) % 17 - 8
            match (seed + index) % 4:
                case 0:
                    lines.append(f"(if 0 #t #f)")
                    results.append("#t")
                case 1:
                    lines.append(f"(if '() {value} 999)")
                    results.append(str(value))
                case 2:
                    lines.append(f"(if #f 999 {value})")
                    results.append(str(value))
                case _:
                    lines.append(f"(if (quote symbol) {value} 999)")
                    results.append(str(value))
    else:
        shape = profile - 10
        for index in range(80):
            left = (seed * 3 + index * 5) % 17 - 8
            middle = (seed + index * 7) % 19 - 9
            right = (seed * 2 + index * 11) % 13 - 6
            if shape == 0:
                expression, result = (
                    f"((lambda (x y) (+ (* x x) y)) {left} {middle})",
                    left * left + middle,
                )
            elif shape == 1:
                expression = (
                    f"(if (<= {left} {middle}) "
                    f"(- {middle} {left}) (- {left} {middle}))"
                )
                result = abs(left - middle)
            elif shape == 2:
                expression = f"(begin (* {left} {middle}) (+ {left} {right}))"
                result = left + right
            elif shape == 3:
                expression = (
                    f"((lambda (x) (if #f x (+ x {right}))) {left})"
                )
                result = left + right
            elif shape == 4:
                expression = f"(car (list {left} {middle} {right}))"
                result = left
            elif shape == 5:
                expression = f"(cdr (list {left} {middle} {right}))"
                result = f"({middle} {right})"
            elif shape == 6:
                expression = f"(if (pair? (cons {left} {middle})) {left} {middle})"
                result = left
            elif shape == 7:
                expression = (
                    f"(if (list? (cons {left} '())) {middle} {left})"
                )
                result = middle
            elif shape == 8:
                expression = (
                    f"(if (eq? 'same 'same) {left} {middle})"
                )
                result = left
            elif shape == 9:
                expression = f"(if (not #f) {left} {middle})"
                result = left
            elif shape == 10:
                numerator = abs(left) + 1
                denominator = abs(middle) + 1
                other_numerator = abs(right) + 1
                other_denominator = index % 5 + 1
                expression = (
                    f"(+ {numerator}/{denominator} "
                    f"{other_numerator}/{other_denominator})"
                )
                value_fraction = (
                    Fraction(numerator, denominator)
                    + Fraction(other_numerator, other_denominator)
                )
                result = (
                    str(value_fraction.numerator)
                    if value_fraction.denominator == 1
                    else f"{value_fraction.numerator}/{value_fraction.denominator}"
                )
            elif shape == 11:
                expression = f"(< {left} {middle} {right})"
                result = "#t" if left < middle < right else "#f"
            elif shape == 12:
                expression = f"(>= {left} {middle} {right})"
                result = "#t" if left >= middle >= right else "#f"
            elif shape == 13:
                expression = (
                    f"((lambda (x y . rest) (+ x y)) "
                    f"{left} {middle} {right})"
                )
                result = left + middle
            elif shape == 14:
                expression = (
                    f"((lambda args (+ (car args) (car (cdr args)))) "
                    f"{left} {middle} {right})"
                )
                result = left + middle
            elif shape == 15:
                expression = f"(if #t (if #f {left} {middle}) {right})"
                result = middle
            elif shape == 16:
                expression = (
                    f"(begin (if #t {left} {middle}) (+ {middle} {right}))"
                )
                result = middle + right
            elif shape == 17:
                expression = (
                    f"((lambda (x) ((lambda (y) (+ x y)) {middle})) {left})"
                )
                result = left + middle
            elif shape == 18:
                expression = (
                    f"(car (car (list (list {left} {middle}) {right})))"
                )
                result = left
            else:
                expression = (
                    f"(cdr (car (list (list {left} {middle}) {right})))"
                )
                result = f"({middle})"
            lines.append(expression)
            results.append(str(result))

    if len(lines) != 80:
        raise RuntimeError(f"Core stress profile {profile} generated {len(lines)} lines")
    return "\n".join(lines), "\n".join(results)


def build_additional_integration_cases() -> list[Case]:
    cases = []
    for variant in range(40):
        seed = variant + 1
        label = f"robust-{variant + 1:02d}"
        value = seed % 9 + 1
        other = seed % 7 + 2
        selector = variant % 8
        if selector == 0:
            source = (
                f"(define-syntax {label}-add "
                f"(syntax-rules () (({label}-add expr) (+ expr {value}))))\n"
                f"({label}-add {other})"
            )
            expected = str(other + value)
            group = "macros"
        elif selector == 1:
            items = [str((seed * n) % 19) for n in range(5)]
            source = (
                f"(define-syntax {label}-list "
                f"(syntax-rules () (({label}-list item ...) (list item ...))))\n"
                f"({label}-list {' '.join(items)})"
            )
            expected = f"({' '.join(items)})"
            group = "macros"
        elif selector == 2:
            source = (
                f"(let ((left {value}) (right {other})) "
                f"(+ left (* right 2)))"
            )
            expected = str(value + other * 2)
            group = "derived"
        elif selector == 3:
            number = seed % 7 + 3
            source = (
                f"(letrec (({label}-sum (lambda (n) "
                f"(if (= n 0) 0 (+ n ({label}-sum (- n 1))))))) "
                f"({label}-sum {number}))"
            )
            expected = str(number * (number + 1) // 2)
            group = "derived"
        elif selector == 4:
            source = (
                f"(cond ((= {value} 0) 0) "
                f"((+ {value} 0) => (lambda (n) (* n {other}))) "
                "(else -1))"
            )
            expected = str(value * other)
            group = "derived"
        elif selector == 5:
            source = (
                f"(define {label}-make (lambda (n) "
                "(lambda (step) (set! n (+ n step)) n)))\n"
                f"(define {label}-counter ({label}-make {value}))\n"
                f"({label}-counter {other})\n"
                f"({label}-counter {-value})"
            )
            expected = f"{value + other}\n{other}"
            group = "state"
        elif selector == 6:
            numerator = seed % 13 + 1
            denominator = seed % 9 + 2
            source = (
                f"(+ {numerator}/{denominator} "
                f"{denominator}/{numerator})"
            )
            result = Fraction(numerator, denominator) + Fraction(denominator, numerator)
            expected = (
                str(result.numerator) if result.denominator == 1
                else f"{result.numerator}/{result.denominator}"
            )
            group = "numbers"
        else:
            source = (
                f"(+ {value} {other})\n"
                "(car 1)\n"
                f"(* {value} {other})\n"
                "(if #t 1 2 3)\n"
                f"(- {value} {other})"
            )
            expected = (
                f"{value + other}\nERROR\n{value * other}\nERROR\n{value - other}"
            )
            group = "errors"
        cases.append(Case(group, f"{label}-scenario-{selector}", source, expected))
    return cases


def expand_integration_suite() -> None:
    original_cases = list(INTEGRATION_CASES)
    core_cases = []
    for index in range(30):
        profile = index
        source, expected = build_core_stress_workload(index + 1, profile)
        group = ("core", "closures", "data")[index // 10]
        core_cases.append(
            Case(group, f"analyzer-core-long-{index + 1:02d}", source, expected)
        )

    extended_originals = []
    for index, case in enumerate(original_cases):
        workload, workload_results = build_core_stress_workload(
            index + 31, (index + 3) % 10
        )
        extended_originals.append(Case(
            case.group,
            case.name,
            case.source + "\n" + workload,
            case.expected + "\n" + workload_results,
        ))

    extended_additions = []
    for index, case in enumerate(build_additional_integration_cases()):
        workload, workload_results = build_core_stress_workload(
            index + 81, (index + 6) % 10
        )
        extended_additions.append(Case(
            case.group,
            case.name,
            case.source + "\n" + workload,
            case.expected + "\n" + workload_results,
        ))

    INTEGRATION_CASES[:] = core_cases + extended_originals + extended_additions


expand_integration_suite()


READER_CASES = [
    Case("atoms", "true", "#t", "#t"),
    Case("atoms", "false", "#f", "#f"),
    Case("atoms", "zero", "0", "0"),
    Case("atoms", "positive-integer", "42", "42"),
    Case("atoms", "negative-integer", "-17", "-17"),
    Case("atoms", "explicit-positive-integer", "+23", "23"),
    Case("atoms", "rational", "3/4", "3/4"),
    Case("atoms", "reduced-rational", "6/8", "3/4"),
    Case("atoms", "string", '"hello"', '"hello"'),
    Case("atoms", "character", r"#\a", r"#\a"),
    Case("radices", "binary", "#b1010", "10"),
    Case("radices", "octal", "#o17", "15"),
    Case("radices", "explicit-decimal", "#d42", "42"),
    Case("radices", "hex-lowercase", "#x2a", "42"),
    Case("radices", "hex-uppercase", "#xFF", "255"),
    Case("radices", "negative-hex", "#x-1", "-1"),
    Case("compound", "empty-list", "()", "()"),
    Case("compound", "one-element-list", "(a)", "(a)"),
    Case("compound", "proper-list", "(a b c)", "(a b c)"),
    Case("compound", "nested-list", "(a (b c) d)", "(a (b c) d)"),
    Case("compound", "dotted-pair", "(a . b)", "(a . b)"),
    Case("compound", "dotted-list", "(a b . c)", "(a b . c)"),
    Case("compound", "nested-dotted-tail", "(a . (b . c))", "(a b . c)"),
    Case("compound", "dot-inside-symbol", "(alpha.beta)", "(alpha.beta)"),
    Case("compound", "heterogeneous-list", '(1 "x" #t)', '(1 "x" #t)'),
    Case("compound", "rational-dotted-pair", "(1/2 . 3/4)", "(1/2 . 3/4)"),
    Case("abbreviations-comments", "quote-symbol", "'x", "(quote x)"),
    Case("abbreviations-comments", "quote-empty-list", "'()", "(quote ())"),
    Case("abbreviations-comments", "quasiquote", "`(a ,b ,@c)",
         "(quasiquote (a (unquote b) (unquote-splicing c)))"),
    Case("abbreviations-comments", "unquote", ",x", "(unquote x)"),
    Case("abbreviations-comments", "unquote-splicing", ",@x",
         "(unquote-splicing x)"),
    Case("abbreviations-comments", "leading-comment", "; ignored\nx", "x"),
    Case("abbreviations-comments", "comment-in-list", "(a ; ignored\n b)", "(a b)"),
    Case("abbreviations-comments", "multiple-data", "a\nb", "a\nb"),
    Case("malformed", "unclosed-list", "(", "ERROR"),
    Case("malformed", "unexpected-close", ")", "ERROR"),
    Case("malformed", "leading-dot", "(. a)", "ERROR"),
    Case("malformed", "extra-dotted-tail", "(a . b c)", "ERROR"),
    Case("malformed", "unterminated-string", '"unterminated', "ERROR"),
    Case("malformed", "invalid-hex-digit", "#xG", "ERROR"),
]


ANALYZER_CASES = [
    Case("node-kinds", "integer-literal", "17", "Literal"),
    Case("node-kinds", "boolean-literal", "#t", "Literal"),
    Case("node-kinds", "rational-literal", "3/4", "Literal"),
    Case("node-kinds", "string-literal", '"scheme"', "Literal"),
    Case("node-kinds", "quoted-symbol", "'hello", "Quote"),
    Case("node-kinds", "quoted-list", "'(a b)", "Quote"),
    Case("node-kinds", "primitive-reference", "+", "Variable"),
    Case("node-kinds", "conditional", "(if #t 1 2)", "If"),
    Case("node-kinds", "sequence", "(begin 1 2)", "Sequence"),
    Case("node-kinds", "procedure-call", "(+ 1 2)", "Call"),
    Case("core-and-binding", "definition", "(define answer 42)", "Define"),
    Case("core-and-binding", "definition-then-reference", "(define answer 42)\nanswer",
         "Define\nVariable"),
    Case("core-and-binding", "function-definition", "(define (square x) (* x x))",
         "Define"),
    Case("core-and-binding", "definition-then-call",
         "(define (identity x) x)\n(identity 9)", "Define\nCall"),
    Case("core-and-binding", "assignment",
         "(define value 1)\n(set! value 2)", "Define\nSet"),
    Case("core-and-binding", "if-without-alternative", "(if #f 1)", "If"),
    Case("core-and-binding", "multi-expression-begin", "(begin 1 2 3)", "Sequence"),
    Case("core-and-binding", "quoted-dotted-pair", "'(a . b)", "Quote"),
    Case("lambda-and-calls", "zero-argument-lambda", "(lambda () 7)", "Lambda"),
    Case("lambda-and-calls", "one-argument-lambda", "(lambda (x) x)", "Lambda"),
    Case("lambda-and-calls", "multiple-argument-lambda", "(lambda (x y) (+ x y))",
         "Lambda"),
    Case("lambda-and-calls", "rest-only-lambda", "(lambda args args)", "Lambda"),
    Case("lambda-and-calls", "dotted-rest-lambda", "(lambda (x . rest) rest)", "Lambda"),
    Case("lambda-and-calls", "multiple-body-lambda", "(lambda (x) x (+ x 1))",
         "Lambda"),
    Case("lambda-and-calls", "zero-argument-call", "(+)", "Call"),
    Case("lambda-and-calls", "nested-call", "(+ (* 2 3) (- 9 4))", "Call"),
    Case("lambda-and-calls", "computed-procedure-call", "((lambda (x) x) 7)", "Call"),
    Case("lambda-and-calls", "list-primitive-call", "(list 1 2 3)", "Call"),
    Case("malformed-forms", "if-too-many-operands", "(if #t 1 2 3)", "ERROR"),
    Case("malformed-forms", "quote-too-many-operands", "(quote a b)", "ERROR"),
    Case("malformed-forms", "empty-begin", "(begin)", "ERROR"),
    Case("malformed-forms", "lambda-duplicate-parameters", "(lambda (x x) x)", "ERROR"),
    Case("malformed-forms", "lambda-without-body", "(lambda () )", "ERROR"),
    Case("malformed-forms", "define-without-value", "(define value)", "ERROR"),
    Case("malformed-forms", "set-wrong-arity", "(set! value)", "ERROR"),
    Case("malformed-forms", "empty-application", "()", "ERROR"),
    Case("lexical-errors", "unbound-variable", "not-defined", "ERROR"),
    Case("lexical-errors", "set-unbound-variable", "(set! missing 1)", "ERROR"),
    Case("lexical-errors", "invalid-dotted-formals", "(lambda (x . 1) x)", "ERROR"),
    Case("lexical-errors", "nested-definition", "(lambda () (define x 1))", "ERROR"),
]


EVALUATOR_CASES = [
    Case("values-and-control", "integer", "42", "42"),
    Case("values-and-control", "boolean", "#t", "#t"),
    Case("values-and-control", "quoted-list", "'(a b)", "(a b)"),
    Case("values-and-control", "if-true", "(if #t 10 20)", "10"),
    Case("values-and-control", "if-false", "(if #f 10 20)", "20"),
    Case("values-and-control", "zero-is-true", "(if 0 1 2)", "1"),
    Case("values-and-control", "begin-result", "(begin 1 2 3)", "3"),
    Case("values-and-control", "zero-argument-addition", "(+)", "0"),
    Case("values-and-control", "zero-argument-multiplication", "(*)", "1"),
    Case("values-and-control", "quoted-pair", "'(a . b)", "(a . b)"),
    Case("numeric-primitives", "addition", "(+ 1 2 3)", "6"),
    Case("numeric-primitives", "unary-subtraction", "(- 5)", "-5"),
    Case("numeric-primitives", "subtraction", "(- 9 4)", "5"),
    Case("numeric-primitives", "multiplication", "(* 2 3 4)", "24"),
    Case("numeric-primitives", "exact-division", "(/ 6 4)", "3/2"),
    Case("numeric-primitives", "unary-rational-division", "(/ 2)", "1/2"),
    Case("numeric-primitives", "rational-addition", "(+ 1/2 1/3)", "5/6"),
    Case("numeric-primitives", "less-than-chain", "(< 1 2 3)", "#t"),
    Case("numeric-primitives", "greater-than-false", "(> 1 2)", "#f"),
    Case("numeric-primitives", "numeric-equality", "(= 2 2 2)", "#t"),
    Case("pairs-and-predicates", "cons", "(cons 1 '(2 3))", "(1 2 3)"),
    Case("pairs-and-predicates", "car", "(car '(1 2))", "1"),
    Case("pairs-and-predicates", "cdr", "(cdr '(1 2))", "(2)"),
    Case("pairs-and-predicates", "list", "(list 1 2 3)", "(1 2 3)"),
    Case("pairs-and-predicates", "null-true", "(null? '())", "#t"),
    Case("pairs-and-predicates", "pair-true", "(pair? '(1))", "#t"),
    Case("pairs-and-predicates", "proper-list", "(list? '(1 2))", "#t"),
    Case("pairs-and-predicates", "improper-pair-not-list", "(list? '(1 . 2))", "#f"),
    Case("pairs-and-predicates", "number-predicate", "(number? 7)", "#t"),
    Case("pairs-and-predicates", "symbol-predicate", "(symbol? 'name)", "#t"),
    Case("closures-and-state", "single-argument-closure", "((lambda (x) x) 7)", "7"),
    Case("closures-and-state", "multiple-arguments", "((lambda (x y) (+ x y)) 2 3)", "5"),
    Case("closures-and-state", "rest-only-parameter", "((lambda args (car args)) 8 9)", "8"),
    Case("closures-and-state", "dotted-rest-parameter",
         "((lambda (x . rest) (car rest)) 8 9 10)", "9"),
    Case("closures-and-state", "lexical-scope",
         "((lambda (x) ((lambda (y) (+ x y)) 4)) 3)", "7"),
    Case("closures-and-state", "multiple-expression-body",
         "((lambda (x) (+ x 1) (* x 2)) 4)", "8"),
    Case("closures-and-state", "definition-and-assignment",
         "(define counter 0)\n(set! counter (+ counter 1))\ncounter", "1"),
    Case("closures-and-state", "recursive-factorial",
         "(define (fact n) (if (= n 0) 1 (* n (fact (- n 1)))))\n(fact 5)", "120"),
    Case("closures-and-state", "closure-captures-state",
         "(define make-counter (lambda (n) (lambda () (set! n (+ n 1)) n)))\n"
         "(define counter (make-counter 0))\n(counter)\n(counter)", "1\n2"),
    Case("closures-and-state", "rest-empty-list",
         "((lambda (x . rest) (null? rest)) 1)", "#t"),
    Case("errors", "call-non-procedure", "(1 2)", "ERROR"),
    Case("errors", "wrong-closure-arity", "((lambda (x) x))", "ERROR"),
    Case("errors", "division-by-zero", "(/ 1 0)", "ERROR"),
    Case("errors", "car-type-error", "(car 1)", "ERROR"),
    Case("errors", "unbound-variable", "missing-name", "ERROR"),
    Case("errors", "numeric-type-error", "(+ 1 #t)", "ERROR"),
    Case("errors", "car-wrong-arity", "(car)", "ERROR"),
    Case("errors", "cdr-type-error", "(cdr '())", "ERROR"),
    Case("errors", "set-unbound-variable", "(set! missing 1)", "ERROR"),
    Case("errors", "malformed-if", "(if #t 1 2 3)", "ERROR"),
]


append_reader_stress_cases()
append_analyzer_stress_cases()
append_evaluator_stress_cases()


INTEGRATION_GROUP_SCORES = {
    "core": 12,
    "closures": 12,
    "numbers": 12,
    "data": 12,
    "logical": 8,
    "macros": 14,
    "derived": 8,
    "errors": 7,
    "combinations": 10,
    "state": 5,
}


DESCRIPTIONS = {
    "reader": """# Reader acceptance tests

Submit the repository that contains your Reader implementation. ACMOJ builds it
with CMake and runs the root-level `code` executable. Each input starts with
`READER`; the remaining text contains multiple Scheme datums read sequentially.
Output every parsed datum using the provided `Datum::write()` representation,
one per line. Invalid Reader input is reported as `ERROR`.

The groups cover atomic values, radix numbers, proper and dotted lists,
abbreviations/comments, and malformed input. This task checks Reader behavior
only; it does not require evaluation.
""",
    "analyzer": """# Analyzer acceptance tests

Submit the repository that contains your Analyzer implementation. ACMOJ builds
it with CMake and runs the root-level `code` executable. Each input starts with
`ANALYZER`; each file contains multiple Scheme expressions analyzed sequentially
in one compile-time environment. Print the root AST kind (`Literal`, `Quote`,
`Variable`, `If`, `Define`, `Set`, `Call`, `Lambda`, or `Sequence`) for a valid
expression, and `ERROR` for an invalid or unbound expression. Combine all
per-expression results in input order, one per line.

The tests inspect AST construction and syntax validation without evaluating the
AST. Primitive names used by the tests are seeded in the compile-time
environment.
""",
    "evaluator": """# Evaluator acceptance tests

Submit the repository that contains your Evaluator implementation. ACMOJ builds
it with CMake and runs the root-level `code` executable. Each input starts with
`EVALUATOR`; the remaining text is one or more Scheme expressions evaluated in
order in a fresh environment. Print each non-void result with Datum's `write()`
representation. Report any Reader, Analyzer, or Evaluator failure as `ERROR`.

This task covers core expression evaluation, primitive procedures, lists,
lexical environments, closures, recursion, mutation, and error behavior. Macro
and derived syntax are tested only by the integration task.
""",
    "integration_core": """# Core Analyzer integration tests

Submit the complete project repository. ACMOJ clones it, runs CMake and Make,
then executes the root-level `code` program. Each input starts with
`INTEGRATION`; the remaining text is evaluated as a multi-expression Scheme
program from a fresh global environment. Expressions share definitions and
state. Print each non-void result in order, and print `ERROR` for a failed
expression while continuing with later expressions when possible.

This 30-point package uses Analyzer core forms only; it does not depend on
Expander, macros, or derived syntax. Every input contains 80–200 lines.
""",
    "integration_extended": """# Extended interpreter integration tests

Submit the complete project repository. ACMOJ clones it, runs CMake and Make,
then executes the root-level `code` program. Each input starts with
`INTEGRATION`; the remaining text is evaluated as a multi-expression Scheme
program from a fresh global environment. Expressions share definitions and
state. Print each non-void result in order, and print `ERROR` for a failed
expression while continuing with later expressions when possible.

This 90-point package exercises Expander syntax-rules, ellipses, hygiene,
`let`, `letrec`, `cond`, combined programs, state, and error recovery. Every
input contains 80–200 lines.
""",
}

INTEGRATION_CORE_GROUP_SCORES = {
    "core": 34,
    "closures": 33,
    "data": 33,
}

INTEGRATION_EXTENDED_GROUP_SCORES = INTEGRATION_GROUP_SCORES


PACKAGE_GROUP_SCORES = {
    "reader": {
        "atoms": 25,
        "radices": 15,
        "compound": 25,
        "abbreviations-comments": 20,
        "malformed": 15,
    },
    "analyzer": {
        "node-kinds": 25,
        "core-and-binding": 20,
        "lambda-and-calls": 20,
        "malformed-forms": 20,
        "lexical-errors": 15,
    },
    "evaluator": {
        "values-and-control": 20,
        "numeric-primitives": 20,
        "pairs-and-predicates": 20,
        "closures-and-state": 20,
        "errors": 20,
    },
}


def parse_integration_cases() -> list[Case]:
    if len(INTEGRATION_CASES) != 120:
        raise RuntimeError(f"Expected 120 integration cases, found {len(INTEGRATION_CASES)}")
    names = [case.name for case in INTEGRATION_CASES]
    if len(names) != len(set(names)):
        raise RuntimeError("Integration case names must be unique")
    for index, case in enumerate(INTEGRATION_CASES, start=1):
        input_line_count = len(case.source.splitlines()) + 1
        if not 80 <= input_line_count <= 200:
            raise RuntimeError(
                f"Integration case {index} has {input_line_count} lines; expected 80-200"
            )
        if index <= 30 and re.search(
            r"\b(?:define-syntax|syntax-rules|let|letrec|cond|and|or)\b",
            case.source,
        ):
            raise RuntimeError(
                f"Integration core case {index} uses syntax outside Analyzer core forms"
            )
    return INTEGRATION_CASES


def remove_old_integration_package() -> None:
    package = OJ / "integration"
    if not package.exists():
        return
    for path in package.iterdir():
        if path.is_file() and (
            path.name == "config.json"
            or path.name == "description.md"
            or (path.suffix in {".in", ".ans"} and path.stem.isdigit())
        ):
            path.unlink()
    package.rmdir()


def write_package(name: str, mode: str, cases: list[Case], group_scores: dict[str, int],
                  time_limit: int) -> None:
    package = OJ / name
    package.mkdir(parents=True, exist_ok=True)
    for path in package.iterdir():
        if path.suffix in {".in", ".ans"} and path.stem.isdigit():
            if int(path.stem) > len(cases):
                path.unlink()
    (package / "description.md").write_text(DESCRIPTIONS[name], encoding="utf-8", newline="\n")

    details = []
    grouped_points: dict[str, list[int]] = {group: [] for group in group_scores}
    for index, case in enumerate(cases, start=1):
        source = case.source
        expected = case.expected
        if mode == "READER":
            reader_stress = (
                f"{nested_list(32)}\n"
                f"({ ' '.join(str(value) for value in range(64)) })\n"
            )
            reader_expected = (
                f"{nested_list(32)}\n"
                f"({ ' '.join(str(value) for value in range(64)) })\n"
            )
            source = reader_stress + source
            expected = reader_expected + expected
        elif mode == "ANALYZER":
            prelude = (
                f"(define {SEQUENCE_PROBE_NAME} 123)\n"
                f"{SEQUENCE_PROBE_NAME}\n"
                f"{nested_additions(32)}\n"
                f"(list {' '.join('1' for _ in range(64))})\n"
            )
            source = prelude + source
            expected = f"Define\nVariable\nCall\nCall\n{expected}"
        elif mode == "EVALUATOR":
            evaluator_stress = (
                f"(define {STRESS_NAME} 10)\n"
                f"(set! {STRESS_NAME} (+ {STRESS_NAME} 5))\n"
                f"{STRESS_NAME}\n"
                "(define __oj_stress_sum "
                "(lambda (n) (if (= n 0) 0 (+ n (__oj_stress_sum (- n 1))))))\n"
                "(__oj_stress_sum 40)\n"
                "(define __oj_stress_pair (cons 1 (cons 2 '())))\n"
                "__oj_stress_pair\n"
                f"(+ {' '.join(str(value) for value in range(1, 97))})\n"
                f"{nested_additions(64)}\n"
            )
            prelude = f"(define {SEQUENCE_PROBE_NAME} 123)\n{SEQUENCE_PROBE_NAME}\n"
            source = prelude + source + "\n" + evaluator_stress
            expected = f"123\n{expected}\n15\n820\n(1 2)\n4656\n64"
        if not source.endswith("\n"):
            source += "\n"
        input_text = f"{mode}\n{source}"
        (package / f"{index}.in").write_text(input_text, encoding="utf-8", newline="\n")
        if not expected.endswith("\n"):
            expected += "\n"
        (package / f"{index}.ans").write_text(expected, encoding="utf-8", newline="\n")
        details.append({
            "ID": index,
            "Dependency": 0,
            "TimeLimit": time_limit,
            "MemoryLimit": 268435456,
            "DiskLimit": 0,
            "FileNumberLimit": 64,
            "ValgrindTestOn": False,
        })
        if case.group not in grouped_points:
            raise RuntimeError(f"Unknown group {case.group!r} in {name}")
        grouped_points[case.group].append(index)

    groups = []
    group_id = 1
    for group_name, score in group_scores.items():
        points = grouped_points[group_name]
        if not points:
            raise RuntimeError(f"Empty group {group_name!r} in {name}")
        groups.append({
            "GroupID": group_id,
            "GroupName": group_name,
            "GroupScore": score,
            "TestPoints": points,
        })
        group_id += 1

    if sum(group_scores.values()) != 100:
        raise RuntimeError(f"Group scores for {name} must sum to 100")
    config = {
        "$schema": SCHEMA,
        "SPJ": 0,
        "CompileTimeLimit": 120000,
        "Details": details,
        "Groups": groups,
    }
    (package / "config.json").write_text(
        json.dumps(config, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
        newline="\n",
    )


def check_packages(executable: Path) -> int:
    total = 0
    failures = []
    for package in sorted(path for path in OJ.iterdir() if path.is_dir()):
        config_path = package / "config.json"
        if not config_path.exists():
            continue
        config = json.loads(config_path.read_text(encoding="utf-8"))
        for detail in config["Details"]:
            index = detail["ID"]
            input_path = package / f"{index}.in"
            answer_path = package / f"{index}.ans"
            process = subprocess.run(
                [str(executable)],
                input=input_path.read_text(encoding="utf-8"),
                text=True,
                capture_output=True,
                check=False,
            )
            total += 1
            actual = process.stdout.rstrip("\r\n")
            expected = answer_path.read_text(encoding="utf-8").rstrip("\r\n")
            if process.returncode != 0 or process.stderr or actual != expected:
                failures.append(
                    (package.name, index, process.returncode, expected, actual, process.stderr)
                )
    for package, index, code, expected, actual, stderr in failures:
        print(
            f"FAIL {package}/{index}: exit={code}, expected={expected!r}, "
            f"actual={actual!r}, stderr={stderr!r}"
        )
    print(f"{total - len(failures)}/{total} OJ cases passed")
    return 1 if failures else 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check-exe", type=Path, help="run the generated tests with this executable")
    args = parser.parse_args()

    integration_cases = parse_integration_cases()
    core_cases = integration_cases[:30]
    extended_cases = integration_cases[30:]
    write_package(
        "integration_core",
        "INTEGRATION",
        core_cases,
        INTEGRATION_CORE_GROUP_SCORES,
        2000,
    )
    write_package(
        "integration_extended",
        "INTEGRATION",
        extended_cases,
        INTEGRATION_EXTENDED_GROUP_SCORES,
        2000,
    )
    remove_old_integration_package()
    print(
        "Generated integration packages: "
        f"{len(core_cases)} core + {len(extended_cases)} extended test points."
    )
    if args.check_exe:
        return check_packages(args.check_exe.resolve())
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
