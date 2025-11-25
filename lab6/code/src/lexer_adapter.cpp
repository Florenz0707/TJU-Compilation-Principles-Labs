#include "lexer_adapter.h"
#include <cctype>
#include <string>

static int getc_wrap(FILE* f) { return f ? fgetc(f) : EOF; }
static void ungetc_wrap(int ch, FILE* f) { if (f && ch!=EOF) ungetc(ch, f); }

Lexer::Lexer(FILE* f): fp(f) {}

static std::string to_lower(const std::string& s) {
    std::string t=s; for(char& c: t) c=(char)std::tolower((unsigned char)c); return t;
}

const Token& Lexer::peek(int k) {
    while ((int)buf.size() < k) buf.push_back(read_one());
    return buf[k-1];
}

Token Lexer::next() {
    Token t = peek(1);
    if (!buf.empty()) buf.erase(buf.begin());
    return t;
}

bool Lexer::eof() { return peek(1).type == TokenType::T_EOF; }

static bool is_ident_start(int c){ return std::isalpha(c) || c=='_'; }
static bool is_ident_continue(int c){ return std::isalnum(c) || c=='_'; }

Token Lexer::read_one() {
    // skip whitespace
    int c = getc_wrap(fp);
    while (c==' '||c=='\t'||c=='\r'||c=='\n') c = getc_wrap(fp);
    if (c==EOF) { set_face_symbol(""); return Token{TokenType::T_EOF, ""}; }

    // identifiers/keywords
    if (is_ident_start(c)) {
        std::string lex; lex.push_back((char)c);
        while (true) {
            int d = getc_wrap(fp);
            if (!is_ident_continue(d)) { ungetc_wrap(d, fp); break; }
            lex.push_back((char)d);
        }
        set_face_symbol(lex);
        std::string low = to_lower(lex);
        if (low=="int") { print_move("int"); return {TokenType::KW_INT, lex}; }
        if (low=="void") { print_move("void"); return {TokenType::KW_VOID, lex}; }
        if (low=="return") { print_move("return"); return {TokenType::KW_RETURN, lex}; }
        if (low=="const") { print_move("const"); return {TokenType::KW_CONST, lex}; }
        if (low=="float") { print_move("float"); return {TokenType::KW_FLOAT, lex}; }
        if (low=="if") { print_move("if"); return {TokenType::KW_IF, lex}; }
        if (low=="else") { print_move("else"); return {TokenType::KW_ELSE, lex}; }
        print_move("Ident");
        return {TokenType::IDENT, lex};
    }

    // numbers: int or float (simple)
    if (std::isdigit(c)) {
        std::string num; num.push_back((char)c);
        int d = getc_wrap(fp);
        if (d=='.') {
            num.push_back('.');
            int e = getc_wrap(fp);
            while (std::isdigit(e)) { num.push_back((char)e); e = getc_wrap(fp); }
            ungetc_wrap(e, fp);
            set_face_symbol(num);
            print_move("floatConst");
            Token t{TokenType::FLOATCONST, num}; t.fval = std::stod(num); return t;
        } else {
            while (std::isdigit(d)) { num.push_back((char)d); d = getc_wrap(fp); }
            ungetc_wrap(d, fp);
            set_face_symbol(num);
            print_move("IntConst");
            Token t{TokenType::INTCONST, num}; t.ival = std::stoll(num); return t;
        }
    }

    // operators and punctuators (handle 2-char first)
    auto two = [&](char a, char b, TokenType ty, const char* face)->bool{
        if (c==a) {
            int d = getc_wrap(fp);
            if (d==b) { set_face_symbol(face); print_move(face); return buf.emplace_back(Token{ty, face}), true; }
            ungetc_wrap(d, fp);
        }
        return false;
    };

    if (two('=','=', TokenType::EQ, "==")) return buf.back();
    if (two('!','=', TokenType::NEQ, "!=")) return buf.back();
    if (two('<','=', TokenType::LE, "<=")) return buf.back();
    if (two('>','=', TokenType::GE, ">=")) return buf.back();
    if (two('&','&', TokenType::AND, "&&")) return buf.back();
    if (two('|','|', TokenType::OR,  "||")) return buf.back();

    // single char
    auto one = [&](char ch, TokenType ty, const char* face)->bool{
        if (c==ch) { set_face_symbol(face); print_move(face); buf.emplace_back(Token{ty, face}); return true; }
        return false;
    };
    if (one('+', TokenType::PLUS, "+")) return buf.back();
    if (one('-', TokenType::MINUS, "-")) return buf.back();
    if (one('*', TokenType::MUL, "*")) return buf.back();
    if (one('/', TokenType::DIV, "/")) return buf.back();
    if (one('%', TokenType::MOD, "%")) return buf.back();
    if (one('<', TokenType::LT, "<")) return buf.back();
    if (one('>', TokenType::GT, ">")) return buf.back();
    if (one('=', TokenType::ASSIGN, "=")) return buf.back();
    if (one('!', TokenType::NOT, "!")) return buf.back();
    if (one('(', TokenType::LPAREN, "(")) return buf.back();
    if (one(')', TokenType::RPAREN, ")")) return buf.back();
    if (one('{', TokenType::LBRACE, "{")) return buf.back();
    if (one('}', TokenType::RBRACE, "}")) return buf.back();
    if (one(';', TokenType::SEMI, ";")) return buf.back();
    if (one(',', TokenType::COMMA, ",")) return buf.back();

    // unknown char: skip (match ref behavior)
    return read_one();
}
