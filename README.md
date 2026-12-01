# Scheme Pro
 
> **总分：110 分（代码实现 90 分 + CodeReview 预留 20 分）。**  
> **建议顺序：**Reader → Analyzer → Evaluator → Expander。

本仓库是一个四阶段的 Scheme 解释器项目。你不需要一开始就理解全部代码。Scheme使用R5RS标准子集。请先读本说明，按 Subtask 逐步实现、运行对应测试，并在每个阶段提交可运行的结果。

`student` 分支是课程起始模板：Datum 数据类型、环境数据结构、公开接口、测试及构建结构已经提供，Reader、Analyzer、Evaluator、Expander 的实现任务按下文 Subtask 拆分。`master` 分支包含完成后的解释器实现。两条分支共用这份学习说明；阅读代码时请先确认当前分支。

**建议阅读顺序：**

1. [Preview.md](Preview.md)：解释器与编译器的基本概念、Scheme、S-表达式、宏，以及 AST 的详细说明。
2. 本 README 的 Subtask 1–4：课程实现与测试顺序为 Reader → Analyzer → Evaluator → Expander。
3. [OurScheme.md](OurScheme.md)：按照上述 Subtask 顺序说明项目采用的 R5RS 子集、当前实现语义与边界。

运行时顺序则是 Reader → Expander → Analyzer → Evaluator。宏和派生语法必须先展开，Analyzer 才能检查核心表达式。不要把本项目有限的语言子集当作完整 R5RS；语义问题请查阅对应标准章节，并同时核对 [OurScheme.md](OurScheme.md) 中列出的实现差异。

## 1. 项目要做什么

Scheme 是一种 Lisp 家族的编程语言。程序由表达式组成，过程调用通常写成一对括号，运算符也放在最前面：

```scheme
(+ 2 3)                   ; 5
(if #t 10 20)             ; 10
((lambda (x) (* x x)) 4)  ; 16
```

Scheme 程序的列表语法规则很简单，但解释器需要区分“读到的数据”和“要执行的程序”。例如 `'(a b)` 是一个被引用的数据列表，`(a b)` 则通常表示调用过程 `a`，并把 `b` 作为参数。

**解释器**是一个读取源程序、理解其结构并按语言规则运行程序的软件。本项目将这个过程分成四层：

```text
字符流
  Reader    读取字符，构造 Datum
  Expander  展开宏和派生语法，得到核心语法 Datum
  Analyzer  检查表达式，构造 AST
  Evaluator 执行 AST，维护变量和过程的运行时状态
  REPL      显示结果，继续读取下一条输入
```

虽然程序运行时的顺序是 Reader → Expander → Analyzer → Evaluator，但课程实现顺序将 Expander 放在最后：先让学生完成并理解核心表达式的分析与求值，再用已经具备的核心语法来扩展语言。

## 2. 环境与构建

需要支持 C++23 的编译器和 CMake 4.2 或更新版本。项目虽然面向 C++20 概念入门，但当前构建配置使用 C++23。

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

运行解释器：

```sh
./build/SCHEME_INT
```

运行组件专项测试：

```sh
python3 Autotest/run_tests.py reader
python3 Autotest/run_tests.py analyzer
python3 Autotest/run_tests.py both
```

运行整体 `.scm` 黑盒用例：

```sh
python3 Auto_test/run_tests.py --exe build/SCHEME_INT
```

运行 OJ integration 数据包（核心 30 点、扩展 110 点，以及 20 点尾调用优化压力测试）：

```sh
python3 OJ/generate_packages.py --check-exe build/code
```

生成后分别位于 `OJ/integration_core/`（前 30 点，只用 Analyzer 核心语法，不依赖 Expander）、`OJ/integration_extended/`（原有 90 点覆盖宏、派生形式、组合行为和错误恢复，另有 20 个长篇算法挑战）及 `OJ/integration_optimization/`（20 个深度至少 120,000 的 proper tail-call 压力点），各自含有独立的 `config.json`。算法挑战将多组输入嵌入 Scheme 列表并校验批量计算结果，不依赖运行时 stdin；优化包单点限制为 1 秒和 32 MiB：已验证实现约 4 MiB，而未优化版本在 OJ 实测达到约 227 MiB，因而会被内存限制拦截。`student` 分支的起始模板在完成对应 Subtask 前无法通过全部测试，这是预期状态；`master` 分支用于验证完整实现。不要通过删除或跳过失败用例来获得通过结果。

## 3. 建议先认识的文件

| 文件/目录 | 用途 |
|---|---|
| `include/Datum.h`、`src/Datum.cpp` | Scheme 值在 C++ 中的表示和打印方式 |
| `include/Reader.h`、`src/Reader.cpp` | Reader 接口：把字符流读成 Datum |
| `include/Frame.h`、`src/Frame.cpp` | 编译期名称环境和运行时值环境 |
| `include/Analyzer.h`、`src/Analyzer.cpp` | AST 节点定义、表达式分析和节点求值 |
| `include/Evaluator.h`、`src/Evaluator.cpp` | 运行时过程、primitive、闭包及全局环境 |
| `include/Expander.h`、`src/Expander.cpp` | `let`、`letrec`、`cond` 与 `syntax-rules` 展开 |
| `src/main.cpp`、`src/oj_main.cpp` | 交互式 REPL 与在线评测驱动 |
| `test/` | 项目基础单元测试 |
| `Autotest/` | Reader 与 Analyzer 各 40 个数据点的组件测试 |
| `Auto_test/`、`OJ/integration/` | 面向最终解释器的黑盒与 OJ 集成测试 |

先从 `Datum.h` 开始，理解 `Datum`、`DatumBase` 和 `Datum_Type`。随后查看各头文件中的公开接口，再读测试中的输入和预期结果。测试展示的是“外部行为要求”，不是要求照搬某种内部算法。

### 预计需要编写的代码量

从当前模板完成到作业验收要求，预计需要编写约 **1,500–2,450 行有效代码**。这是估算范围，不是行数指标；正确性、可读性和测试结果比行数重要。下表统计学生需要新增或实质改写的代码，不计注释、空行和已经提供的框架；测试代码另列。

| 文件/模块 | 预计有效代码行数 | 主要工作 |
|---|---:|---|
| `src/Reader.cpp` | 250–350 | token 判断、数字/标识符读取、列表与缩写解析、输入错误处理 |
| `src/Analyzer.cpp` | 250–400 | Datum 结构检查、各 AST 节点求值、词法变量解析和错误分类 |
| `include/Evaluator.h`、`src/Evaluator.cpp` | 400–650 | 自行设计 primitive 与 closure 过程类型、调用约定、环境绑定和基本过程 |
| `src/Expander.cpp` | 450–750 | `let`/`letrec`/`cond` 展开、`syntax-rules` 模式与模板、重复规则及卫生性 |
| 测试文件 | 150–300 | 为新实现补充边界测试、宏卫生性测试和集成测试 |
| **合计** | **1,500–2,450** | 核心实现约 1,350–2,150 行，测试约 150–300 行 |

行数会随内部设计明显变化：例如把 Reader 或宏展开拆成辅助函数/类会增加文件和声明数量，但不代表实现更复杂或质量更高。`src/main.cpp` 已提供 REPL 的连接骨架，预计只需少量适配，不应把它当作从零编写的模块。

## 4. C++ 知识导览

实现过程中会遇到一些基础课程可能尚未系统讲过的 C++ 概念：

- **类继承与虚函数：**不同 Datum 和 AST 节点通过共同基类提供统一接口；程序可以在运行时调用具体类型的行为。
- **`std::shared_ptr`：**Datum、闭包和 AST 子节点会在多个对象之间共享生命周期。理解“共享拥有”及引用计数的基本含义。
- **`std::unique_ptr`：**适合由单一对象独占拥有的资源；Expander 使用它隐藏内部实现。
- **`std::optional`：**表示“可能有一个结果，也可能没有结果”，例如宏定义输入可能只更新宏环境、不产生可求值表达式。
- **`std::variant`：**表示一个值属于若干明确类型中的一种；Reader 的数字解析接口用它区分整数和有理数结果。
- **`std::vector`、`std::pair`、`std::string`：**用于保存表达式序列、Pair 两部分以及 Scheme 名称/文本。
- **输入输出流：**`std::istream` / `std::ostream` 允许 Reader 从不同输入来源读取、Datum 以统一接口打印；`std::istringstream` 适合测试小段输入。
- **异常与 RAII：**异常用于报告阶段错误；RAII 和智能指针帮助资源随对象生命周期自动释放。
- **Lambda 与 `std::function`：**Evaluator 可用可调用对象表示 primitive 的行为。
- **`enum class`：**`Datum_Type` 是一组明确命名的类型标签，避免把值类型混为一谈。

不要求你一次掌握所有细节。遇到陌生类型，先看它在头文件中的声明、它的所有者是谁、函数返回什么，再查看调用点和对应测试。

## 5. Scheme 入门：本项目会用到的语法

### 5.1 基本数据

```scheme
#t                     ; 真
#f                     ; 假
42                     ; 整数
3/4                    ; 有理数
#\a                    ; 字符
"hello"                ; 字符串
name                   ; 符号
()                     ; 空表
'(a b c)               ; 被引用的列表数据
'(a . b)               ; dotted pair 数据
```

符号是 Scheme 中表示名称的数据。它可能出现在变量引用中，也可能作为列表数据的一部分。读入 `name` 只会得到一个符号，并不意味着这个名字已经定义。

### 5.2 表达式与过程

```scheme
(+ 1 2 3)                           ; 调用过程 +
(define greeting "hello")           ; 顶层定义
(set! greeting "hi")                ; 更新已有变量
(lambda (x) (+ x 1))                ; 创建过程
((lambda (x) (+ x 1)) 4)            ; 创建并调用过程
```

普通调用由一个过程位置和零个或多个参数组成。Scheme 过程采用**词法作用域**：变量引用的含义由程序中定义它的位置决定，而不是由过程后来从哪里调用决定。

### 5.3 控制形式、真值与顺序

```scheme
(if test consequent alternative)
(begin expression-1 expression-2 ...)
(and test-1 test-2 ...)
(or test-1 test-2 ...)
```

在 Scheme 中，只有 `#f` 表示假；数字 `0`、空表和其他值都是真。`and`、`or` 按从左到右顺序求值，并可能跳过后面的表达式。`begin` 按顺序执行多个表达式，结果是最后一个表达式的值。

### 5.4 形式参数

```scheme
(lambda (x y) body ...)       ; 固定参数
(lambda (x . rest) body ...)  ; 固定参数加 rest 参数
(lambda args body ...)        ; 所有参数都进入 rest
```

### 5.5 派生语法与宏

`let`、`letrec` 和 `cond` 是更方便的写法，可以由其他基础形式表达。`define-syntax` 配合 `syntax-rules` 允许程序员按模式匹配并改写语法。宏是在表达式求值前进行的语法转换，不是普通过程调用。

## 6. 分阶段实现任务

每个阶段至少完成：阅读接口、实现要求、运行该阶段测试、记录遇到的问题。提交记录应能说明每个阶段从什么状态推进到什么状态。

### Subtask 1 — Reader：字符变成 Datum（20 分）

**目标：**让解释器能从 `std::istream` 读取一个 Scheme datum，并能通过 Datum 的打印接口观察结果。

**需要掌握的 Scheme 内容：**布尔、整数、有理数、字符、字符串、符号；proper list 与 dotted list；注释和 quote 缩写。

**验收范围：**

- 能识别本项目支持的基本字面量与标识符。
- 能读取空表、嵌套表和 dotted list，并拒绝格式不完整的列表。
- 能读取行注释和 `'`、反引号、`,`、`,@` 缩写。
- 遇到非法 token 或不完整输入时能报告 Reader 阶段错误。
- Reader 专项测试目标为 40/40。

**评分：**

| 内容 | 分数 |
|---|---:|
| 布尔、数字和 radix 字面量 | 6 |
| 字符、字符串和符号 | 4 |
| proper/dotted/nested list | 6 |
| 注释与 quote 缩写 | 2 |
| 非法输入处理及 Reader 专项测试 | 2 |
| **小计** | **20** |

### Subtask 2 — Analyzer：Datum 变成 AST（20 分）

**目标：**检查 Reader 产生的数据是否能作为程序表达式，并将支持的表达式表示成 AST。

**需要掌握的 Scheme 内容：**字面量、变量引用、quote、if、begin、define、set!、lambda 和过程调用。

**验收范围：**

- 对支持的核心形式建立相应 AST 节点；不合法的表达式应给出明确 Analyzer 错误。
- 变量名称能够在词法环境中解析；未绑定变量和重复定义能被识别。
- lambda 支持固定参数、rest 参数和多表达式过程体。
- 调用形式保留过程位置与参数表达式，交由 Evaluator 执行。
- 能通过 Analyzer 组件测试；测试重点包括 AST 节点类别、词法名称解析及错误分类。

**评分：**

| 内容 | 分数 |
|---|---:|
| 字面量、quote 与变量分析 | 4 |
| if、begin、define、set! | 6 |
| lambda、参数表和过程调用 | 6 |
| 词法名称解析与非法形式错误 | 4 |
| **小计** | **20** |

### Subtask 3 — Evaluator：运行 AST（30 分）

**目标：**让 AST 在运行时环境中产生 Scheme 值，并实现一组可以编写小程序的基本过程。

**需要掌握的 Scheme 内容：**过程参数、词法作用域与闭包、递归、赋值、真值规则、列表和基本数值运算。

**验收范围：**

- 环境能保存并查找变量值；闭包调用遵从词法作用域。
- 尾位置上的过程调用使用 trampoline，支持恒定 C++ 调用栈空间的自递归、相互递归及宏展开后的尾调用；非尾递归仍按递归深度占用调用栈。
- primitive 和用户定义过程能使用一致的过程调用接口。
- `PrimitiveProcedure` 和 `ClosureProcedure` 的类结构、成员及实现由学生自行设计；模板不提供这两个类的预设设计。
- 支持本项目列出的算术、比较、列表、类型判断和输出过程。
- if、begin、and、or 的返回值、执行顺序和短路行为符合 Scheme 子集约定。
- 过程调用错误、参数数量错误、参数类型错误和数值错误可被报告；错误后 REPL 能继续处理后续输入。
- 最终整体黑盒测试全部通过，不能以跳过测试或针对输出硬编码代替实现。

**评分：**

| 内容 | 分数 |
|---|---:|
| 运行时环境、绑定和赋值 | 6 |
| primitive 调用及过程参数检查（过程类由学生设计） | 6 |
| 闭包、词法作用域、rest 参数和递归（过程类由学生设计） | 8 |
| 数值、比较、Pair/list 与类型过程 | 6 |
| 控制形式语义、错误处理和 REPL 连续运行 | 4 |
| **小计** | **30** |

### Subtask 4 — Expander：宏与派生形式（20 分）

**目标：**在 Analyzer 之前将宏和派生形式转换成 Analyzer 已能处理的核心语法。

**需要掌握的 Scheme 内容：**`define-syntax`、`syntax-rules`、literal、pattern/template、`...`，以及 `let`、`letrec`、`cond` 的常见用法。

**验收范围：**

- 支持本项目要求的顶层 `define-syntax` 和 `syntax-rules` 子集。
- 支持 `let`、`letrec`、`cond` 派生形式。
- 宏定义只允许出现在顶层 definition section；首个普通顶层表达式之后拒绝新的宏定义。
- 宏展开不应因模板引入的名称与调用位置的局部名称相同而意外改变程序含义。
- 能用测试展示普通替换、重复模板和至少一个卫生性案例。

**评分：**

| 内容 | 分数 |
|---|---:|
| let、letrec、cond 展开 | 3 |
| define-syntax 与 syntax-rules 基本规则 | 7 |
| 模式/模板匹配与 literal 处理 | 4 |
| 重复模式/模板与 ellipsis | 4 |
| 宏定义位置限制及卫生性验证 | 2 |
| **小计** | **20** |

### Subtask 5 — CodeReview （20 分）

**合计：代码实现 20 + 20 + 30 + 20 = 90 分；CodeReview 预留 20 分；总分 110 分。**

## 7. 功能边界与测试原则

本作业实现的是一个有明确范围的 Scheme 子集，不要求完整实现 R5RS。当前任务不要求完整数值塔、向量、端口系统、异常处理、模块系统、`case`、`do` 或任意 transformer 程序。

测试数据点是起点。请额外考虑：

- 空列表、单元素列表、嵌套列表和 dotted list。
- 合法输入与相似但非法的输入。
- 最小/最大支持整数、除零、有理数约分等边界。
- lambda 参数数量、重复参数、rest 参数和外层变量捕获。
- 宏重复次数为零、一和多个的情形。
- 宏引入绑定时，调用位置出现同名局部变量的情形。
- 一个表达式报错后，REPL 是否还能运行下一条表达式。

Reader 的专项用例主要核对读入后的 Datum 打印结果；Analyzer 的专项用例核对分析后程序的行为。整体 `Auto_test/` 则从可执行文件外部检查整个解释器。三类测试目的不同，不能相互替代。

## 8. R5RS 参考

本项目以 R5RS 作为 Scheme 语义的主要参考，但仅实现其中一个子集。建议按任务阅读相应章节；以下是章节主题索引，**本 README 对规范内容采用概述，不复制规范原文**：

- [R5RS 在线文本](https://www.schemers.org/Documents/Standards/R5RS/HTML/r5rs.html)
- [R5RS PDF](https://standards.scheme.org/r5rs.pdf)
- **§3.1** 求值模型：值、环境与表达式求值。
- **§4.1** 基本表达式：变量引用、过程调用、`quote`、`lambda`、`if`、赋值和定义。
- **§4.2** 派生表达式：`cond`、`and`、`or`、`let`、`letrec` 等。
- **§4.3** 宏：`syntax-rules` 变换器及其模式/模板形式。
- **§5.2** 程序与定义：顶层定义相关约定。
- **§6.3** 符号、Pair 与列表等数据类型。
- **§6.4** 控制特性：过程调用与控制过程。
- **§6.5–§6.6** 等价谓词和数值运算。

当项目实现范围与完整 R5RS 不同，以本项目明确列出的子集作为作业验收范围；遇到未说明的语义问题，先查相应章节并在提交说明中注明采用的规则。

## 9. 完成标准

最终提交应满足：

1. 项目能从干净构建目录配置并编译。
2. Reader、Analyzer、Evaluator、Expander 的基础测试和专项测试通过。
3. 整体黑盒测试通过；新增测试能体现你处理过的边界情况。
4. REPL 可连续读取多个表达式，定义能在后续输入中使用，错误不会无声伪装成正常结果。
5. 报告中简要说明各阶段完成情况、支持范围、已知限制和测试命令。

鼓励先完成最小可用版本，再逐步扩展。每次只推进一个阶段，保证上游输出稳定后再实现下游功能。
