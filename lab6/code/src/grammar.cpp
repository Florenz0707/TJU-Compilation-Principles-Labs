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

    // Helpers
    auto T  = [](K t){ return Symbol::T(t); };
    auto NTs = [](NT n){ return Symbol::NT((int)n); };
    auto ACT = [&](const char* lhs, const char* hint){ return Symbol::ACT(add_action(lhs, hint)); };

    // Program -> CompUnit
    add_prod(NT::Program, { NTs(NT::CompUnit) });

    // CompUnit -> CompItem CompTail
    add_prod(NT::CompUnit, { NTs(NT::CompItem), NTs(NT::CompTail) });
    // CompTail -> CompItem CompTail | ε
    add_prod(NT::CompTail, { NTs(NT::CompItem), NTs(NT::CompTail) });
    add_prod(NT::CompTail, { Symbol::EPS() });

    // BType -> KW_INT | KW_FLOAT
    add_prod(NT::BType, { T(K::KW_INT), ACT("bType","int") });
    add_prod(NT::BType, { T(K::KW_FLOAT), ACT("bType","float") });

    // TypeAfterIdent -> '(' OptFuncFParams ')' Block ACT(funcDef#block)
    add_prod(NT::TypeAfterIdent, { T(K::LPAREN), NTs(NT::OptFuncFParams), T(K::RPAREN), NTs(NT::Block), ACT("funcDef", "block") });
    // TypeAfterIdent -> VarDefTail VarDefList ';' ACT(varDecl#;)
    add_prod(NT::TypeAfterIdent, { NTs(NT::VarDefTail), NTs(NT::VarDefList), T(K::SEMI), ACT("varDecl",";") });

    // CompItem disambiguation: constDecl | void func | type ident after
    add_prod(NT::CompItem, { NTs(NT::ConstDecl) });
    add_prod(NT::CompItem, { T(K::KW_VOID), T(K::IDENT), T(K::LPAREN), NTs(NT::OptFuncFParams), T(K::RPAREN), NTs(NT::Block), ACT("funcDef","block") });
    add_prod(NT::CompItem, { NTs(NT::BType), T(K::IDENT), NTs(NT::TypeAfterIdent) });

    // constDecl -> 'const' bType constDef (',' constDef)* ';' ; + action constDecl#SE_SEMICOLON
    add_prod(NT::ConstDecl, { T(K::KW_CONST), NTs(NT::BType), NTs(NT::ConstDef), NTs(NT::ConstDefList), T(K::SEMI), ACT("constDecl","SE_SEMICOLON") });
    add_prod(NT::ConstDefList, { Symbol::EPS() });
    add_prod(NT::ConstDefList, { T(K::COMMA), NTs(NT::ConstDef), NTs(NT::ConstDefList) });
    add_prod(NT::ConstDef, { T(K::IDENT), T(K::ASSIGN), NTs(NT::ConstInitVal), ACT("constDef","ConstInitVal") });
    add_prod(NT::ConstInitVal, { NTs(NT::ConstExp), ACT("constInitVal","ConstExp") });

    // decl / varDecl used inside blocks
    add_prod(NT::Decl, { NTs(NT::ConstDecl), ACT("decl","constDecl") });
    // varDecl -> bType varDef (',' varDef)* ';' ; actions varDecl#; then decl#varDecl
    add_prod(NT::VarDecl, { NTs(NT::BType), NTs(NT::VarDef), NTs(NT::VarDefList), T(K::SEMI), ACT("varDecl",";"), ACT("decl","varDecl") });
    add_prod(NT::VarDef, { T(K::IDENT), ACT("varDef","Ident") });
    add_prod(NT::VarDef, { T(K::IDENT), T(K::ASSIGN), NTs(NT::InitVal), ACT("varDef","initVal") });
    add_prod(NT::VarDefList, { Symbol::EPS() });
    add_prod(NT::VarDefList, { T(K::COMMA), NTs(NT::VarDef), NTs(NT::VarDefList) });
    add_prod(NT::InitVal, { NTs(NT::Exp), ACT("initVal","exp") });

    // funcFParams
    add_prod(NT::OptFuncFParams, { Symbol::EPS() });
    add_prod(NT::OptFuncFParams, { NTs(NT::FuncFParams) });
    add_prod(NT::FuncFParams, { NTs(NT::FuncFParam), ACT("funcFParams","funcFParam") });
    add_prod(NT::FuncFParams, { NTs(NT::FuncFParams), T(K::COMMA), NTs(NT::FuncFParam), ACT("funcFParams","funcFParam") });
    add_prod(NT::FuncFParam, { NTs(NT::BType), T(K::IDENT), ACT("funcFParam","Ident") });

    // block & items
    add_prod(NT::Block, { T(K::LBRACE), NTs(NT::OptBlockItems), T(K::RBRACE), ACT("block","}") });
    add_prod(NT::OptBlockItems, { Symbol::EPS() });
    add_prod(NT::OptBlockItems, { NTs(NT::OptBlockItems), NTs(NT::BlockItem) });
    add_prod(NT::BlockItem, { NTs(NT::Decl), ACT("blockItem","decl") });
    add_prod(NT::BlockItem, { NTs(NT::Stmt), ACT("blockItem","stmt") });

    // stmt with matched/unmatched
    add_prod(NT::Stmt, { NTs(NT::Block), ACT("stmt","block") });
    add_prod(NT::Stmt, { NTs(NT::LVal), T(K::ASSIGN), NTs(NT::Exp), T(K::SEMI), ACT("stmt",";") });
    add_prod(NT::Stmt, { NTs(NT::OptExp), T(K::SEMI), ACT("stmt",";") });
    add_prod(NT::Stmt, { T(K::KW_RETURN), NTs(NT::OptExp), T(K::SEMI), ACT("stmt",";") });
    // if-stmt handled by matched/unmatched expansion
    // matched
    add_prod(NT::Stmt, { T(K::KW_IF), T(K::LPAREN), NTs(NT::Cond), T(K::RPAREN), NTs(NT::Stmt), T(K::KW_ELSE), NTs(NT::Stmt), ACT("stmt","if-else") });
    // unmatched forms (dangling else)
    add_prod(NT::Stmt, { T(K::KW_IF), T(K::LPAREN), NTs(NT::Cond), T(K::RPAREN), NTs(NT::Stmt), ACT("stmt","stmt") });

    add_prod(NT::OptExp, { Symbol::EPS() });
    add_prod(NT::OptExp, { NTs(NT::Exp) });

    // Expressions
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

    add_prod(NT::OptFuncRParams, { Symbol::EPS() });
    add_prod(NT::OptFuncRParams, { NTs(NT::FuncRParams) });
    add_prod(NT::FuncRParams, { NTs(NT::FuncRParam), ACT("funcRParams","funcRParam") });
    add_prod(NT::FuncRParams, { NTs(NT::FuncRParams), T(K::COMMA), NTs(NT::FuncRParam), ACT("funcRParams","funcFParam") });
    add_prod(NT::FuncRParam, { NTs(NT::Exp), ACT("funcRParam","exp") });

    add_prod(NT::UnaryExp, { NTs(NT::PrimaryExp), ACT("unaryExp","primaryExp") });
    add_prod(NT::UnaryExp, { T(K::IDENT), T(K::LPAREN), NTs(NT::OptFuncRParams), T(K::RPAREN), ACT("unaryExp",")") });
    add_prod(NT::UnaryExp, { NTs(NT::UnaryOp), NTs(NT::UnaryExp), ACT("unaryExp","unaryExp") });

    // mulExp -> unaryExp mulTail
    add_prod(NT::MulExp, { NTs(NT::UnaryExp), ACT("mulExp","unaryExp"), NTs(NT::MulTail) });
    add_prod(NT::MulTail, { T(K::MUL), NTs(NT::UnaryExp), ACT("mulExp","*"), NTs(NT::MulTail) });
    add_prod(NT::MulTail, { T(K::DIV), NTs(NT::UnaryExp), ACT("mulExp","/"), NTs(NT::MulTail) });
    add_prod(NT::MulTail, { T(K::MOD), NTs(NT::UnaryExp), ACT("mulExp","%"), NTs(NT::MulTail) });
    add_prod(NT::MulTail, { Symbol::EPS() });

    // addExp -> mulExp addTail
    add_prod(NT::AddExp, { NTs(NT::MulExp), ACT("addExp","mulExp"), NTs(NT::AddTail) });
    add_prod(NT::AddTail, { T(K::PLUS), NTs(NT::MulExp), ACT("addExp","+"), NTs(NT::AddTail) });
    add_prod(NT::AddTail, { T(K::MINUS), NTs(NT::MulExp), ACT("addExp","-"), NTs(NT::AddTail) });
    add_prod(NT::AddTail, { Symbol::EPS() });

    // relExp
    add_prod(NT::RelExp, { NTs(NT::AddExp), ACT("relExp","addExp"), NTs(NT::RelTail) });
    add_prod(NT::RelTail, { T(K::LT), NTs(NT::AddExp), ACT("relExp","<"), NTs(NT::RelTail) });
    add_prod(NT::RelTail, { T(K::GT), NTs(NT::AddExp), ACT("relExp",">") , NTs(NT::RelTail) });
    add_prod(NT::RelTail, { T(K::LE), NTs(NT::AddExp), ACT("relExp","<="), NTs(NT::RelTail) });
    add_prod(NT::RelTail, { T(K::GE), NTs(NT::AddExp), ACT("relExp",">="), NTs(NT::RelTail) });
    add_prod(NT::RelTail, { Symbol::EPS() });

    // eqExp
    add_prod(NT::EqExp, { NTs(NT::RelExp), ACT("eqExp","relExp"), NTs(NT::EqTail) });
    add_prod(NT::EqTail, { T(K::EQ), NTs(NT::RelExp), ACT("eqExp","=="), NTs(NT::EqTail) });
    add_prod(NT::EqTail, { T(K::NEQ), NTs(NT::RelExp), ACT("eqExp","!="), NTs(NT::EqTail) });
    add_prod(NT::EqTail, { Symbol::EPS() });

    // lAndExp
    add_prod(NT::LAndExp, { NTs(NT::EqExp), ACT("lAndExp","eqExp"), NTs(NT::LAndTail) });
    add_prod(NT::LAndTail, { T(K::AND), NTs(NT::EqExp), ACT("lAndExp","&&"), NTs(NT::LAndTail) });
    add_prod(NT::LAndTail, { Symbol::EPS() });

    // lOrExp
    add_prod(NT::LOrExp, { NTs(NT::LAndExp), ACT("lOrExp","lAndExp"), NTs(NT::LOrTail) });
    add_prod(NT::LOrTail, { T(K::OR), NTs(NT::LAndExp), ACT("lOrExp","||"), NTs(NT::LOrTail) });
    add_prod(NT::LOrTail, { Symbol::EPS() });

    // constExp
    add_prod(NT::ConstExp, { NTs(NT::AddExp), ACT("constExp","addExp") });
}
