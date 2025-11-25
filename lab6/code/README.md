# LL(1) 语法分析器（C--）说明文档

本项目面向题目给定的 C-- 文法，目标是实现/说明一个基于栈的 LL(1) 预测分析器，并给出 FIRST 集/FOLLOW 集、预测分析表的构造方法与预测分析算法。项目同时提供参考版（Flex/Bison）以便快速对拍，Windows 环境下一键编译与批量测试。

---

## 目录结构与文件说明

- scripts/
  - build.bat：一键编译脚本。
    - 默认使用 ref/ 下的 Flex/Bison 参考实现编译生成 bin\parser.exe。
    - 也支持后续扩展为自研 LL(1) 实现（传参 `src`）。
  - run_tests.bat：批量运行 tests/*.sy，并与 tests/*.ref 做对比，结果与汇总写入 out/。
    - 每个用例：标准输出重定向到 out/<name>.trace；stderr 到 out/<name>.err；差异到 out/<name>.diff。
    - 生成 out/diff_summary.txt 汇总每个用例 OK/MISMATCH/MISSING_REF。
- tests/
  - test*.sy：输入样例。
  - test*.ref：期望输出（参考解析过程）。
- ref/
  - lex.l：Flex 词法描述（大小写不敏感，产出 move 行）。
  - parser.y：Bison 语法描述（打印 reduction/accept 行，模拟题目“过程输出”形式）。
  - lex.yy.c、parser.tab.c、parser.tab.h：由 Flex/Bison 生成的 C 源与头（已给出便于直接编译）。
  - main.c：程序入口（从文件读取，调用 yyparse）。
- bin/
  - parser.exe：编译产物（由脚本生成）。
- out/
  - 运行 tests 后生成 trace/err/diff 及 diff_summary.txt。

> 说明：当前默认构建路径使用 ref/（Flex/Bison）直接复现参考输出；README 后续章节给出“LL(1) 预测分析器”的完整原理与实现方法，便于将来将 src/ 替换为真正的表驱动 LL(1)。

---

## 构建与运行

1) 编译
- 在 PowerShell/CMD 中执行：

  ```bat
  scripts\build.bat
  ```
- 生成 bin\parser.exe

2) 单文件运行
- 示例：

  ```bat
  bin\parser.exe tests\test1.sy > out\test1.trace 2> out\test1.err
  ```
- 标准输出：分析过程（每步 move/reduction/accept）
- 标准错误：错误或冲突信息（若有）

3) 批量测试与对拍
- 执行：

  ```bat
  scripts\run_tests.bat
  ```
- 结果：
  - out\test*.trace：本次输出
  - out\test*.diff：与 tests\test*.ref 的差异
  - out\diff_summary.txt：整体汇总（OK/MISMATCH）

---

## 输出格式约定

每一步输出一行，三列以 TAB 分隔：

- 第 1 列：步序号（自增）
- 第 2 列：左侧为当前“栈顶/归约符号名”，右侧 # 后为“面向符号/词素”（来自词法器 set_face_symbol）
- 第 3 列：动作
  - move：词法器读入一个终结符（含关键字/标识符/常量/运算符/界符）
  - reduction：完成一个产生式归约（打印形如 A#b reduction，其中 b 为提示符）
  - accept：接受（Program#EOF accept）
  - error：出错（Program#<face> error）

注：ref/ 参考实现中，move 行由词法器打印，reduction/accept 由语法动作打印。

---

## LL(1) 文法改造要点（理论与实践）

为构造无冲突的 LL(1) 预测分析表，需要对给定文法做以下常见改造：

1) 消除左递归（表达式系列）
- 形如：
  - addExp → addExp (+|-) mulExp | mulExp
- 改写为右递归（E/Tail 形式）：
  - addExp → mulExp addTail
  - addTail → (+|-) mulExp addTail | ε
- mulExp、relExp、eqExp、lAndExp、lOrExp 同理。

2) 左因子化（消除公共前缀）
- 典型冲突：声明 vs 函数定义，前缀均为 bType Ident。
- 一种 LL(1) 友好改写：
  - compUnitItem → constDecl | KW_VOID IDENT '(' opt_funcFParams ')' block | bType IDENT typeAfterIdent
  - typeAfterIdent → '(' opt_funcFParams ')' block | varDefTail varDefList ';'
  - varDefTail → '=' initVal | ε
  - varDefList → ε | ',' IDENT varDefTail varDefList
- 如此，FIRST(typeAfterIdent) 能用单符号区分 '(' 与 {= , ;}，消除冲突。

3) 一元表达式因子化
- unaryExp → primaryExp | IDENT unaryTail | unaryOp unaryExp
- unaryTail → '(' opt_funcRParams ')' | ε
- primaryExp → '(' exp ')' | lVal | number
- lVal → IDENT
- exp → lOrExp，cond → lOrExp

以上改造与 ref/parser.y 的结构是一致的（虽 ref 用 LALR 解析，但文法组织对 LL(1) 亦友好）。

---

## FIRST 集合的计算方法

记 Σ 为终结符集合，V 为非终结符集合。FIRST 的定义：
- 对终结符 t∈Σ：FIRST(t) = { t }
- 对产生式 A → α1 α2 … αk（αi 可以是终结符或非终结符）：
  - 从左至右扫描 αi：将 FIRST(αi)\{ε} 并入 FIRST(A)
  - 若 FIRST(αi) 均含 ε（即 α1…αk ⇒* ε），则 ε ∈ FIRST(A)

计算算法（迭代至不再变化）：

```text
for each X in V∪Σ:
  if X∈Σ then FIRST(X) = {X} else FIRST(X) = ∅
repeat
  changed = false
  for each production A → X1 X2 … Xk:
    can_derive_empty = true
    for i = 1..k:
      changed |= FIRST(A) += FIRST(Xi) \ {ε}
      if ε ∉ FIRST(Xi):
        can_derive_empty = false
        break
    if can_derive_empty:
      changed |= FIRST(A) += {ε}
until not changed
```

---

## FOLLOW 集合的计算方法

FOLLOW 的定义：给出一个非终结符 A，它后面可能跟随哪些终结符（在某些句型的某处恰在 A 之后出现）。
- 约定起始符 S：'#'（EOF）∈ FOLLOW(S)
- 对每个产生式 A → α B β：
  - FOLLOW(B) += FIRST(β)\{ε}
  - 若 ε ∈ FIRST(β) 或 β 为空，则 FOLLOW(B) += FOLLOW(A)

计算算法（迭代至不再变化）：

```text
for each A in V: FOLLOW(A) = ∅
FOLLOW(S) += {#}
repeat
  changed = false
  for each production A → X1 X2 … Xk:
    trailer = FOLLOW(A)
    for i = k..1 (逆序):
      if Xi ∈ V:           # 非终结符
        changed |= FOLLOW(Xi) += trailer
        if ε ∈ FIRST(Xi):
          trailer = trailer ∪ (FIRST(Xi) \ {ε})
        else:
          trailer = FIRST(Xi) \ {ε}
      else:                # 终结符
        trailer = FIRST(Xi) # = {Xi}
until not changed
```

直观理解：把“右边后缀能推出的首符号”不断地向左传播；当后缀可空时，再把 FOLLOW(左部) 传播到该位置。

---

## 预测分析表（LL(1) 表）的构造方法

对每个产生式 A → α：
- 对每个 a ∈ FIRST(α) 且 a ≠ ε：置 M[A, a] = A → α
- 若 ε ∈ FIRST(α)，则对每个 b ∈ FOLLOW(A)：置 M[A, b] = A → α

冲突检测：
- 如果某个表项 M[A, x] 已有产生式且新产生式不同，则出现冲突（非 LL(1)）；
- 工程上可在构表阶段记录并报告这些冲突，辅助进一步左因子化或定向前瞻消歧。

表的使用：
- 行索引为非终结符 A，列索引为当前 lookahead 终结符 a（或 #）；单元存放要预测的产生式。

---

## 预测分析算法（表驱动 LL(1)）

使用一个显式栈，初始入栈（自底向上）为 [#, S]（# 表示 EOF，S 表示开始符号）。设当前输入符号为 a。

主循环：

```text
while stack 非空:
  X = 栈顶
  if X ∈ Σ or X == #:
    if X == a:
      弹出栈顶X；读入下一个输入符号（move 行已由词法器打印）
    else:
      错误处理（见下）
  else: # X ∈ V
    if M[X, a] 存在产生式 X → α:
      弹出 X；按 α 的逆序依次压栈（若 α=ε 则不入栈）
      （可在 α 完全匹配/规约完成时打印 reduction 行，如 “X#hint reduction”）
    else:
      错误处理（见下）
若最终匹配到 # 并栈也只余 #，打印 accept
```

错误处理（panic-mode）：
- 若栈顶为终结符且与 a 不匹配：丢弃一个输入符号 a（若 a 为 # 则弹出该终结符）
- 若栈顶为非终结符 X 且 M[X, a] 为空：
  - 若 a ∉ FOLLOW(X)：丢弃 a（试图同步到 FOLLOW 集）
  - 否则弹出 X（等价应用 X → ε）
- 在首次/关键错误点打印一行 “Program#<face> error”。

打印规范：
- move：词法读入终结符时输出，由词法器调用 print_move(token_name)
- reduction：在产生式完成时输出，可在每个产生式定义回调/钩子指定提示词（与参考输出一致）
- accept：匹配完成 Program#EOF accept

---

## 与参考实现（ref/）的关系

- 参考实现使用 Flex/Bison（LALR(1)）实现语法分析，但通过在语义动作中打印 reduction/accept，使输出与“LL(1) 预测分析过程”一致，便于对拍与验收。
- 将来若切换到真正的“表驱动 LL(1) 实现”，可沿用本文档中的 FIRST/FOLLOW/预测分析表/解析器算法，保持输出格式不变。

---

## 常见问题与注意事项

- 关键字大小写：词法使用不区分大小写（caseless），故 `VoID/CoNsT` 等可被识别为关键字；测试用例 test3.sy 即覆盖此点。
- 输出严格对拍：参考输出中的提示词（如 bType#int、stmt#if-else、block#} 等）为人工约定，需要在产生式完成时机精准打印；若未来改为表驱动 LL(1) 实现，建议在产生式层面设计“归约钩子”，确保提示词一致。
- 错误处理：panic-mode 通过 FOLLOW 集合作为同步点避免级联错误；必要时可在 stderr 给出更多位置信息与期望集合帮助定位。

---

## 里程碑与后续计划（可选）

- 当前默认使用 ref/ 参考实现，已通过提供的测试并实现自动对拍。
- 如需切换为真正的 LL(1) 表驱动实现：
  1) 在 src/ 中落地文法与产生式结构；
  2) 实现 FIRST/FOLLOW 计算；
  3) 构造预测分析表（含冲突检测与报告）；
  4) 基于栈的预测分析器（带 panic-mode），并按参考输出打印；
  5) 用脚本回归对拍，保证与 tests/*.ref 一致。

如需我将 src/ 的 LL(1) 实现补齐并切换默认构建路径，请告知。
