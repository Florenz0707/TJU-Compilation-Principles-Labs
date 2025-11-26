#include "grammar.h"
#include "tokens.h"

int Grammar::add_action(const std::string& lhs, const std::string& hint) {
    int id = (int)actions.size();
    actions.push_back([lhs, hint](){ print_reduction(lhs, hint); });
    return id;
}

void Grammar::add_prod(NT lhs, const std::vector<Symbol>& rhs) {
    Production p; p.lhs = (int)lhs; p.rhs = rhs; prods.push_back(p);
    prods_by_lhs[p.lhs].push_back((int)prods.size()-1);
}

void Grammar::build() {
    prods.clear(); actions.clear(); prods_by_lhs.clear();
    using K = TokenType;
    auto T = [](K t){ return Symbol::T(t); };
    auto NTs = [](NT n){ return Symbol::NT((int)n); };
    auto ACT = [&](const char* lhs, const char* hint){ return Symbol::ACT(add_action(lhs, hint)); };

    // --- Program & CompUnit ---
    add_prod(NT::Program, { NTs(NT::CompUnit) });
    add_prod(NT::CompUnit, { NTs(NT::CompItem), NTs(NT::CompTail) });
    add_prod(NT::CompTail, { NTs(NT::CompItem), NTs(NT::CompTail) });
    add_prod(NT::CompTail, { Symbol::EPS() });

    // --- Declarations & Disambiguation ---
    add_prod(NT::BType, { T(K::KW_INT), ACT("bType","int") });
    add_prod(NT::BType, { T(K::KW_FLOAT), ACT("bType","float") });

    add_prod(NT::CompItem, { NTs(NT::ConstDecl) });
    add_prod(NT::CompItem, { T(K::KW_VOID), T(K::IDENT), T(K::LPAREN), NTs(NT::OptFuncFParams), T(K::RPAREN), NTs(NT::Block), ACT("funcDef","block") });
    add_prod(NT::CompItem, { NTs(NT::BType), T(K::IDENT), NTs(NT::TypeAfterIdent) });

    add_prod(NT::TypeAfterIdent, { T(K::LPAREN), NTs(NT::OptFuncFParams), T(K::RPAREN), NTs(NT::Block), ACT("funcDef", "block") });
    add_prod(NT::TypeAfterIdent, { NTs(NT::VarDefTail), NTs(NT::VarDefList), T(K::SEMI), ACT("varDecl",";") });

    add_prod(NT::VarDefTail, { T(K::ASSIGN), NTs(NT::InitVal), ACT("varDef", "initVal") });
    add_prod(NT::VarDefTail, { Symbol::EPS(), ACT("varDef", "Ident") });

    add_prod(NT::ConstDecl, { T(K::KW_CONST), NTs(NT::BType), NTs(NT::ConstDef), NTs(NT::ConstDefList), T(K::SEMI), ACT("constDecl","SE_SEMICOLON") });
    add_prod(NT::ConstDefList, { Symbol::EPS() });
    add_prod(NT::ConstDefList, { T(K::COMMA), NTs(NT::ConstDef), NTs(NT::ConstDefList) });
    add_prod(NT::ConstDef, { T(K::IDENT), T(K::ASSIGN), NTs(NT::ConstInitVal), ACT("constDef","ConstInitVal") });
    add_prod(NT::ConstInitVal, { NTs(NT::ConstExp), ACT("constInitVal","ConstExp") });

    add_prod(NT::Decl, { NTs(NT::ConstDecl), ACT("decl","constDecl") });
    add_prod(NT::VarDecl, { NTs(NT::BType), NTs(NT::VarDef), NTs(NT::VarDefList), T(K::SEMI), ACT("varDecl",";"), ACT("decl","varDecl") });

    add_prod(NT::VarDef, { T(K::IDENT), NTs(NT::VarDefTail) });
    add_prod(NT::VarDefList, { Symbol::EPS() });
    add_prod(NT::VarDefList, { T(K::COMMA), NTs(NT::VarDef), NTs(NT::VarDefList) });
    add_prod(NT::InitVal, { NTs(NT::Exp), ACT("initVal", "exp") });

    // --- Functions ---
    add_prod(NT::OptFuncFParams, { Symbol::EPS() });
    add_prod(NT::OptFuncFParams, { NTs(NT::FuncFParams) });
    add_prod(NT::FuncFParams, { NTs(NT::FuncFParam), NTs(NT::FuncFParamsTail) });
    add_prod(NT::FuncFParamsTail, { T(K::COMMA), NTs(NT::FuncFParam), NTs(NT::FuncFParamsTail), ACT("funcFParams","funcFParam") });
    add_prod(NT::FuncFParamsTail, { Symbol::EPS(), ACT("funcFParams","funcFParam") });
    add_prod(NT::FuncFParam, { NTs(NT::BType), T(K::IDENT), ACT("funcFParam","Ident") });

    // --- Block & Stmt ---
    add_prod(NT::Block, { T(K::LBRACE), NTs(NT::OptBlockItems), T(K::RBRACE), ACT("block","}") });
    add_prod(NT::OptBlockItems, { NTs(NT::BlockItem), NTs(NT::OptBlockItems) });
    add_prod(NT::OptBlockItems, { Symbol::EPS() });
    add_prod(NT::BlockItem, { NTs(NT::Decl), ACT("blockItem","decl") });
    add_prod(NT::BlockItem, { NTs(NT::Stmt), ACT("blockItem","stmt") });

    // --- Standard Stmt Productions (disambiguation in parser) ---
    add_prod(NT::Stmt, { NTs(NT::LVal), T(K::ASSIGN), NTs(NT::Exp), T(K::SEMI), ACT("stmt",";") });
    add_prod(NT::Stmt, { NTs(NT::Exp), T(K::SEMI), ACT("stmt",";") }); // For Exp-only stmts
    add_prod(NT::Stmt, { T(K::SEMI), ACT("stmt",";") }); // Empty stmt
    add_prod(NT::Stmt, { NTs(NT::Block), ACT("stmt","block") });
    add_prod(NT::Stmt, { T(K::KW_IF), T(K::LPAREN), NTs(NT::Cond), T(K::RPAREN), NTs(NT::Stmt), T(K::KW_ELSE), NTs(NT::Stmt), ACT("stmt","if-else") });
    add_prod(NT::Stmt, { T(K::KW_IF), T(K::LPAREN), NTs(NT::Cond), T(K::RPAREN), NTs(NT::Stmt), ACT("stmt","stmt") });
    add_prod(NT::Stmt, { T(K::KW_RETURN), NTs(NT::Exp), T(K::SEMI), ACT("stmt",";") });
    add_prod(NT::Stmt, { T(K::KW_RETURN), T(K::SEMI), ACT("stmt",";") });

    // --- Expressions (Delayed Reduction Actions) ---
    add_prod(NT::Exp, { NTs(NT::LOrExp), ACT("exp","lOrExp") });
    add_prod(NT::Cond, { NTs(NT::LOrExp), ACT("cond","lOrExp") });
    add_prod(NT::LVal, { T(K::IDENT), ACT("lVal","Ident") });

    add_prod(NT::PrimaryExp, { T(K::LPAREN), NTs(NT::Exp), T(K::RPAREN), ACT("primaryExp",")") });
    add_prod(NT::PrimaryExp, { NTs(NT::LVal), ACT("primaryExp","lVal") });
    add_prod(NT::PrimaryExp, { NTs(NT::Number), ACT("primaryExp","number") });

    add_prod(NT::Number, { T(K::INTCONST), ACT("number","IntConst") });
    add_prod(NT::Number, { T(K::FLOATCONST), ACT("number","floatConst") });

    add_prod(NT::UnaryOp, { T(K::PLUS), ACT("unaryOp","+") });
    add_prod(NT::UnaryOp, { T(K::MINUS), ACT("unaryOp","-") });
    add_prod(NT::UnaryOp, { T(K::NOT), ACT("unaryOp","!") });

    add_prod(NT::UnaryExp, { NTs(NT::PrimaryExp), ACT("unaryExp","primaryExp") });
    add_prod(NT::UnaryExp, { T(K::IDENT), T(K::LPAREN), NTs(NT::OptFuncRParams), T(K::RPAREN), ACT("unaryExp",")") });
    add_prod(NT::UnaryExp, { NTs(NT::UnaryOp), NTs(NT::UnaryExp), ACT("unaryExp","unaryExp") });

    add_prod(NT::OptFuncRParams, { Symbol::EPS() });
    add_prod(NT::OptFuncRParams, { NTs(NT::FuncRParams) });
    add_prod(NT::FuncRParams, { NTs(NT::FuncRParam), NTs(NT::FuncRParamsTail) });
    add_prod(NT::FuncRParamsTail, { T(K::COMMA), NTs(NT::FuncRParam), NTs(NT::FuncRParamsTail), ACT("funcRParams","funcFParam") });
    add_prod(NT::FuncRParamsTail, { Symbol::EPS(), ACT("funcRParams","funcRParam") });
    add_prod(NT::FuncRParam, { NTs(NT::Exp), ACT("funcRParam","exp") });

    add_prod(NT::MulExp, { NTs(NT::UnaryExp), NTs(NT::MulTail) });
    add_prod(NT::MulTail, { T(K::MUL), NTs(NT::UnaryExp), ACT("mulExp","*"), NTs(NT::MulTail) });
    add_prod(NT::MulTail, { T(K::DIV), NTs(NT::UnaryExp), ACT("mulExp","/"), NTs(NT::MulTail) });
    add_prod(NT::MulTail, { T(K::MOD), NTs(NT::UnaryExp), ACT("mulExp","%"), NTs(NT::MulTail) });
    add_prod(NT::MulTail, { Symbol::EPS(), ACT("mulExp","unaryExp") });

    add_prod(NT::AddExp, { NTs(NT::MulExp), NTs(NT::AddTail) });
    add_prod(NT::AddTail, { T(K::PLUS), NTs(NT::MulExp), ACT("addExp","+"), NTs(NT::AddTail) });
    add_prod(NT::AddTail, { T(K::MINUS), NTs(NT::MulExp), ACT("addExp","-"), NTs(NT::AddTail) });
    add_prod(NT::AddTail, { Symbol::EPS(), ACT("addExp","mulExp") });

    add_prod(NT::RelExp, { NTs(NT::AddExp), NTs(NT::RelTail) });
    add_prod(NT::RelTail, { T(K::LT), NTs(NT::AddExp), ACT("relExp","<"), NTs(NT::RelTail) });
    add_prod(NT::RelTail, { T(K::GT), NTs(NT::AddExp), ACT("relExp",">") , NTs(NT::RelTail) });
    add_prod(NT::RelTail, { T(K::LE), NTs(NT::AddExp), ACT("relExp","<="), NTs(NT::RelTail) });
    add_prod(NT::RelTail, { T(K::GE), NTs(NT::AddExp), ACT("relExp",">="), NTs(NT::RelTail) });
    add_prod(NT::RelTail, { Symbol::EPS(), ACT("relExp","addExp") });

    add_prod(NT::EqExp, { NTs(NT::RelExp), NTs(NT::EqTail) });
    add_prod(NT::EqTail, { T(K::EQ), NTs(NT::RelExp), ACT("eqExp","=="), NTs(NT::EqTail) });
    add_prod(NT::EqTail, { T(K::NEQ), NTs(NT::RelExp), ACT("eqExp","!="), NTs(NT::EqTail) });
    add_prod(NT::EqTail, { Symbol::EPS(), ACT("eqExp","relExp") });

    add_prod(NT::LAndExp, { NTs(NT::EqExp), NTs(NT::LAndTail) });
    add_prod(NT::LAndTail, { T(K::AND), NTs(NT::EqExp), ACT("lAndExp","&&"), NTs(NT::LAndTail) });
    add_prod(NT::LAndTail, { Symbol::EPS(), ACT("lAndExp","eqExp") });

    add_prod(NT::LOrExp, { NTs(NT::LAndExp), NTs(NT::LOrTail) });
    add_prod(NT::LOrTail, { T(K::OR), NTs(NT::LAndExp), ACT("lOrExp","||"), NTs(NT::LOrTail) });
    add_prod(NT::LOrTail, { Symbol::EPS(), ACT("lOrExp","lAndExp") });

    add_prod(NT::ConstExp, { NTs(NT::AddExp), ACT("constExp","addExp") });
}
