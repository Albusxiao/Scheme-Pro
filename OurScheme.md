# OurScheme：本项目实现的 R5RS 子集与边界

本文按 README 的 Subtask 顺序说明项目中的 Scheme 行为：Reader → Analyzer → Evaluator → Expander。它是实现说明，不是完整 R5RS 替代品。每一节先给出对应的标准章节和规范要点，再解释项目的行为、示例与边界。

R5RS 官方文本受版权保护。为避免大量转载标准原文，本文使用章节编号、官方链接和中文转述定位规范；需要核对规范措辞时请打开对应原文。**除非明确标注，本文件中的“支持”均表示项目子集行为，不表示所有 R5RS 实现都必须按相同内部方式实现。**

## 参考与阅读方法

- [R5RS HTML 原文](https://www.schemers.org/Documents/Standards/R5RS/HTML/r5rs.html)
- [R5RS PDF](https://standards.scheme.org/r5rs.pdf)
- [README：Subtask 1–4](README.md#6-分阶段实现任务)
- [Preview：AST、解释器阶段和宏概念](Preview.md)

若标准的完整语义与这里列出的项目行为不一致，应把它视为项目限制或已知差异，而不是推断项目已经实现了标准的全部行为。

## 总览：本项目承诺的范围

完整解释器的数据路径为：

```text
字符 -> Reader / Datum -> Expander -> Analyzer / AST -> Evaluator / 值
```

| 阶段 | 本项目关注的能力 | 不应作出的推断 |
|---|---|---|
| Reader | 基本字面量、符号、Pair/list、注释和缩写 | 能读入不代表能够执行 |
| Analyzer | 核心表达式形状、词法名称、参数表和 AST | 有 AST 节点不代表支持任意标准语法 |
| Evaluator | 环境、闭包、控制流、有限 primitive 和精确整数/有理数 | 不是完整数值塔或完整标准库 |
| Expander | `let`、`letrec`、`cond` 与 `syntax-rules` 子集 | 不是任意 transformer，也不是完整宏系统 |

特别需要注意：

```scheme
`(a ,b)    ; Reader 可以构造 quasiquote/unquote 形式
(case x ...) ; 不在当前执行子集内
(do ...)     ; 不在当前执行子集内
```

Reader 接受缩写形式或构造出符号，并不保证 Analyzer、Expander 或 Evaluator 接受它作为可执行程序。

# Subtask 1 — Reader：从字符得到 Datum

## R5RS 对照

主要参考 R5RS **§6.3（其他数据类型）**与 **§7.1.1（词法结构）、§7.1.2（外部表示）、§7.1.3（程序语法）**。这些章节定义注释、标识符、常量、组合形式和数据外部表示。Reader 的任务是依据词法/外部表示把字符流转换为结构化 datum，而不是执行 datum。

## 1.1 布尔、数字和 radix 字面量

项目接受：

```scheme
#t
#f
0
-17
+23
3/4
#b1010
#o17
#d42
#x2a
```

前缀 `#b`、`#o`、`#d`、`#x` 分别选择二、八、十、十六进制。项目数值表示使用 C++ `int` 保存整数，以及一对 `int` 保存有理数的分子/分母；这不是 R5RS 完整数值塔。

边界行为：

- 非法 radix 数字、数字 token 中混入非法字符会报 Reader 错误。
- 有理数分母不能为零。
- 有理数分母按无符号整数部分解析；不要假定 `1/-2` 等写法可用。
- 整数、有理数分子或分母超出实现范围时不能假设可安全表示；应作为错误处理，而不是依赖有符号整数溢出。
- 有理数的约分、运算中间值和最终值是不同的边界。即使输入分子/分母可表示，中间运算也可能超范围。
- `#tfoo` 不是 `#t` 后跟 `foo`；布尔字面量必须在合法 delimiter 处结束。
- `+`、`-` 作为标识符/运算符名称与带符号数字的识别，要由 Reader 的 token 规则决定；不要靠在任意表达式里添加空格来改变 token 内容。

例如，整数 token `12abc` 不应该被静默拆成 `12` 和 `abc`；它是一个完整 token，应被拒绝。

## 1.2 符号和标识符

符号既可作为表达式变量，也可作为普通数据。标识符字符集不是任意 Unicode 字符串；项目使用其 Reader 规则识别 ASCII 字母、数字和 Scheme 常见标点。`+` 和 `-` 是重要的单字符标识符；`...` 为宏重复语法保留并可作为符号读取。

```scheme
alpha
set!
list?
...
'alpha
```

相似拼写要逐个按 token 判断。例如 `alpha.beta` 可作为一个符号；列表中的独立 `.` 有 dotted-tail 意义，不能和符号中的点混为一谈。

错误边界：

- 空 token 不是标识符。
- 不符合首字符/后续字符规则的 token 应拒绝。
- 变量绑定是否存在不是 Reader 能判定的事情。`not-defined` 可以作为符号被读入；后续作为变量表达式时再由 Analyzer 检查。

## 1.3 字符与字符串

字符外部形式采用 `#\` 加一个字符，例如：

```scheme
#\a
#\x
```

当前实现按单字符读取；R5RS 的 `#\space` 等命名字符形式不受支持，也不要假定 Unicode 字素或完整转义形式受支持。若 `#\` 后面没有字符，应报错。

字符串使用双引号。当前 Reader 识别的转义为：

| 输入 | 字符串中的内容 |
|---|---|
| `\n` | 换行 |
| `\t` | 制表符 |
| `\\` | 反斜线 |
| `\"` | 双引号 |

其他反斜线转义属于非法输入。未闭合字符串、转义符后立即 EOF 都必须报错，不应返回半截字符串。

例子：

```scheme
"hello"
"one\n two"
"quote: \""
```

Reader 只负责字符串内容；是否支持完整 R5RS 字符串操作库是另一回事。本项目不提供完整字符串 primitive 集合。

## 1.4 列表、Pair 和 dotted tail

R5RS 中 Pair 是基本复合数据；proper list 是由 Pair 链接并以空表结束的结构。项目支持：

```scheme
()
(a)
(a b c)
(a (b c))
(a . b)
(a b . c)
(a . (b . c))
```

以下边界必须区分：

```scheme
(alpha.beta)       ; 一个符号元素
(alpha . beta)     ; 两段 Pair 结构，beta 是尾部
(alpha . (beta))   ; 尾部是一个列表
```

dotted list 中的点必须位于列表元素边界。点前必须已有至少一个元素，点后必须恰有一个 datum，之后只能关闭当前列表：

```scheme
(. a)              ; 错：点前没有元素
(a .)              ; 错：点后没有 datum
(a . b c)          ; 错：点后又多出一个元素
(a . b . c)        ; 错：一个列表不能有两个 dotted-tail 分隔点
(.alpha)           ; 不表示 dotted pair；若符号规则不允许则报错
```

Reader 产生 Pair，不负责断言它是不是 proper list。比如 `(a . b)` 是合法 Pair datum；后续 `list?` 可将它判断为非 proper list。

## 1.5 空白、注释和多 datum 输入

空格、换行、制表符等 whitespace 用于分隔 token，不改变 datum 的语义。分号 `;` 开始行注释，直到换行或输入结束：

```scheme
; 顶层注释
(a ; 列表中的注释
 b)
```

一个字符流可以包含多个 datum，Reader 每次读取一个；顶层驱动循环继续读取直到 EOF。列表内部也要跳过注释和空白。

需要重点测试的 Reader 边界：

- 文件开头、表达式之间和列表内部的空白。
- 空行、连续注释、EOF 前无换行的注释。
- `;`、括号、引号出现在字符串中时不应误当作语法分隔符。
- CRLF/LF 输入以及连续多个顶层 datum。
- 读取一个错误 datum 后，驱动如何确定丢弃范围；是否能恢复取决于输入边界，不应假设每个错误都能无损恢复。

## 1.6 Quote 类缩写

Reader 支持把缩写转换为显式列表形状：

```scheme
'x       ; (quote x)
`x       ; (quasiquote x)
,x       ; (unquote x)
,@x      ; (unquote-splicing x)
```

这些形式是 Reader 的结构转换。quote (`'`) 对应的 `quote` 表达式由核心 Analyzer 处理；读取器认识反引号和逗号，**不意味着**完整 quasiquote 求值已经实现。

# Subtask 2 — Analyzer：检查表达式并生成 AST

## R5RS 对照

主要参考 **§3.1（变量、语法关键字和环境）**、**§4.1（基本表达式）**及 **§5.2（程序和定义）**。Analyzer 的工作是把 Reader datum 放入程序语境解释：哪个列表是调用、哪个是特殊形式、变量绑定在哪个词法位置，以及形式参数是否有效。

## 2.1 表达式 Datum 与 AST

同一个列表形状可能是调用，也可能是特殊形式或数据：

```scheme
(+ 2 3)        ; Call AST
'(+ 2 3)       ; Quote AST，内容不分析为加法
(if #t 1 2)    ; If AST
```

Analyzer 通常先检查 Pair/list 形状和关键字，再递归分析子表达式。非法形式应在此阶段拒绝，而不是让 Evaluator 猜测其意图。

项目 AST 的核心节点包括：

- `LiteralNode`、`QuoteNode`、`VariableNode`
- `IfNode`、`DefNode`、`SetNode`
- `LambdaNode`、`CallNode`、`SequenceNode`

各节点含义和运行方式详见 [Preview.md 的 AST 章节](Preview.md#7-ast-详解)。

## 2.2 变量引用和词法作用域

变量引用需要能解析到编译期环境中的绑定。局部环境逐层嵌套，内层同名绑定遮蔽外层绑定：

```scheme
(define x 10)
((lambda (x) x) 20)  ; 局部 x
x                    ; 顶层 x 仍是 10
```

未绑定变量会在分析阶段报错。词法解析与运行时值查找是两个相关但不同的操作：Analyzer 确定引用的绑定，Evaluator 从相应运行时环境取得值。

边界：

- `set!` 修改已解析到的绑定，不会创建变量。
- lambda 参数名称在其过程体中形成新绑定。
- 重复参数（包括 fixed/rest 名称冲突）应被拒绝。
- 名称在内部环境中的遮蔽不等于重复定义同一层绑定。

## 2.3 核心表达式

| 形式 | Analyzer 检查重点 | 例子 |
|---|---|---|
| 常量 | datum 类型属于可作为表达式常量的类型 | `42`、`#t`、`"hi"` |
| `quote` | 必须有且只有一个 datum 参数 | `(quote (a b))` |
| 变量 | 必须解析到已知词法绑定 | `counter` |
| `if` | 一个条件、一个 consequent、可选一个 alternative | `(if test yes no)` |
| `begin` | 表达式序列满足项目要求 | `(begin e1 e2)` |
| `define` | 合法定义目标与初始化式 | `(define x 10)` |
| `set!` | 合法变量名和一个赋值表达式，绑定须存在 | `(set! x 11)` |
| `lambda` | 参数表合法且有过程体 | `(lambda (x) (+ x 1))` |
| 调用 | 将 operator 与每个 operand 递归分析 | `(f e1 e2)` |

可选 alternative 的 `if` 在 R5RS 中是允许的。若条件为假且省略 alternative，项目用 Void/无可打印结果表示该路径；不要将其和 `#f` 混淆。

错误形状示例：

```scheme
(quote a b)          ; quote 参数过多
(if #t 1 2 3)       ; if 参数过多
(begin)              ; 空 begin 不符合项目约束
(lambda (x x) x)     ; 重复参数
(lambda () )         ; 没有过程体
(set! missing 1)     ; 若 missing 未绑定则失败
```

## 2.4 定义与过程调用

项目支持顶层变量定义和函数定义简写：

```scheme
(define answer 42)
(define (square x) (* x x))
```

函数定义简写可转换为“绑定一个 lambda”的等价结构。调用形式本身可使用计算得到的过程：

```scheme
((if #t + -) 3 4)
```

Analyzer 检查表达式结构和名称；过程值是否可调用、primitive 参数类型是否正确，属于运行时检查。

`define` 只允许在顶层。新顶层名称在分析初始化表达式前预留，因此可以定义直接递归过程；若初始化分析失败，预留名称会回滚。尚未出现的未来顶层定义不会自动预声明，所以在它定义之前分析对该名称的引用会失败。重复定义同一全局名称也会失败。

## 2.5 `and`、`or`、`begin`

虽然 R5RS 将这些形式列于 §4.2 派生表达式，本项目的 `begin` 由 `SequenceNode` 表示；`and`、`or` 则由 Expander 展开为核心条件表达式，并不是 Analyzer AST 的独立节点。

```scheme
(begin (define x 1) (set! x (+ x 1)) x)
(and #t 7)      ; 返回 7，不强制转成 #t
(or #f 'ready)  ; 返回 ready
(and)           ; #t
(or)            ; #f
```

Analyzer 为 `begin` 创建 `SequenceNode`；`and` 和 `or` 经 Expander 转换后由条件表达式实现。短路、顺序和结果值由展开结构与 Evaluator 共同保证。

# Subtask 3 — Evaluator：在环境中求值 AST

## R5RS 对照

主要参考 **§3.1（环境与求值）**、**§3.5（proper tail recursion）**、**§4.1（基本表达式）**、**§6.3（数据类型）**、**§6.4（控制特性）**、**§6.5（等价谓词）**与 **§6.6（数值）**。Evaluator 的工作是把 AST 转换为值，并产生定义、赋值、输出等副作用。

## 3.1 真值、分支和表达式结果

Scheme 中只有 `#f` 是假；`0`、空表、字符串和其他值都是真：

```scheme
(if 0 'yes 'no)      ; yes
(if '() 'yes 'no)    ; yes
(if #f 'yes 'no)     ; no
```

`if` 只求值被选择的分支。`begin` 从左到右执行，返回最后一个表达式的结果。`and` 和 `or` 从左到右短路，并返回决定结果的原始值。

错误行为：

```scheme
(and #f (/ 1 0))  ; 不会执行除法
(or 0 (/ 1 0))    ; 0 为真，后续除法不执行
```

顶层定义、赋值等产生 Void 的表达式不会打印 Scheme 值。Void 不是 `#f`，也不等于空列表。

## 3.2 环境、闭包和递归

过程调用会创建参数环境。闭包捕获其定义时的词法环境，因此可以引用外层参数并保留可变状态：

```scheme
(define make-counter
  (lambda (n)
    (lambda ()
      (set! n (+ n 1))
      n)))
(define c (make-counter 0))
(c) ; 1
(c) ; 2
```

两个独立的 `make-counter` 调用持有不同的 `n`；同一闭包的重复调用共享自己的 `n`。递归过程通过可见的外层绑定调用自身。

项目对尾位置的闭包调用使用显式 trampoline 执行，因此尾递归和相互尾递归不会随着调用次数持续增加 C++ 调用栈。例如：

```scheme
(define loop
  (lambda (n)
    (if (= n 0)
        'done
        (begin (set! n (- n 1))
               (loop n)))))
(loop 100000)
```

`if` 的被选分支和 `begin` 的最后一个表达式会继承尾位置；过程体最后一个表达式也处于尾位置。条件、过程位置、参数以及中间表达式不是尾位置。非尾递归（例如 `(+ n (loop (- n 1)))`）仍需等待子调用返回，因此仍按递归深度占用调用栈。派生形式先经过宏展开，展开后落入上述尾位置规则的核心表达式同样受优化。

项目的运行时环境和编译期环境需保持对应关系。新增变量或宏引入别名时，如果只更新其中一侧，变量访问可能出现“分析通过但运行时找不到值”或相反的错误。

## 3.3 参数列表和 arity

支持以下 lambda 参数形状：

```scheme
(lambda (x y) body ...)       ; 固定 arity
(lambda (x . rest) body ...)  ; 至少一个，额外参数进入 rest
(lambda args body ...)        ; 所有参数进入 rest
```

例如：

```scheme
((lambda (x . rest) rest) 1 2 3) ; (2 3)
((lambda args args) 1 2)         ; (1 2)
```

参数数量不足、固定参数过多、primitive arity 错误都应报告。不同 primitive 可以有不同的允许参数数量；不能假定所有过程都是固定二元。

## 3.4 Pair/list 与内建过程

当前全局环境提供的主要过程包括：

| 类别 | 名称 |
|---|---|
| 算术 | `+`、`-`、`*`、`/` |
| 比较 | `=`、`<`、`>`、`<=`、`>=` |
| Pair/list | `cons`、`car`、`cdr`、`list` |
| 谓词 | `pair?`、`null?`、`list?`、`not`、`boolean?`、`number?`、`symbol?`、`eq?` |
| 输出 | `display`、`write`、`newline` |

Pair 和 proper list 的区别：

```scheme
(pair? '(a . b)) ; #t
(list? '(a . b)) ; #f
(list? '(a b))   ; #t
```

`car`、`cdr` 需要 Pair 参数；空列表不是 Pair。错误类型或错误 arity 应报运行时错误。

## 3.5 数值范围和精确运算

实现以整数和精确有理数为主，不提供完整 R5RS 数值塔（如完整的 exact/inexact、实数、复数、特殊数值语义）。Reader 和 Datum 使用 32 位 C++ `int` 范围约束输入/最终结果；运算及比较的分子分母交叉乘积使用 `int64_t`，但没有每个中间乘法的溢出检查。大整数边界输入必须谨慎：不能把超过 `int64_t` 中间范围的乘积作为可靠测试预期。

示例：

```scheme
(+ 1/2 1/3)  ; 5/6
(/ 6 4)      ; 3/2
(* 3/7 14/9) ; 2/3
```

有理数通常按最大公约数约分；分母为 1 时结果可表现为整数。测试数值时要分别覆盖：

- 负数与正数、有理数符号归一化。
- 分母为零。
- 整数边界和分子/分母边界。
- 有理数约分前后的范围，以及交叉乘积中间值是否仍适合 `int64_t`。
- 运算中间结果的范围，而不仅是最终结果。
- 比较链含一个、两个和多个操作数。
- 一元减法/除法及零参数可变 arity 运算（仅在项目明确支持时使用）。

数值超范围或除零必须显式报错。C++ 有符号整数溢出不是一种可依赖的 Scheme 结果。

## 3.6 `eq?` 和身份

R5RS 的等价谓词有不同强度；`eq?` 不能普遍当作结构相等。项目对整数/布尔值按值比较，其他值主要按内部共享对象身份比较，因此：

- 不应用 `eq?` 判断两个内容相同但分别构造的字符串是否相等。
- 不应据此推断两个独立构造的 Pair 一定相等。
- 符号表示的身份行为取决于 Reader/Datum 实现，测试不要将其泛化到所有对象类型。
- 若需求是数值比较，应使用 `=`；若需求是列表结构相等，则当前 primitive 列表未提供完整的 `equal?`。

## 3.7 输出与错误恢复

REPL 对非 Void 值调用 Datum 的 `write` 表示并输出换行。`display` 和 `write` 不是同义词：前者用于人类可读内容，后者用于保留可读的 Scheme 外部表示；`newline` 输出换行。

REPL 在表达式级别捕获展开、分析和求值异常并继续后续输入。Reader 错误后的恢复依赖当前字符流能否可靠跳到下一 datum；不能保证对每一种不完整列表或字符串都能精准同步。

OJ 驱动会把错误输出规范化为 `ERROR`，测试应将成功结果、错误结果和后续表达式是否继续处理都纳入预期。

# Subtask 4 — Expander：派生形式和语法规则

## R5RS 对照

主要参考 **§4.2（派生表达式）**、**§4.3（宏）**与 **§5.2（顶层定义）**。R5RS 的 derived expressions 允许以更方便的形式表达核心语法；`syntax-rules` 则使用模式和模板描述语法转换。

## 4.1 `let`

普通 `let` 建立一组局部绑定，初始化式在新绑定生效前求值，形式可理解为匿名过程调用：

```scheme
(let ((x 2)
      (y 3))
  (+ x y))
```

它与下面的基本结构类似：

```scheme
((lambda (x y) (+ x y)) 2 3)
```

注意多个初始化式的作用域：普通 `let` 的初始化表达式不能引用同一组新绑定中的其他名称。是否保证初始化式求值顺序要遵循标准/项目明确语义，避免在多个初始化式间依赖副作用顺序。

本项目支持普通 `let`，不应推断支持所有命名 `let` 变体。

## 4.2 `letrec`

`letrec` 用于定义相互递归过程：

```scheme
(letrec ((even? (lambda (n)
                  (if (= n 0) #t (odd? (- n 1)))))
         (odd? (lambda (n)
                 (if (= n 0) #f (even? (- n 1))))))
  (even? 10))
```

递归过程体需要在所有名字已建立后调用。项目通过占位绑定和后续赋值来实现这种效果；当前占位初值为 `#f`，因此它不是完整 R5RS 对未初始化递归绑定的错误语义。

安全使用建议：只在 `letrec` 初始化式中创建 lambda/过程，不要在初始化阶段立即读取另一个尚未初始化的变量。

## 4.3 `cond`

项目支持普通分支、`else`、test-only 分支和 `=>` 接收过程的分支：

```scheme
(cond ((> x 0) 'positive)
      ((= x 0))
      (else 'negative))
```

test-only 分支在测试为真时返回测试值。`=>` 分支把真测试值交给接收过程；测试表达式不能为了构造展开结果而求值多次。`else` 只能出现在有效的最后分支位置。分支缺少必要表达式、`else` 后有分支、无匹配且无 `else` 等情况应分别检查。

```scheme
(cond ((= 2 2)))                ; test-only，结果为真测试值
(cond ((> x 0) => handle))      ; 将测试值传给 handle
(cond ((= x 0) 'zero)
      (else 'other))
```

## 4.4 `define-syntax` / `syntax-rules`

宏定义使用 `syntax-rules` 的 literal 列表、一个或多个规则、模式与模板：

```scheme
(define-syntax identity
  (syntax-rules ()
    ((identity expression) expression)))

(identity (+ 20 22))
```

### 模式边界

- `_` 可作为不捕获输入内容的通配位置。
- 模式变量捕获一个语法片段；同一规则中重复使用时必须满足匹配约束。
- literal 标识符用来匹配语法关键字，不应简单理解为普通字符串比较。
- 列表、嵌套列表和 dotted-tail 模式需要分别覆盖。
- 一个宏可以有多条规则；选择规则的先后和匹配失败行为必须验证。

### Ellipsis 边界

```scheme
(define-syntax make-list
  (syntax-rules ()
    ((make-list item ...)
     (list item ...))))
```

`...` 表示对匹配元素重复模板片段。至少要测试零次、一次、多次、嵌套两层、dotted pattern 和模板中不同重复变量路径。模板引用重复变量时，必须处于对应的 ellipsis 深度。

### 宏定义位置

项目把用户 `define-syntax` 限制在顶层 definition section：在顶层普通表达式开始前可定义宏；首个普通表达式后，再出现自定义宏定义会被拒绝。宏定义本身不产生普通运行时值。

### 卫生性与当前限制

宏模板引入的标识符会被转换成内部唯一名称，以减少与调用位置局部变量意外冲突；模板自由标识符通过定义侧 alias 解析。这是实现卫生性的机制之一。

但项目的 literal 名称匹配目前按符号名，而非完整的词法绑定身份比较。因此不要把它描述为完整 R5RS hygienic macro 系统。碰到同名但来自不同词法绑定的 literal 时，当前实现可能与标准要求不同。宏展开后还需检查错误源位置、递归展开和 alias 环境的一致性。

# 明确不支持或不应假设的语义

以下内容不是当前项目完整实现承诺的一部分：

- 完整 R5RS 数值塔、向量、完整字符串/字符/端口库。
- `quasiquote` 的完整执行语义（即使 Reader 可读取缩写）。
- `case`、`do`、模块、动态加载、完整异常系统和完整标准过程库。
- 任意 transformer 程序、`syntax-case` 或完整的宏绑定身份语义。
- 内部定义的全部标准化行为。
- `let*`、命名 `let` 等未明确列入项目功能范围的 derived form。
- 所有 R5RS 对未初始化 `letrec` 变量、连续参数、端口、数值边界的规定。

应把这些限制作为测试和用户程序设计的约束，而不是通过猜测某个标准 Scheme 会支持来推断项目也支持。

# 推荐的边界测试清单

| 区域 | 合法边界 | 非法/风险边界 |
|---|---|---|
| Reader | 多种空白、注释、嵌套/空列表、proper 与 dotted list | 点前无元素、点后无 datum/多 datum、未闭合字符串/列表 |
| 数字 | 各 radix、有符号数、约分、精确比较 | radix 非法数字、分母零、int 边界和中间溢出 |
| Analyzer | 每种节点、可选 if alternative、rest 参数、词法遮蔽 | 未绑定名、重复参数、错误 arity 的语法形状、非法 dotted formals |
| Evaluator | false-only 真值、短路、副作用顺序、闭包独立状态 | 参数数/类型错误、非过程调用、Pair 操作非 Pair |
| Expander | let/letrec/cond 各分支、多个规则、重复零/一/多次 | ellipsis 深度错配、非法 else 顺序、宏定义区关闭、literal 同名绑定 |
| 整体驱动 | 多表达式共享状态、错误后继续、空输入 | Reader 错误恢复、stdout/stderr 格式、Void 是否打印 |

## 项目测试入口

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Reader/Analyzer 自动测试和整体 `.scm` 黑盒测试命令见 [README.md](README.md)。每个错误测试都应检查“错误发生后下一条有效输入是否还能执行”，而不是只检查错误消息是否出现。

## R5RS 章节索引

| 主题 | R5RS 章节 |
|---|---|
| 标识符、数字、注释与词法构造 | §7.1.1 |
| 字面量和 Pair/list 外部表示 | §6.3、§7.1.2 |
| Scheme 程序与定义 | §5.2、§7.1.3 |
| 基本表达式、quote、if、lambda、set!/define | §4.1 |
| `cond`、`and`、`or`、`let`、`letrec` | §4.2 |
| `syntax-rules` 模式与模板 | §4.3 |
| 过程调用和控制特性 | §6.4 |
| 等价谓词 | §6.5 |
| 数值运算 | §6.6 |
