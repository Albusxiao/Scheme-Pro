# 测试方法

在仓库根目录构建项目并运行 CTest 注册的 C++ 单元测试（包括 Expander、Evaluator 等）以及 Reader/Analyzer 专项测试：

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

运行全部 165 个 Scheme 解释器集成用例：

```sh
python3 test/integration/run_tests.py --exe ./code
```

只运行一个 Scheme 用例时，可以用简短用例名，不必输入完整文件路径：

```sh
python3 test/integration/run_tests.py --exe ./code --case true
```

`--case` 后填写用例名（例如 `test/integration/cases/` 下文件名中的 `true`）；多个用例可以重复传入 `--case`。也可以继续用 `--file` 指定一个或多个 `.scm` 文件。
