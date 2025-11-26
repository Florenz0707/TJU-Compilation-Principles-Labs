#include "parser.h"
#include "tokens.h"
#include <cstdlib>

const Token &Parser::LA() { return lex.peek(1); }

bool Parser::match(TokenType t) {
    if (LA().type == t) {
        lex.next();
        return true;
    }
    report_error_once();
    return false;
}

void Parser::expect(TokenType t) { (void) match(t); }

void Parser::report_error_once() {
    if (!error_reported) {
        print_error_line();
        error_reported = true;
    }
}

int Parser::parse() {
    Program();
    if (!error_reported) print_accept();
    return error_reported ? 1 : 0;
}

void Parser::Program() {
    compUnit();
}

void Parser::compUnit() {
    while (LA().type != TokenType::T_EOF) {
        compUnitItem();
    }
}

void Parser::compUnitItem() {
    auto t = LA().type;
    if (t == TokenType::KW_CONST) {
        constDecl(false);
        return;
    }
    if (t == TokenType::KW_VOID) {
        // KW_VOID IDENT '(' opt_params ')' block
        match(TokenType::KW_VOID);
        expect(TokenType::IDENT);
        expect(TokenType::LPAREN);
        opt_funcFParams();
        expect(TokenType::RPAREN);
        block();
        print_reduction("funcDef", "block");
        return;
    }
    if (t == TokenType::KW_INT || t == TokenType::KW_FLOAT) {
        std::string hint;
        bType(hint); // prints bType#int|float
        // After type: IDENT ...
        expect(TokenType::IDENT);
        if (LA().type == TokenType::LPAREN) {
            match(TokenType::LPAREN);
            opt_funcFParams();
            expect(TokenType::RPAREN);
            block();
            print_reduction("funcDef", "block");
        } else {
            // varDecl: we already consumed first Ident, so parse tail list and ';'
            // first varDef: maybe '=' initVal else Ident only
            if (LA().type == TokenType::ASSIGN) {
                match(TokenType::ASSIGN);
                initVal();
                print_reduction("varDef", "initVal");
            } else {
                print_reduction("varDef", "Ident");
            }
            while (LA().type == TokenType::COMMA) {
                match(TokenType::COMMA);
                expect(TokenType::IDENT);
                if (LA().type == TokenType::ASSIGN) {
                    match(TokenType::ASSIGN);
                    initVal();
                    print_reduction("varDef", "initVal");
                } else {
                    print_reduction("varDef", "Ident");
                }
            }
            expect(TokenType::SEMI);
            print_reduction("varDecl", ";");
        }
        return;
    }
    // 其它情况：尝试一个 block 顶层（不太可能），当做错误
    report_error_once();
    // 尝试跳过一个 token
    if (LA().type != TokenType::T_EOF) lex.next();
}

void Parser::constDecl(bool wrap_decl) {
    match(TokenType::KW_CONST);
    std::string hint;
    bType(hint);
    constDef();
    while (LA().type == TokenType::COMMA) {
        match(TokenType::COMMA);
        constDef();
    }
    expect(TokenType::SEMI);
    print_reduction("constDecl", "SE_SEMICOLON");
    if (wrap_decl) print_reduction("decl", "constDecl");
}

void Parser::bType(std::string &out_hint) {
    if (LA().type == TokenType::KW_INT) {
        out_hint = "int";
        match(TokenType::KW_INT);
        print_reduction("bType", "int");
    }
    else if (LA().type == TokenType::KW_FLOAT) {
        out_hint = "float";
        match(TokenType::KW_FLOAT);
        print_reduction("bType", "float");
    }
    else { report_error_once(); }
}

void Parser::constDef() {
    expect(TokenType::IDENT);
    expect(TokenType::ASSIGN);
    constInitVal();
    print_reduction("constDef", "ConstInitVal");
}

void Parser::constInitVal() {
    constExp();
    print_reduction("constInitVal", "ConstExp");
}

void Parser::varDecl(bool wrap_decl) {
    // assume bType already consumed by caller
    varDef();
    while (LA().type == TokenType::COMMA) {
        match(TokenType::COMMA);
        varDef();
    }
    expect(TokenType::SEMI);
    print_reduction("varDecl", ";");
    if (wrap_decl) print_reduction("decl", "varDecl");
}

void Parser::varDef() {
    expect(TokenType::IDENT);
    if (LA().type == TokenType::ASSIGN) {
        match(TokenType::ASSIGN);
        initVal();
        print_reduction("varDef", "initVal");
    } else {
        print_reduction("varDef", "Ident");
    }
}

void Parser::initVal() {
    exp();
    print_reduction("initVal", "exp");
}

void Parser::funcDef_after_void_or_type(const std::string &ret_hint) {
    (void) ret_hint;
}

void Parser::opt_funcFParams() {
    if (LA().type == TokenType::KW_INT || LA().type == TokenType::KW_FLOAT) funcFParams();
}

void Parser::funcFParams() {
    funcFParam();
    print_reduction("funcFParams", "funcFParam");
    while (LA().type == TokenType::COMMA) {
        match(TokenType::COMMA);
        funcFParam();
        print_reduction("funcFParams", "funcFParam");
    }
}

void Parser::funcFParam() {
    std::string hint;
    bType(hint);
    expect(TokenType::IDENT);
    print_reduction("funcFParam", "Ident");
}

void Parser::block() {
    expect(TokenType::LBRACE);
    opt_block_items();
    expect(TokenType::RBRACE);
    print_reduction("block", "}");
}

void Parser::opt_block_items() {
    while (true) {
        auto t = LA().type;
        if (t == TokenType::KW_CONST || t == TokenType::KW_INT || t == TokenType::KW_FLOAT ||
            t == TokenType::KW_IF || t == TokenType::KW_RETURN || t == TokenType::LBRACE ||
            t == TokenType::SEMI || t == TokenType::IDENT || t == TokenType::LPAREN || t == TokenType::PLUS ||
            t == TokenType::MINUS || t == TokenType::NOT || t == TokenType::INTCONST || t == TokenType::FLOATCONST) {
            blockItem();
        } else break;
    }
}

void Parser::blockItem() {
    auto t = LA().type;
    if (t == TokenType::KW_CONST) {
        constDecl(true);
        print_reduction("blockItem", "decl");
    }
    else if (t == TokenType::KW_INT || t == TokenType::KW_FLOAT) {
        std::string h;
        bType(h);
        varDecl(true);
        print_reduction("blockItem", "decl");
    }
    else {
        stmt();
        print_reduction("blockItem", "stmt");
    }
}

void Parser::stmt() {
    // matched/unmatched 拆分以匹配 dangling else 的输出
    matched();
}

void Parser::matched() {
    auto t = LA().type;
    if (t == TokenType::LBRACE) {
        block();
        print_reduction("stmt", "block");
        return;
    }
    if (t == TokenType::KW_RETURN) {
        match(TokenType::KW_RETURN);
        if (LA().type != TokenType::SEMI) { exp(); }
        expect(TokenType::SEMI);
        print_reduction("stmt", ";");
        return;
    }
    if (t == TokenType::KW_IF) {
        // try matched if-else
        match(TokenType::KW_IF);
        expect(TokenType::LPAREN);
        cond();
        expect(TokenType::RPAREN);
        matched();
        if (LA().type == TokenType::KW_ELSE) {
            match(TokenType::KW_ELSE);
            matched();
            print_reduction("stmt", "if-else");
            return;
        }
        else {
            print_reduction("stmt", "stmt");
            return;
        }
    }
    // assignment or exp;
    if (t == TokenType::SEMI) {
        match(TokenType::SEMI);
        print_reduction("stmt", ";");
        return;
    }
    if (t == TokenType::IDENT) {
        // lookahead to distinguish assignment
        const Token &t2 = lex.peek(2);
        if (t2.type == TokenType::ASSIGN) {
            lVal();
            expect(TokenType::ASSIGN);
            exp();
            expect(TokenType::SEMI);
            print_reduction("stmt", ";");
            return;
        }
    }
    // expression statement
    exp();
    expect(TokenType::SEMI);
    print_reduction("stmt", ";");
}

void Parser::unmatched() {
    // 未在输出中单独调用（matched 已覆盖）
}

void Parser::opt_exp() {
    if (LA().type != TokenType::SEMI) exp();
}

void Parser::exp() {
    lOrExp();
    print_reduction("exp", "lOrExp");
}

void Parser::cond() {
    lOrExp();
    print_reduction("cond", "lOrExp");
}

void Parser::lVal() {
    expect(TokenType::IDENT);
    print_reduction("lVal", "Ident");
}

void Parser::primaryExp() {
    if (LA().type == TokenType::LPAREN) {
        match(TokenType::LPAREN);
        exp();
        expect(TokenType::RPAREN);
        print_reduction("primaryExp", ")");
    }
    else if (LA().type == TokenType::IDENT) {
        lVal();
        print_reduction("primaryExp", "lVal");
    }
    else {
        number();
        print_reduction("primaryExp", "number");
    }
}

void Parser::number() {
    if (LA().type == TokenType::INTCONST) {
        match(TokenType::INTCONST);
        print_reduction("number", "IntConst");
    }
    else {
        match(TokenType::FLOATCONST);
        print_reduction("number", "floatConst");
    }
}

void Parser::unaryOp() {
    if (LA().type == TokenType::PLUS) {
        match(TokenType::PLUS);
        print_reduction("unaryOp", "+");
    }
    else if (LA().type == TokenType::MINUS) {
        match(TokenType::MINUS);
        print_reduction("unaryOp", "-");
    }
    else {
        match(TokenType::NOT);
        print_reduction("unaryOp", "!");
    }
}

void Parser::opt_funcRParams() {
    // 起始 follow 由 FIRST(exp) 决定，这里据实际 token 判断
    auto t = LA().type;
    if (t == TokenType::IDENT || t == TokenType::INTCONST || t == TokenType::FLOATCONST || t == TokenType::LPAREN ||
        t == TokenType::PLUS || t == TokenType::MINUS || t == TokenType::NOT)
        funcRParams();
}

void Parser::funcRParams() {
    funcRParam();
    print_reduction("funcRParams", "funcRParam");
    int count = 1;
    while (LA().type == TokenType::COMMA) {
        match(TokenType::COMMA);
        funcRParam();
        // 参考实现第二种替代打印 "funcFParam" 作为提示
        print_reduction("funcRParams", "funcFParam");
        ++count;
    }
}

void Parser::funcRParam() {
    exp();
    print_reduction("funcRParam", "exp");
}

void Parser::unaryExp() {
    if (LA().type == TokenType::IDENT) {
        const Token &t2 = lex.peek(2);
        if (t2.type == TokenType::LPAREN) {
            match(TokenType::IDENT);
            match(TokenType::LPAREN);
            opt_funcRParams();
            expect(TokenType::RPAREN);
            print_reduction("unaryExp", ")");
            return;
        }
    }
    if (LA().type == TokenType::PLUS || LA().type == TokenType::MINUS || LA().type == TokenType::NOT) {
        unaryOp();
        unaryExp();
        print_reduction("unaryExp", "unaryExp");
        return;
    }
    primaryExp();
    print_reduction("unaryExp", "primaryExp");
}

void Parser::mulExp() {
    unaryExp();
    print_reduction("mulExp", "unaryExp");
    while (true) {
        if (LA().type == TokenType::MUL) {
            match(TokenType::MUL);
            unaryExp();
            print_reduction("mulExp", "*");
        }
        else if (LA().type == TokenType::DIV) {
            match(TokenType::DIV);
            unaryExp();
            print_reduction("mulExp", "/");
        }
        else if (LA().type == TokenType::MOD) {
            match(TokenType::MOD);
            unaryExp();
            print_reduction("mulExp", "%");
        }
        else break;
    }
}

void Parser::addExp() {
    mulExp();
    print_reduction("addExp", "mulExp");
    while (true) {
        if (LA().type == TokenType::PLUS) {
            match(TokenType::PLUS);
            mulExp();
            print_reduction("addExp", "+");
        }
        else if (LA().type == TokenType::MINUS) {
            match(TokenType::MINUS);
            mulExp();
            print_reduction("addExp", "-");
        }
        else break;
    }
}

void Parser::relExp() {
    addExp();
    print_reduction("relExp", "addExp");
    while (true) {
        if (LA().type == TokenType::LT) {
            match(TokenType::LT);
            addExp();
            print_reduction("relExp", "<");
        }
        else if (LA().type == TokenType::GT) {
            match(TokenType::GT);
            addExp();
            print_reduction("relExp", ">");
        }
        else if (LA().type == TokenType::LE) {
            match(TokenType::LE);
            addExp();
            print_reduction("relExp", "<=");
        }
        else if (LA().type == TokenType::GE) {
            match(TokenType::GE);
            addExp();
            print_reduction("relExp", ">=");
        }
        else break;
    }
}

void Parser::eqExp() {
    relExp();
    print_reduction("eqExp", "relExp");
    while (true) {
        if (LA().type == TokenType::EQ) {
            match(TokenType::EQ);
            relExp();
            print_reduction("eqExp", "==");
        }
        else if (LA().type == TokenType::NEQ) {
            match(TokenType::NEQ);
            relExp();
            print_reduction("eqExp", "!=");
        }
        else break;
    }
}

void Parser::lAndExp() {
    eqExp();
    print_reduction("lAndExp", "eqExp");
    while (LA().type == TokenType::AND) {
        match(TokenType::AND);
        eqExp();
        print_reduction("lAndExp", "&&");
    }
}

void Parser::lOrExp() {
    lAndExp();
    print_reduction("lOrExp", "lAndExp");
    while (LA().type == TokenType::OR) {
        match(TokenType::OR);
        lAndExp();
        print_reduction("lOrExp", "||");
    }
}

void Parser::constExp() {
    addExp();
    print_reduction("constExp", "addExp");
}
