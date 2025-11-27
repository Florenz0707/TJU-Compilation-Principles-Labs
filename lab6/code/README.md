# LL(1) 语法分析器（C--）说明文档

本项目面向题目给定的 C-- 文法，目标是实现一个基于栈的 LL(1) 预测分析器，并给出 FIRST/FOLLOW 的计算、预测分析表的构造，以及预测分析过程的可视化输出（move/reduction/accept）。项目提供了 src/ 的表驱动 LL(1) 实现与 ref/ 的 Flex/Bison 参考实现（便于对拍与对照）。

---

## 目录结构与文件说明

- scripts/
  - run.bat：一键编译并运行全部测试用例。
    - 当前默认编译 src/ 下的 LL(1) 实现，生成 parser.exe 后，依次运行 tests/*.sy，输出到 tests/*.out，并与 tests/*.ref 比对（Windows `fc`）。
    - 运行结束后保留 *.out 以便排查对拍差异。

- src/
  - lexer.h / lexer.c：手写词法分析器（大小写不敏感）；遇到未识别的单字符会“跳过”（与参考实现保持一致），并打印 move 行。
  - parser.h / parser.c：LL(1) 表驱动预测分析器（显式栈、表驱动、带 panic-mode/ε 回退的容错）。
  - grammar.h / grammar.c：以 C 结构体描述产生式与文法规则；包含若干 LL(1) 友好的改写（见下述“文法改造要点”）。
  - first_follow.h / first_follow.c：FIRST/FOLLOW 迭代计算与存储（二维布尔集，维度为 [NUM_NON_TERMINALS][NUM_TERMINALS]）。
  - state.h / state.c：统一的输出格式（move/reduction/accept/error）与 Token/非终结符名映射。
  - main.c：程序入口（从命令行参数读取文件，驱动 parse）。

- tests/
  - test*.sy：输入样例。
  - test*.ref：期望输出（参考解析过程）。
  - test*.out：运行脚本后生成的本次输出（用于与 .ref 对比）。

- ref/
  - lex.l / parser.y：Flex/Bison 参考实现（LALR），通过语义动作打印与题目一致的过程输出（move/reduction/accept）。
  - lex.yy.c / parser.tab.c / parser.tab.h / main.c：已生成源码，便于直接编译（可用于对拍）。

---

## 构建与运行

1) 一键运行全部用例（推荐）

```bat
scripts\run.bat
```

- 编译 src/ 下 LL(1) 解析器，生成 parser.exe。
- 依次运行 tests/*.sy，输出到 tests/*.out，并用 `fc` 与 tests/*.ref 比对，控制台打印 PASS/FAIL 汇总。
- 运行结束后会清理 parser.exe，但保留 *.out 便于查看差异。

2) 单文件运行（手动）

```bat
gcc -o parser.exe src/main.c src/lexer.c src/parser.c src/grammar.c src/first_follow.c src/state.c -Wno-implicit-function-declaration
parser.exe tests\test1.sy > tests\test1.out
fc tests\test1.out tests\test1.ref
```

---

## 输出格式约定

解析过程中，每一步输出一行，三列以 TAB 分隔：

- 第 1 列：步序号（自增）
- 第 2 列：左侧为当前“栈顶/归约符号名”，右侧 `#` 后为“面向符号/词素”（由词法器 set_face_symbol 设置）
- 第 3 列：动作
  - move：读入一个终结符（关键字/标识符/常量/运算符/界符）
  - reduction：完成一个产生式归约
  - accept：接受（Program#EOF accept）
  - error：出错（Program#<face> error）

说明：
- move 行在词法识别到 Token 时打印；
- reduction 行在应用产生式时打印；
- 为便于与参考输出对齐，state.c 中维护了 Token/非终结符的字符串映射（如 bType、matched/unmatched 等）。

---

## LL(1) 文法改造要点

1) 表达式系列消除左递归 + 链式 prime 因子化
- 典型模式：
  - addExp → mulExp addExp'；addExp' → (+|-) mulExp addExp' | ε
  - mulExp → unaryExp mulExp'；mulExp' → (*|/|%) unaryExp mulExp' | ε
  - relExp → addExp relExp'；relExp' → (<|>|<=|>=) addExp relExp' | ε
  - eqExp → relExp eqExp'；eqExp' → (==|!=) relExp eqExp' | ε
  - lAndExp → eqExp lAndExp'；lAndExp' → && eqExp lAndExp' | ε
  - lOrExp → lAndExp lOrExp'；lOrExp' → || lAndExp lOrExp' | ε
- 入口：exp → lOrExp（覆盖 >=、&&、|| 等高优先级运算）。

2) 声明 / 函数定义消歧（左因子化）
- 顶层：
  - compUnitItem → constDecl
  - compUnitItem → KW_VOID IDENT '(' funcFParams? ')' block
  - compUnitItem → bType IDENT var_or_func_suffix
- bType IDENT 之后：
  - var_or_func_suffix → '(' funcFParams? ')' block         （函数定义）
  - var_or_func_suffix → varDefTail varDefList ';'          （变量声明）

3) 一元与 primary 消歧
- primaryExp → '(' exp ')' | lVal | number
- lVal → IDENT
- IDENT '(' ... ')' 分支归入 unaryExp / stmt_prime，避免与 lVal/primaryExp 冲突。

4) 悬挂 else（dangling else）用 matched/unmatched 处理（语句层消歧）
- stmt → matched | unmatched
- matched → block | IDENT stmt_prime | ';' | 'return' exp_opt ';' | 'if' '(' cond ')' matched 'else' matched
- unmatched → 'if' '(' cond ')' stmt | 'if' '(' cond ')' matched 'else' unmatched
- stmt_prime → '=' exp ';' | '(' funcRParams ')' ';'

---

## FIRST/FOLLOW 的计算

- first_follow.c 中按标准迭代算法计算：
  - FIRST 传播：依次并入产生式体从左向右的 FIRST，遇到不可空立即停止，全部可空则加 ε。
  - FOLLOW 传播：对 A → α B β，将 FIRST(β)\{ε} 并入 FOLLOW(B)；若 β 可空或 β 为空，再将 FOLLOW(A) 并入 FOLLOW(B)。
- 存储维度：first_sets / follow_sets / first_set_has_epsilon = [NUM_NON_TERMINALS][NUM_TERMINALS] / [NUM_NON_TERMINALS][NUM_TERMINALS] / [NUM_NON_TERMINALS]。

---

## 预测分析表（LL(1) 表）的构造与使用

- 构表：对每个 A→α，按 FIRST(α) 与 FOLLOW(A) 规则填入 M[A,a]；若发现同一表项冲突，保留首条并依赖 ε 回退（见下）。
- 使用：表驱动 + 显式栈，表项为 -1 时触发“panic-mode/ε 回退”。

### ε 回退（运行期兜底）
- 若 M[A,a] 为空，但 FIRST(A) 含 ε 且 a∈FOLLOW(A)，则在解析器中弹出 A，当作应用 A→ε 继续（不读入 a）。
- 该策略与标准 LL(1) 等价，只是把 ε 决策放在运行期兜底，有效弥补构表遗漏或 FOLLOW 边界下的空洞，提升健壮性。

---

## 预测分析算法（表驱动 LL(1)）

- 显式栈初始为 [EOF, Program]；循环peek栈顶：
  - 若为终结符且等于 lookahead：pop + move；
  - 若为非终结符：查 M[非终结符, lookahead]；存在则按产生式体逆序入栈并打印 reduction；
  - 若不存在：尝试 ε 回退（FIRST 含 ε 且 lookahead ∈ FOLLOW），否则打印 error 并退出。
- 最终匹配到 EOF 并栈清空时打印 accept（Program#EOF accept）。

---

## 常见问题与注意事项

- 词法大小写不敏感（caseless），VoID/CoNsT 等也会识别为关键字。
- 未识别的单字符（如 '^'、单个 '&'、':'、'?'）会被词法器忽略；这与参考实现的“忽略未知字符”行为一致。
- 若在某些 prime（如 mulExp_prime/addExp_prime）处遇到 '+', '-', ')', ';' 等 FOLLOW 符号，ε 回退会正确触发，避免中断。
- 若需完全对齐参考输出中的提示词（如 stmt#if-else、block#}），可在 state.c 中为特定产生式配置更细粒度的提示字符串。

---

## 里程碑与后续计划

- 已实现：
  - 表驱动 LL(1) 解析（含 FIRST/FOLLOW、预测表、panic-mode/ε 回退）；
  - 顶层与语句层消歧（var_or_func_suffix；matched/unmatched；IDENT 的 stmt_prime）；
  - 统一输出格式与参考对拍；一键批量测试脚本（run.bat）。
- 后续可选：
  - 在构表阶段显式报告冲突（便于持续优化文法与提示词）；
  - 为 reduction 增加“钩子/提示词表”，与参考输出保持完全一致；
  - 增强错误恢复（记录失败点/同步 token，尽量继续解析更多输入）。
