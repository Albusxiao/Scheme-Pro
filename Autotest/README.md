# Reader 与 Analyzer 专项自动测试

本目录包含两套与 `Auto_test/` 整体解释器测试分开的专项验证：

- `Reader/`：40 个数据点。每个数据点把 Scheme 源码写入 `std::istringstream`，经 `Reader::CharStream` 和 `Reader::read_datum` 读取，再调用 Datum 的 `write` 与预期文本比较；另有非法输入检查。
- `Analyzer/`：40 个数据点。每个数据点通过 Reader 读取表达式，再调用 `Analyzer::analyze`，检查 AST 节点类型或非法形式对应的错误类别；不依赖 Evaluator 已实现。

两个 C++ 测试程序直接链接 CMake 的 `SCHEME_LIB`，因此测试的就是项目中的 Reader/Analyzer 实现，而不是启动 REPL 后做间接断言。它们不注册到 CTest，避免和整体单元测试/黑盒测试混在一起。

在仓库根目录运行：

```sh
python3 Autotest/run_tests.py reader
python3 Autotest/run_tests.py analyzer
python3 Autotest/run_tests.py both
```

默认使用 `build/`；其他 CMake 构建目录可通过 `--build-dir` 指定。Reader 的格式化输出断言遵循当前 Datum `write` 行为，字符串转义或字符命名等未实现的规范化不额外假设。
