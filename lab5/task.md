# 任务

编写yacc代码，生成语法分析器。



# 文法规则

文法规则格式如下：

```[序号].[TAB][产生式头部][空格]->[空格][产生式体]  ```

注：文法中出现的$代表ε，文法中出现的 IDN（标识符）、INT（整数）参照词法分析器（lex.l）中定义，所有的关键字、界符、运算符均以原本形式存在。

 C--文法：

```
1. Program -> compUnit;
2. compUnit -> (decl | funcDef)* EOF;
3. decl -> constDecl | varDecl;
4. constDecl -> 'const' bType constDef (',' constDef)* ';';
5. bType -> 'int' | 'float';
6. constDef -> Ident '=' constInitVal;
7. constInitVal -> constExp
8. varDecl -> bType varDef (',' varDef)* ';';
9. varDef ->
Ident
| Ident '=' initVal ;
10. initVal -> exp;
11. funcDef -> funcType Ident '(' (funcFParams)? ')' block;
12. funcType -> 'void' | 'int' ;
13. funcFParams -> funcFParam (',' funcFParam)*;
14. funcFParam -> bType Ident;
15. block -> '{' (blockItem)* '}';
16. blockItem -> decl | stmt;
17. stmt ->
lVal '=' exp ';'
| (exp)? ';'
| block
| 'if' '(' cond ')' stmt ('else' stmt)?
| 'return' (exp)? ';';
18. exp -> addExp;
19. cond -> lOrExp;
20. lVal -> Ident;
21. primaryExp ->
'(' exp ')'
| lVal
| number;
22. number -> IntConst | floatConst;
23. unaryExp ->
primaryExp
| Ident '(' (funcRParams)? ')'
| unaryOp unaryExp;
24. unaryOp -> '+' | '-' | '!';
25. funcRParams -> funcRParam (',' funcRParam)*;
26. funcRParam -> exp;
27. mulExp ->
unaryExp
| mulExp ('*' | '/' | '%') unaryExp ;
28. addExp -> mulExp | addExp ('+' | '-') mulExp;
29. relExp ->
addExp
| relExp ('<' | '>' | '<=' | '>=') addExp;
30. eqExp ->
relExp
| eqExp ('==' | '!=') relExp;
31. lAndExp ->
eqExp
| lAndExp '&&' eqExp;
32. lOrExp ->
lAndExp
| lOrExp '||' lAndExp;
33. constExp -> addExp;
34. IntConst -> [0-9]+ ;
35. Ident -> [a-zA-Z_][a-zA-Z_0-9]*;
36. floatConst -> [0-9]+'.'[0-9]+
```



# 输出格式

```
[序号][TAB][栈顶符号]#[面临输入符号][TAB][执行动作]
```

其中，选用规则序号见以上文法规则；执行动作为“reduction”（LL中的推到 或LR中的归约），“move”（LL分析的跳过或LR分析的移进），“accept”（接 受）或“error”（错误）。



# 示例和输出结果

测试用例(code/test/example/test.sy)

```
int a = 10;
int main() {
    a = 10;
    return 0;
}
```

输出结果(code/test/example/test.ref)

```
1	int#int	move
2	bType#int	reduction
3	Ident#a	move
4	=#=	move
5	IntConst#10	move
6	number#IntConst	reduction
7	primaryExp#number	reduction
8	unaryExp#primaryExp	reduction
9	mulExp#unaryExp	reduction
10	;#;	move
11	addExp#mulExp	reduction
12	relExp#addExp	reduction
13	eqExp#relExp	reduction
14	lAndExp#eqExp	reduction
15	lOrExp#lAndExp	reduction
16	exp#lOrExp	reduction
17	initVal#exp	reduction
18	varDef#initVal	reduction
19	varDecl#;	reduction
20	int#int	move
21	bType#int	reduction
22	Ident#main	move
23	(#(	move
24	)#)	move
25	{#{	move
26	Ident#a	move
27	=#=	move
28	lVal#Ident	reduction
29	IntConst#10	move
30	number#IntConst	reduction
31	primaryExp#number	reduction
32	unaryExp#primaryExp	reduction
33	mulExp#unaryExp	reduction
34	;#;	move
35	addExp#mulExp	reduction
36	relExp#addExp	reduction
37	eqExp#relExp	reduction
38	lAndExp#eqExp	reduction
39	lOrExp#lAndExp	reduction
40	exp#lOrExp	reduction
41	stmt#;	reduction
42	blockItem#stmt	reduction
43	return#return	move
44	IntConst#0	move
45	number#IntConst	reduction
46	primaryExp#number	reduction
47	unaryExp#primaryExp	reduction
48	mulExp#unaryExp	reduction
49	;#;	move
50	addExp#mulExp	reduction
51	relExp#addExp	reduction
52	eqExp#relExp	reduction
53	lAndExp#eqExp	reduction
54	lOrExp#lAndExp	reduction
55	exp#lOrExp	reduction
56	stmt#;	reduction
57	blockItem#stmt	reduction
58	}#}	move
59	block#}	reduction
60	funcDef#block	reduction
61	Program#EOF	accept
```
