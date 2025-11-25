# C-- 语法与实现说明（中文）

本文档仅说明当前项目中 parser.y 实现的语法规则及其实现方式，并与任务说明（task.md）中的文法进行对比，指出差异。内容仅聚焦语法层面（不涉及语义或代码生成）。

## 1）总体结构与入口

- 当前实现（parser.y）
  - Program -> compUnit
  - compUnit -> compUnit compUnitItem | compUnitItem
  - 解析成功结尾打印：Program#EOF accept
- 任务文档（task.md）
  - Program -> compUnit
  - compUnit -> (decl | funcDef)* EOF
- 说明
  - 二者等价：左递归的 compUnit/compUnitItem 与 (decl|funcDef)* 对应。

## 2）顶层项消歧（函数定义 vs 变量声明）

- 当前实现（parser.y）
  - compUnitItem ->
    - constDecl
    - KW_VOID IDENT '(' opt_funcFParams ')' block            （函数定义）
    - KW_INT   → typeIntAfter
    - KW_FLOAT → typeFloatAfter
  - typeIntAfter：
    - IDENT '(' opt_funcFParams ')' block                    （函数定义）
    - IDENT varDefTailInt varDefListInt ';'                  （变量声明）
  - typeFloatAfter：
    - IDENT '(' opt_funcFParams ')' block                    （函数定义）
    - IDENT varDefTailFloat varDefListFloat ';'              （变量声明）
- 任务文档（task.md）
  - 顶层是 decl 或 funcDef，未规定消歧手法。
- 说明
  - 当前实现显式区分以 KW_INT/KW_FLOAT 开头的顶层项属于函数或变量，从而避免规约冲突；不改变语言能力，属于实现细节。

## 3）声明与类型

- 当前实现（parser.y）
  - decl -> constDecl | bType varDef (',' varDef)* ';'
  - constDecl -> KW_CONST bType constDef (',' constDef)* ';'
  - bType -> KW_INT | KW_FLOAT
  - constDef -> IDENT '=' constInitVal
  - constInitVal -> constExp
  - varDef -> IDENT | IDENT '=' initVal
  - initVal -> exp
- 任务文档（task.md）
  - decl -> constDecl | varDecl
  - constDecl -> 'const' bType constDef (',' constDef)* ';'
  - bType -> 'int' | 'float'
  - constDef -> Ident '=' constInitVal
  - constInitVal -> constExp
  - varDecl -> bType varDef (',' varDef)* ';'
  - varDef -> Ident | Ident '=' initVal
  - initVal -> exp
- 说明
  - 规则覆盖与结构等价。

## 4）函数定义与函数返回类型（差异点）

- 当前实现（parser.y）
  - 顶层通过三种形式归约为函数定义：
    - KW_VOID IDENT '(' opt_funcFParams ')' block
    - KW_INT IDENT '(' opt_funcFParams ')' block
    - KW_FLOAT IDENT '(' opt_funcFParams ')' block
- 任务文档（task.md）
  - funcDef -> funcType Ident '(' (funcFParams)? ')' block
  - funcType -> 'void' | 'int'
- 差异（重要）
  - 当前实现允许 float 返回类型的函数定义（KW_FLOAT），而 task.md 仅允许 void 与 int。

## 5）函数形参

- 当前实现（parser.y）
  - opt_funcFParams -> ε | funcFParams
  - funcFParams -> funcFParam | funcFParams ',' funcFParam
  - funcFParam -> bType IDENT
- 任务文档（task.md）
  - funcFParams -> funcFParam (',' funcFParam)*
  - funcFParam -> bType Ident
- 说明
  - 等价。

## 6）代码块、块项与语句（悬空 else 处理）

- 当前实现（parser.y）
  - block -> '{' opt_block_items '}'
  - opt_block_items -> ε | opt_block_items blockItem
  - blockItem -> decl | stmt
  - stmt 采用 matched/unmatched 技法处理悬空 else：
    - matched -> block | 赋值 | 表达式语句 | if-else | return
    - unmatched -> 仅无 else 的 if（使用 %prec LOWER_THAN_ELSE 保证 else 结合最近的 if）
- 任务文档（task.md）
  - block -> '{' (blockItem)* '}'
  - blockItem -> decl | stmt
  - stmt -> lVal '=' exp ';' | (exp)? ';' | block | 'if' '(' cond ')' stmt ('else' stmt)? | 'return' (exp)? ';'
- 说明
  - 语义等价；当前实现通过经典 matched/unmatched 明确消解悬空 else。

## 7）表达式族

- 当前实现（parser.y）
  - exp -> lOrExp
  - cond -> lOrExp
  - lVal -> IDENT
  - primaryExp -> '(' exp ')' | lVal | number
  - number -> INTCONST | FLOATCONST
  - unaryExp -> primaryExp | IDENT '(' opt_funcRParams ')' | unaryOp unaryExp
  - unaryOp -> '+' | '-' | '!'
  - opt_funcRParams -> ε | funcRParams
  - funcRParams -> funcRParam | funcRParams ',' funcRParam
  - funcRParam -> exp
  - mulExp -> unaryExp | mulExp ('*' | '/' | '%') unaryExp
  - addExp -> mulExp | addExp ('+' | '-') mulExp
  - relExp -> addExp | relExp ('<' | '>' | '<=' | '>=') addExp
  - eqExp -> relExp | eqExp ('==' | '!=') relExp
  - lAndExp -> eqExp | lAndExp '&&' eqExp
  - lOrExp -> lAndExp | lOrExp '||' lAndExp
  - constExp -> addExp
- 任务文档（task.md）
  - 第 18–33 条与以上一致。
- 说明
  - 运算符优先级与结合性一致。

## 8）输出约定（分析轨迹）

- 词法/语法协作打印三个动作：move、reduction、accept、error。
  - 词法器对每个 token：记录原始词素为“面向符号”，打印 move。
  - 语法器对每个产生式归约打印 reduction；对二元表达式使用运算符符号，以与参考输出对齐。
  - 成功解析：Program#EOF accept；出错：Program#<face> error（一次）。
- 与 tests 下的 .ref 参考输出一致。

## 9）相对 task.md 的差异汇总

- 函数返回类型
  - 当前实现：允许 void、int、float 三种（KW_FLOAT 也可作为函数返回类型）。
  - task.md：仅允许 void 与 int。
  - 影响：当前语法接受浮点返回类型的函数，属于 task.md 语法的超集。
- 实现细节
  - 使用 typeIntAfter/typeFloatAfter 对以类型关键字开头的顶层项进行消歧，属实现手段，不改变语言能力。

## 10）若需严格符合 task.md 的修改建议

- 禁止 float 返回类型函数：删除把 KW_FLOAT 归约为 funcDef 的路径（保留 KW_FLOAT 仅用于 varDecl）。变更后 funcDef 仅由 KW_VOID 与 KW_INT 两类产生。修改后请重新运行测试验证无回归。
