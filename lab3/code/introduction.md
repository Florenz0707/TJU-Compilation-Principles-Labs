# 词法分析器实现与模块化说明（lexer）

本文档介绍当前工程的模块化结构，以及核心算法实现：
- 正则 -> NFA（Thompson 构造）
- NFA -> DFA（子集构造）
- DFA 最小化（Hopcroft）
- 词法器匹配与输出策略

与原始 lex.l 保持语义一致：关键字、标识符、整数/浮点、运算符、分隔符、错误处理与行列跟踪。

## 目录结构

- include/lexer/
  - util.h        基础工具与 CharSet
  - nfa.h         NFA 状态与容器（NFAState/NFAFrag/NFA）
  - regex.h       RegexParser 声明（Thompson 构造）
  - dfa.h         DFA、NFA->DFA、DFA 最小化接口
  - tokens.h      词法规则/关键字/符号表声明及构建函数
  - lexer.h       Lexer 对外 API（matchLongest、tokenize）
- src/
  - regex.cpp     正则解析 + NFA 构造实现
  - dfa.cpp       子集构造 + Hopcroft 最小化实现
  - tokens.cpp    规则与符号表实现
  - lexer.cpp     Lexer 实现（组装 NFA->DFA->MinDFA 与扫描输出）
  - main.cpp      程序入口：加载默认规则，执行 tokenize
- test/
  - *.sy          输入样例
  - *.ref         期望输出
  - out/*.out     实际输出
  - out/*.diff    差异

## 构建与测试

- 使用 Makefile（Linux/MINGW）：
  - 编译：`make`
  - 批量测试：`make test`（会生成 test/out/*.out 与 *.diff）
  - 详细测试：`make test-verbose`
  - 清理：`make clean`
- 使用 PowerShell 脚本（Windows）：
  - `powershell -NoProfile -ExecutionPolicy Bypass -File .\test_all.ps1`

注意：Makefile 默认 SHELL 指向 /usr/bin/bash，如无该路径可根据你的环境调整或注释。

## 数据结构与类设计

### CharSet（include/lexer/util.h）
- bitset<128> 表示 ASCII 字符集合，提供 singleton/range/fromString，供 NFA 边作为标签使用。
- 同时提供 toLowerStr 和 isLettersOnly 等小工具。

### NFA（include/lexer/nfa.h）
- NFAState：`{ int id; vector<int> eps; vector<pair<CharSet,int>> trans; }`
- NFAFrag：`{ int start; int accept; }`（Thompson 片段）
- NFA：包含状态数组与 `tokenId`、`tokenPrior`（接受态记录规则 id 与优先级；非接受态为 -1/INT_MAX）。

### RegexParser（include/lexer/regex.h, src/regex.cpp）
- 支持：字面量、连接、分支(|)、分组()、量词*, +, ?、字符类[...]（含范围）、转义（\n/\t/\r/\\ 等）、点号.
- 递归下降：parse() -> parseAlt() -> parseConcat() -> parseQuantified() -> parseAtom()
- Thompson 构造：buildCharSet/buildConcat/buildAlt/buildStar/buildPlus/buildQuestion

### DFA（include/lexer/dfa.h, src/dfa.cpp）
- DFAState：`{ int id; array<int,128> go; bool isAccept; int tokenId; int tokenPrior; }`
- DFA：`{ vector<DFAState> st; int start; }`
- nfaToDfa：子集构造，epsilon-闭包 + 按 ASCII 扩展边，集合去重与映射。
- minimizeDFA：Hopcroft 算法，按 (isAccept, tokenId, tokenPrior) 初始分组，迭代细化，重建最小化 DFA。

### Tokens/Rules（include/lexer/tokens.h, src/tokens.cpp）
- TokenType：`T_KW, T_IDN, T_OP, T_SE, T_INT, T_FLOAT`
- TokenRule：`{ name, regex, type, priority, auxKind, literal }`
- keywords/symtab：与原 lex.l 顺序一致；`symkind(string)` 返回 1-based 编号。
- buildDefaultRules：构建默认规则集（OP、SE、FLOAT、INT、IDN）。关键字在 IDN 后处理。

### Lexer（include/lexer/lexer.h, src/lexer.cpp）
- 构造：给定 `vector<TokenRule>`，合并构建 NFA（统一起点 epsilon 到各规则），再 nfaToDfa -> minimizeDFA。
- matchLongest(s,pos)：最长匹配（长度优先；同长取优先级更高的规则）。
- tokenize(in,out)：按 lex.l 行为扫描：
  - 空格/Tab：列号+1；换行：行号+1，列=1（兼容 CRLF）。
  - 若无法匹配：输出 `ch\t<ERROR,line,col>` 并前进 1 字符。
  - 否则根据规则输出：
    - OP: `lexeme\t<OP,k>`；SE: `lexeme\t<SE,k>`
    - INT: `lexeme\t<INT,lexeme>`；FLOAT: `lexeme\t<FLOAT,lexeme>`
    - IDN: 若全字母并命中关键字表：`lexeme\t<KW,k>`；否则 `lexeme\t<IDN,lexeme>`

## 核心算法简述

1) 正则 -> NFA（Thompson）
- 每个规则构造片段，并在 accept 状态标记其 `tokenId` 与 `tokenPrior`；统一起点 0 通过 epsilon 连接所有规则起点。

2) NFA -> DFA（子集构造）
- 起点为 {0} 的 epsilon-闭包；对每个 ASCII 字符计算 move+closure；
- 接受状态的决策：若集合中包含多个规则的接受态，取 `tokenPrior` 最小（定义顺序优先）。

3) DFA 最小化（Hopcroft）
- 初始按 (isAccept, tokenId, tokenPrior) 分组，保证不破坏词法优先级与 token 类型；
- 迭代细化并重建最小化 DFA。

## 与 lex.l 的等价性

- 最长匹配 + 规则顺序优先。
- 多字符运算符（==、<=、>=、!=、&&、||）整体匹配。
- 关键字仅对“全字母的标识符”进行判定。
- 输出格式：`lexeme\t<TYPE,CONTENT>`，错误为 `ch\t<ERROR,line,col>`。

## 扩展建议

- 更复杂正则（{m,n}、预定义类）与更多 token（字符串字面量、注释）可在不改动框架的前提下扩展。
- 可添加 DOT 导出（Graphviz）以可视化 NFA/DFA/最小化 DFA。
- 若需 Unicode，建议将 CharSet 替换为区间集合/分类表，并调整转移枚举。
