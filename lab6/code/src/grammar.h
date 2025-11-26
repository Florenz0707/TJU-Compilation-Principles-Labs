#pragma once

#include <vector>
#include <string>
#include <unordered_map>
#include <functional>
#include "tokens.h"

// Grammar symbol kinds
enum class SymKind {
    Terminal, NonTerminal, Action, Epsilon, End
};

// Forward decl
struct Symbol;

using ActionFn = std::function<void()>; // execute to print reduction

struct Symbol {
    SymKind kind;
    int id; // Terminal: TokenType (cast to int); NonTerminal: enum id; Action: index into actions
    std::string name; // for debug

    Symbol() {
        kind = SymKind::Epsilon;
        id = 0;
    }

    static Symbol T(TokenType t, const std::string &n = "") {
        Symbol s;
        s.kind = SymKind::Terminal;
        s.id = (int) t;
        s.name = n;
        return s;
    }

    static Symbol NT(int nt, const std::string &n = "") {
        Symbol s;
        s.kind = SymKind::NonTerminal;
        s.id = nt;
        s.name = n;
        return s;
    }

    static Symbol ACT(int aid, const std::string &n = "") {
        Symbol s;
        s.kind = SymKind::Action;
        s.id = aid;
        s.name = n;
        return s;
    }

    static Symbol EPS() { return Symbol(); }

    static Symbol END() {
        Symbol s;
        s.kind = SymKind::End;
        s.id = -1;
        s.name = "#";
        return s;
    }
};

struct Production {
    int lhs; // nonterminal id
    std::vector <Symbol> rhs;
};

// Enumerate nonterminals we use
enum class NT : int {
    Program,
    CompUnit,
    CompTail,
    CompItem,
    BType,
    ConstDecl, ConstDef, ConstDefList, ConstInitVal, ConstExp,
    Decl, VarDecl, VarDef, VarDefList, VarDefTail, InitVal,
    FuncFParams, FuncFParam, OptFuncFParams, FuncFParamsTail,
    Block, OptBlockItems, BlockItem,
    Stmt, OptExp, StmtIdentSuffix, // <--- Added to fix compilation error
    Exp, Cond, LVal, PrimaryExp, Number,
    UnaryExp, UnaryOp, OptFuncRParams, FuncRParams, FuncRParam, FuncRParamsTail,
    MulExp, MulTail, AddExp, AddTail, RelExp, RelTail, EqExp, EqTail, LAndExp, LAndTail, LOrExp, LOrTail,
    TypeAfterIdent
};

struct Grammar {
    std::vector <Production> prods;
    // actions registry
    std::vector <ActionFn> actions;
    // maps
    std::unordered_map<int, std::vector<int>> prods_by_lhs;

    // helpers
    int add_action(const std::string &lhs, const std::string &hint);

    void add_prod(NT lhs, const std::vector <Symbol> &rhs);

    void build();
};
