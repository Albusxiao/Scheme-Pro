#!/usr/bin/env python3
"""Run Scheme-Pro .scm cases against an interpreter executable."""

from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent
CASE_DIR = Path(__file__).resolve().parent / "cases"
PROMPT = re.compile(r"scheme> ?")
EXPECTED = re.compile(r"^\s*;\s*EXPECT:\s*(.*?)\s*$", re.MULTILINE)
EXPECTED_ERROR = re.compile(r"^\s*;\s*EXPECT-ERROR:\s*(.*?)\s*$", re.MULTILINE)
EXPECTED_OUTPUT = re.compile(r"^\s*;\s*EXPECT-OUTPUT:\s*(.*?)\s*$", re.MULTILINE)


@dataclass(frozen=True)
class Case:
    group: str
    name: str
    source: str
    expected: str
    is_error: bool = False
    expected_output: str | None = None


def build_cases() -> list[Case]:
    cases: list[Case] = []

    def add(group: str, name: str, source: str, expected: str,
            is_error: bool = False, expected_output: str | None = None) -> None:
        cases.append(Case(group, name, source, expected, is_error, expected_output))

    # 01-10: focused tests, six cases per feature group (60 total).
    group = "01-literals-and-quote"
    for name, source, expected in [
        ("true", "#t", "#t"),
        ("false", "#f", "#f"),
        ("positive-integer", "123", "123"),
        ("negative-integer", "-12", "-12"),
        ("exact-rational", "3/4", "3/4"),
        ("quoted-list", "'(a b)", "(a b)"),
    ]:
        add(group, name, source, expected)

    group = "02-core-forms-and-sequences"
    for name, source, expected in [
        ("if-true", "(if #t 1 2)", "1"),
        ("if-false", "(if #f 1 2)", "2"),
        ("zero-is-true", "(if 0 1 2)", "1"),
        ("begin-last-value", "(begin 1 2 3)", "3"),
        ("begin-definition-assignment",
         "(begin (define x 4) (set! x 5) x)", "5"),
        ("function-definition-shorthand",
         "(begin (define (f x) (+ x 1)) (f 4))", "5"),
    ]:
        add(group, name, source, expected)

    group = "03-lambda-and-closures"
    for name, source, expected, is_error in [
        ("single-argument", "((lambda (x) x) 8)", "8", False),
        ("nested-lexical-scope",
         "((lambda (x) ((lambda (y) (+ x y)) 4)) 3)", "7", False),
        ("captured-mutation",
         "(begin (define make (lambda (x) (lambda () "
         "(begin (set! x (+ x 1)) x)))) "
         "(define c (make 0)) (c) (c))", "2", False),
        ("rest-only-parameter", "((lambda args (car args)) 8 9)", "8", False),
        ("dotted-rest-parameter",
         "((lambda (first . rest) (car rest)) 8 9 10)", "9", False),
        ("wrong-arity", "((lambda (x) x))",
         "Procedure called with the wrong number of arguments", True),
    ]:
        add(group, name, source, expected, is_error)

    group = "04-numeric-primitives"
    for name, source, expected in [
        ("addition", "(+ 1 2 3)", "6"),
        ("unary-subtraction", "(- 5)", "-5"),
        ("binary-subtraction", "(- 10 3 2)", "5"),
        ("multiplication", "(* 2 3 4)", "24"),
        ("exact-division", "(/ 6 4)", "3/2"),
        ("numeric-chain-comparison", "(< 1 2 3)", "#t"),
    ]:
        add(group, name, source, expected)

    group = "05-pairs-lists-and-predicates"
    for name, source, expected in [
        ("cons", "(cons 1 '(2 3))", "(1 2 3)"),
        ("car", "(car '(7 8))", "7"),
        ("cdr", "(cdr '(7 8))", "(8)"),
        ("list", "(list 1 2 3)", "(1 2 3)"),
        ("proper-list-predicate", "(list? '(a b))", "#t"),
        ("pair-predicate", "(pair? '(a))", "#t"),
    ]:
        add(group, name, source, expected)

    group = "06-and-or-short-circuit"
    for name, source, expected in [
        ("and-empty", "(and)", "#t"),
        ("or-empty", "(or)", "#f"),
        ("and-final-value", "(and 1 2 3)", "3"),
        ("or-first-truthy-value", "(or #f 0 3)", "0"),
        ("and-skips-error", "(and #t #f (/ 1 0))", "#f"),
        ("or-skips-error", "(or 17 (/ 1 0))", "17"),
    ]:
        add(group, name, source, expected)

    group = "07-syntax-rules-macros"
    for name, source, expected in [
        ("simple-macro",
         "(define-syntax inc (syntax-rules () ((inc x) (+ x 1))))\n(inc 4)",
         "5"),
        ("ellipsis-template",
         "(define-syntax make-list (syntax-rules () "
         "((make-list x ...) (list x ...))))\n(make-list 1 2 3)",
         "(1 2 3)"),
        ("hygienic-introduced-binding",
         "(define-syntax hygienic (syntax-rules () "
         "((hygienic e) (let ((tmp 1)) e))))\n"
         "(let ((tmp 9)) (hygienic tmp))",
         "9"),
        ("definition-site-reference",
         "(define-syntax add-one (syntax-rules () "
         "((add-one x) (+ x 1))))\n"
         "(let ((+ (lambda (a b) 99))) (add-one 2))",
         "3"),
        ("nested-ellipsis",
         "(define-syntax rows (syntax-rules () "
         "((rows ((x ...) ...)) (list (list x ...) ...))))\n"
         "(rows ((1 2) (3 4)))",
         "((1 2) (3 4))"),
        ("macro-multiple-body",
         "(define-syntax when (syntax-rules () "
         "((when t body ...) (if t (begin body ...) #f))))\n"
         "(when #t 1 2 6)",
         "6"),
    ]:
        add(group, name, source, expected)

    group = "08-derived-syntax"
    for name, source, expected in [
        ("let-single-binding", "(let ((x 5)) (+ x 1))", "6"),
        ("let-multiple-bindings", "(let ((x 2) (y 3)) (+ x y))", "5"),
        ("let-shadowing", "(let ((x 1)) (let ((x 2)) x))", "2"),
        ("letrec-factorial",
         "(letrec ((fact (lambda (n) "
         "(if (= n 0) 1 (* n (fact (- n 1))))))) (fact 5))", "120"),
        ("cond-selects-clause", "(cond ((= 1 2) 10) ((= 2 2) 20) (else 30))", "20"),
        ("cond-test-only-clause", "(cond ((+ 1 1)) (else 9))", "2"),
    ]:
        add(group, name, source, expected)

    group = "09-strings-characters-and-types"
    for name, source, expected in [
        ("string-write", '"hello"', '"hello"'),
        ("character-write", "#\\x", "#\\x"),
        ("symbol-predicate", "(symbol? 'hello)", "#t"),
        ("boolean-predicate", "(boolean? #f)", "#t"),
        ("number-predicate", "(number? 3/2)", "#t"),
        ("not-predicate", "(not #f)", "#t"),
    ]:
        add(group, name, source, expected)

    group = "10-error-categories"
    for name, source, category in [
        ("car-type-error", "(car 1)", "car expects a pair"),
        ("numeric-type-error", "(+ 1 #t)", "Expected a number"),
        ("primitive-arity-error", "(car)", "car: wrong number of arguments"),
        ("unbound-variable", "missing-name", "Unbound variable: missing-name"),
        ("malformed-if", "(if #t 1 2 3)", "if expects two or three operands"),
        ("division-by-zero", "(/ 1 0)", "Division by zero"),
    ]:
        add(group, name, source, category, True)

    # 11: 40 end-to-end combinations of previously tested features.
    group = "11-combination-tests"
    combinations = [
        ("closure-let-and-arithmetic",
         "(let ((offset 3)) ((lambda (x) (+ x offset)) 8))", "11"),
        ("recursive-even-factorial",
         "(letrec ((f (lambda (n) (if (= n 0) 1 (* n (f (- n 1))))))) (f 6))",
         "720"),
        ("begin-closure-mutation",
         "(begin (define make-counter (lambda (n) (lambda () "
         "(begin (set! n (+ n 2)) n)))) "
         "(define counter (make-counter 1)) (counter) (counter))", "5"),
        ("and-with-conditional",
         "(and (> 4 2) (if #t 9 0))", "9"),
        ("or-with-conditional",
         "(or #f (if #f 0 8))", "8"),
        ("and-preserves-last-nonboolean",
         "(and #t '(a b))", "(a b)"),
        ("or-preserves-first-nonboolean",
         "(or #f '(x y) (/ 1 0))", "(x y)"),
        ("nested-and-or",
         "(and (or #f 2) (or #f 7))", "7"),
        ("and-side-effect-order",
         "(begin (define n 0) (and (begin (set! n 1) #t) "
         "(begin (set! n (+ n 1)) n)) n)", "2"),
        ("or-skips-mutation",
         "(begin (define n 0) (or #t (set! n 1)) n)", "0"),
        ("cond-let-and-comparison",
         "(let ((x 4)) (cond ((< x 3) 0) ((= x 4) (+ x 6)) (else 1)))",
         "10"),
        ("letrec-with-and",
         "(letrec ((positive? (lambda (n) (and (> n 0) #t)))) "
         "(positive? 2))", "#t"),
        ("macro-let-and",
         "(define-syntax unless (syntax-rules () "
         "((unless t e) (if t #f e))))\n"
         "(let ((x 8)) (unless #f (+ x 1)))", "9"),
        ("macro-and-short-circuit",
         "(define-syntax guard (syntax-rules () "
         "((guard x e) (and x e))))\n(guard #f (/ 1 0))", "#f"),
        ("macro-or-short-circuit",
         "(define-syntax choose (syntax-rules () "
         "((choose x y) (or x y))))\n(choose 5 (/ 1 0))", "5"),
        ("hygiene-with-logical-form",
         "(define-syntax safe-and (syntax-rules () "
         "((safe-and e ...) (let ((tmp 42)) (and e ...)))))\n"
         "(let ((tmp 8)) (safe-and #t tmp))", "8"),
        ("nested-macro-and-derived-form",
         "(define-syntax twice (syntax-rules () "
         "((twice x) (let ((v x)) (+ v v)))))\n(twice 13)", "26"),
        ("ellipsis-with-rest-list",
         "(define-syntax collect (syntax-rules () "
         "((collect x ...) (list x ...))))\n"
         "(let ((xs (collect 2 4 6))) (car (cdr xs)))", "4"),
        ("nested-ellipsis-map-shape",
         "(define-syntax matrix (syntax-rules () "
         "((matrix ((x ...) ...)) (list (list x ...) ...))))\n"
         "(let ((m (matrix ((1 2) (3 4 5))))) "
         "(car (cdr (car (cdr m)))))", "4"),
        ("rest-parameter-arithmetic",
         "((lambda (x . rest) (+ x (car rest))) 10 7 3)", "17"),
        ("quoted-list-and-predicates",
         "(and (pair? '(a b)) (list? '(a b)))", "#t"),
        ("exact-rational-chain",
         "(+ (/ 1 2) (/ 1 3))", "5/6"),
        ("rational-comparison",
         "(if (< (/ 1 3) (/ 1 2)) 1 0)", "1"),
        ("single-evaluation-cond-test",
         "(begin (define n 0) (cond ((begin (set! n (+ n 1)) n) n)) n)",
         "1"),
        ("cond-arrow-procedure",
         "(cond ((+ 2 3) => (lambda (x) (+ x 4))) (else 0))", "9"),
        ("letrec-mutual-branch",
         "(letrec ((f (lambda (n) (if (= n 0) 0 (+ 1 (f (- n 1))))))) "
         "(f 5))", "5"),
        ("begin-and-or-final",
         "(begin (define x 3) (and (> x 0) (or #f (+ x 5))))", "8"),
        ("set-inside-and",
         "(begin (define x 0) (and (begin (set! x 4) #t) "
         "(begin (set! x (+ x 1)) x)))", "5"),
        ("set-inside-or-skipped",
         "(begin (define x 0) (or 6 (set! x 9)) x)", "0"),
        ("closure-returned-through-or",
         "(let ((f (or #f (lambda (x) (+ x 2))))) (f 5))", "7"),
        ("closure-returned-through-and",
         "((and #t (lambda (x) (* x 3))) 4)", "12"),
        ("lambda-body-sequence-and",
         "((lambda (x) (begin (set! x (+ x 1)) (and x (+ x 2)))) 4)",
         "7"),
        ("list-of-logical-results",
         "(list (and #t 1) (or #f 2) (and #f 3))", "(1 2 #f)"),
        ("macro-comparison-cond",
         "(define-syntax positive (syntax-rules () "
         "((positive x) (> x 0))))\n"
         "(cond ((positive 3) 7) (else 8))", "7"),
        ("macro-template-multiple-repetitions",
         "(define-syntax pair-up (syntax-rules () "
         "((pair-up (a b) ...) (list (cons a b) ...))))\n"
         "(pair-up (1 2) (3 4))", "((1 . 2) (3 . 4))"),
        ("and-list-predicate-with-letrec",
         "(letrec ((valid? (lambda (xs) (and (pair? xs) (list? xs))))) "
         "(valid? '(a b)))", "#t"),
        ("or-fallback-after-false-comparison",
         "(or (< 3 2) (>= 3 3) (/ 1 0))", "#t"),
        ("numeric-list-closure-combination",
         "(let ((xs (list 2 3 4))) "
         "((lambda (a b) (* a b)) (car xs) (car (cdr xs))))", "6"),
        ("macro-generated-begin",
         "(define-syntax sequence (syntax-rules () "
         "((sequence e ...) (begin e ...))))\n"
         "(sequence 1 2 (+ 3 4))", "7"),
        ("all-logical-values",
         "(and (or #f 2) (not #f) (if #t 9 0))", "9"),
    ]
    for name, source, expected in combinations:
        add(group, name, source, expected)

    group = "12-truth-values-and-comparisons"
    for name, source, expected in [
        ("and-false-last", "(and #t 0 #f)", "#f"),
        ("or-all-false", "(or #f #f)", "#f"),
        ("empty-list-is-true", "(if '() 1 2)", "1"),
        ("symbol-is-true", "(if 'symbol 1 2)", "1"),
        ("string-is-true", '(if "" 1 2)', "1"),
        ("not-only-false-is-true", "(not 0)", "#f"),
        ("equality-chain-true", "(= 2 2 2)", "#t"),
        ("equality-chain-false", "(= 2 2 3)", "#f"),
    ]:
        add(group, name, source, expected)

    group = "13-numeric-boundaries"
    for name, source, expected, is_error in [
        ("zero-argument-addition", "(+)", "0", False),
        ("zero-argument-multiplication", "(*)", "1", False),
        ("unary-rational-division", "(/ 2)", "1/2", False),
        ("negative-rational-normalization", "(/ 1 -2)", "-1/2", False),
        ("rational-addition", "(+ 1/2 1/4)", "3/4", False),
        ("rational-subtraction", "(- 3/2 1/2)", "1", False),
        ("rational-multiplication", "(* 2/3 3/4)", "1/2", False),
        ("rational-division", "(/ 2/3 4/5)", "5/6", False),
        ("less-than-false", "(< 2 1)", "#f", False),
        ("greater-than-chain", "(> 5 4 3)", "#t", False),
        ("less-equal-equal", "(<= 4 4)", "#t", False),
        ("greater-equal-false", "(>= 2 3)", "#f", False),
        ("minimum-signed-integer", "-2147483648", "-2147483648", False),
        ("binary-radix-literal", "#b1010", "10", False),
        ("octal-radix-literal", "#o17", "15", False),
        ("hexadecimal-radix-literal", "#xFF", "255", False),
        ("decimal-radix-literal", "#d12", "12", False),
        ("negating-minimum-integer", "(- -2147483648)",
         "Integer result is out of range", True),
        ("positive-integer-out-of-range", "2147483648", "Reader error", True),
        ("negative-integer-out-of-range", "-2147483649", "Reader error", True),
        ("rational-denominator-out-of-range", "1/2147483648", "Reader error", True),
        ("checked-intermediate-overflow",
         "(+ -2147483648/2147483647 -2147483648/2147483647)",
         "Rational result is out of range", True),
    ]:
        add(group, name, source, expected, is_error)

    group = "14-pairs-lists-and-equality"
    for name, source, expected in [
        ("empty-list-construction", "(list)", "()"),
        ("empty-list-predicate", "(null? (list))", "#t"),
        ("empty-list-is-proper-list", "(list? '())", "#t"),
        ("improper-pair-is-not-list", "(list? (cons 1 2))", "#f"),
        ("dotted-pair-write", "(cons 1 2)", "(1 . 2)"),
        ("nested-pair-access", "(car (cdr '(1 2 3)))", "2"),
        ("pair-predicate-on-number", "(pair? 3)", "#f"),
        ("null-predicate-on-pair", "(null? '(a))", "#f"),
        ("eq-same-integer", "(eq? 17 17)", "#t"),
        ("eq-equal-symbols", "(eq? 'same 'same)", "#t"),
    ]:
        add(group, name, source, expected)

    group = "15-lexical-scope-and-state"
    for name, source, expected in [
        ("parallel-let-initializers",
         "(let ((x 10)) (let ((x 1) (y x)) y))", "10"),
        ("let-shadow-does-not-mutate-parent",
         "(begin (define x 5) (let ((x 9)) x) x)", "5"),
        ("set-nearest-shadow",
         "(let ((x 1)) (let ((x 2)) (begin (set! x 3) x)))", "3"),
        ("closure-retains-independent-state",
         "(begin (define make (lambda (x) (lambda () "
         "(begin (set! x (+ x 1)) x)))) "
         "(define a (make 0)) (define b (make 10)) "
         "(a) (b) (+ (a) (b)))", "14"),
        ("zero-argument-closure", "((lambda () 42))", "42"),
        ("lambda-multiple-body",
         "((lambda (x) (set! x (+ x 1)) (set! x (* x 2)) x) 3)", "8"),
        ("rest-empty-list",
         "((lambda (x . rest) (null? rest)) 1)", "#t"),
        ("function-shorthand-multiple-body",
         "(begin (define (f x) (+ x 1) (* x 2)) (f 5))", "10"),
    ]:
        add(group, name, source, expected)

    group = "16-macro-and-cond-edge-cases"
    for name, source, expected in [
        ("zero-count-ellipsis",
         "(define-syntax gather (syntax-rules () "
         "((gather x ...) (list x ...))))\n(gather)", "()"),
        ("dotted-pattern",
         "(define-syntax head-tail (syntax-rules () "
         "((head-tail (x . y)) (quote (x . y)))))\n"
         "(head-tail (a . b))", "(a . b)"),
        ("literal-keyword",
         "(define-syntax choose-key (syntax-rules (key) "
         "((choose-key key value) value) "
         "((choose-key other value) 0)))\n"
         "(choose-key key 8)", "8"),
        ("literal-nonmatch",
         "(define-syntax choose-key (syntax-rules (key) "
         "((choose-key key value) value) "
         "((choose-key other value) 0)))\n"
         "(choose-key nope 8)", "0"),
        ("cond-multi-expression-else", "(cond (#f 1) (else 4 5))", "5"),
        ("cond-else-only", "(cond (else 7))", "7"),
        ("cond-arrow-false-falls-through",
         "(cond ((begin #f) => (lambda (x) 1)) (else 9))", "9"),
        ("cond-test-only-evaluated-once",
         "(begin (define n 0) (cond ((begin (set! n (+ n 1)) n))) n)",
         "1"),
    ]:
        add(group, name, source, expected)

    group = "17-repl-error-recovery"
    for name, source, message, expected_output in [
        ("continues-after-evaluator-error", "(car 1)\n(+ 2 3)",
         "car expects a pair", "5"),
        ("continues-after-analyzer-error", "(if #t 1 2 3)\n6",
         "if expects two or three operands", "6"),
        ("continues-after-unbound-name", "unbound-in-test\n7",
         "Unbound variable: unbound-in-test", "7"),
        ("continues-after-failed-macro",
         "(define-syntax one (syntax-rules () ((one) 1)))\n(one bad)\n8",
         "No syntax-rules pattern matched one:", "8"),
    ]:
        add(group, name, source, message, True, expected_output)

    group = "18-output-primitives"
    for name, source, expected in [
        ("display-string", '(display "hello")', "hello"),
        ("write-number", "(write 17)", "17"),
    ]:
        add(group, name, source, expected)

    if len(cases) != 162:
        raise RuntimeError(f"Internal test matrix error: expected 162 cases, got {len(cases)}")
    return cases


def write_suite(cases: list[Case]) -> None:
    CASE_DIR.mkdir(parents=True, exist_ok=True)
    generated_names = {
        f"{index:03d}-{case.group}-{case.name}.scm"
        for index, case in enumerate(cases, start=1)
    }
    for existing in CASE_DIR.iterdir():
        if (existing.is_file() and
                re.fullmatch(r"\d{3}-.*\.scm", existing.name) and
                existing.name not in generated_names):
            existing.unlink()

    for index, case in enumerate(cases, start=1):
        file_path = CASE_DIR / f"{index:03d}-{case.group}-{case.name}.scm"
        directives = [f"; GROUP: {case.group}", f"; NAME: {case.name}"]
        if case.is_error:
            directives.append(f"; EXPECT-ERROR: {case.expected}")
            if case.expected_output is not None:
                directives.append(f"; EXPECT-OUTPUT: {case.expected_output}")
        else:
            directives.append(f"; EXPECT: {case.expected}")
        file_path.write_text("\n".join(directives) + f"\n{case.source.rstrip()}\n",
                             encoding="utf-8")


def find_executable(explicit: str | None) -> Path:
    if explicit:
        executable = Path(explicit).expanduser().resolve()
        if not executable.is_file():
            raise FileNotFoundError(f"Interpreter executable not found: {executable}")
        return executable

    build_dir = ROOT / "build"
    candidates = []
    if build_dir.is_dir():
        candidates = [
            path for path in build_dir.iterdir()
            if path.is_file()
            and path.name.lower().startswith("scheme")
            and (os.name == "nt" or os.access(path, os.X_OK))
        ]
    if not candidates:
        raise FileNotFoundError(
            f"No executable beginning with 'Scheme' found in {build_dir}; "
            "pass the interpreter path with --exe."
        )
    candidates.sort(key=lambda path: (path.name.lower() != "scheme_int", path.name.lower()))
    return candidates[0]


def read_expectation(path: Path) -> tuple[str | None, str | None, str | None]:
    source = path.read_text(encoding="utf-8")
    match_error = EXPECTED_ERROR.search(source)
    match_output = EXPECTED_OUTPUT.search(source)
    if match_error:
        return "error", match_error.group(1).strip(), (
            match_output.group(1) if match_output else None
        )
    match = EXPECTED.search(source)
    if match:
        return "value", match.group(1), None
    return None, None, None


def run_case(executable: Path, path: Path) -> tuple[bool, str]:
    expectation_kind, expectation, expected_output = read_expectation(path)
    try:
        result = subprocess.run(
            [str(executable)],
            input=path.read_text(encoding="utf-8"),
            text=True,
            capture_output=True,
            timeout=5,
            check=False,
        )
    except subprocess.TimeoutExpired:
        return False, "timed out after 5 seconds"
    except OSError as error:
        return False, f"could not start interpreter: {error}"

    stdout = PROMPT.sub("", result.stdout).strip()
    stderr = result.stderr.strip()
    if expectation_kind is None:
        detail = "\n".join(part for part in (stdout, stderr) if part)
        return result.returncode == 0, detail or f"exit status {result.returncode}"

    if expectation_kind == "value":
        if result.returncode == 0 and not stderr and stdout == expectation:
            return True, stdout
        return False, (
            f"expected stdout {expectation!r}; got {stdout!r}; "
            f"stderr {stderr!r}; exit {result.returncode}"
        )

    if expectation not in stderr:
        return False, f"expected error message containing {expectation!r}; stderr {stderr!r}"
    if expected_output is not None and stdout != expected_output:
        return False, f"expected stdout {expected_output!r}; got {stdout!r}"
    if expected_output is None and stdout:
        return False, f"expected no value output for failing case; stdout {stdout!r}"
    return result.returncode == 0, stderr


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Run Scheme-Pro .scm tests (or supplied Scheme source files)."
    )
    parser.add_argument("--exe", help="interpreter executable; default searches build/Scheme*")
    parser.add_argument("--file", action="append", type=Path,
                        help="run a .scm file (repeatable); EXPECT comments enable assertions")
    parser.add_argument("--generate", action="store_true",
                        help="regenerate the bundled .scm suite")
    args = parser.parse_args()

    cases = build_cases()
    if args.generate or not CASE_DIR.exists() or len(list(CASE_DIR.glob("*.scm"))) != len(cases):
        write_suite(cases)

    try:
        executable = find_executable(args.exe)
    except (FileNotFoundError, OSError) as error:
        print(error, file=sys.stderr)
        return 2

    files = [path.resolve() for path in args.file] if args.file else sorted(CASE_DIR.glob("*.scm"))
    failures = 0
    for path in files:
        if path.suffix.lower() != ".scm" or not path.is_file():
            print(f"FAIL {path}: expected an existing .scm file")
            failures += 1
            continue
        passed, detail = run_case(executable, path)
        label = path.relative_to(CASE_DIR).as_posix() if path.is_relative_to(CASE_DIR) else path.name
        print(f"{'PASS' if passed else 'FAIL'} {label}" +
              (f" — {detail}" if not passed else ""))
        failures += not passed

    print(f"\n{len(files) - failures}/{len(files)} tests passed using {executable}")
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())
