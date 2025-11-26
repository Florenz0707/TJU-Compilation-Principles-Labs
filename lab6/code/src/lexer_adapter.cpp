#include "lexer_adapter.h"
#include <cctype>
#include <string>

static int getc_wrap(FILE *f) { return f ? fgetc(f) : EOF; }

static void ungetc_wrap(int ch, FILE *f) { if (f && ch != EOF) ungetc(ch, f); }

Lexer::Lexer(FILE *f) : fp(f) {}

static std::string to_lower(const std::string &s) {
    std::string t = s;
    for (char &c: t) c = (char) std::tolower((unsigned char) c);
    return t;
}

static std::string token_name_for(const Token &t) {
    switch (t.type) {
        case TokenType::IDENT:
            return "Ident";
        case TokenType::INTCONST:
            return "IntConst";
        case TokenType::FLOATCONST:
            return "floatConst";
        case TokenType::KW_INT:
        case TokenType::KW_VOID:
        case TokenType::KW_RETURN:
        case TokenType::KW_CONST:
        case TokenType::KW_FLOAT:
        case TokenType::KW_IF:
        case TokenType::KW_ELSE:
            return t.lexeme; // 原样大小写
        default:
            return t.lexeme; // 运算符/界符名称与面向符号一致
    }
}

const Token &Lexer::peek(int k) {
    while ((int) buf.size() < k) buf.push_back(read_one());
    return buf[k - 1];
}

Token Lexer::next() {
    Token t = peek(1);
    // 打印 move：面向符号为原始词素；token 名见上表
    set_face_symbol(t.lexeme);
    print_move(token_name_for(t));
    if (!buf.empty()) buf.erase(buf.begin());
    return t;
}

bool Lexer::eof() { return peek(1).type == TokenType::T_EOF; }

static bool is_ident_start(int c) { return std::isalpha(c) || c == '_'; }

static bool is_ident_continue(int c) { return std::isalnum(c) || c == '_'; }

Token Lexer::read_one() {
    // 跳过空白
    int c = getc_wrap(fp);
    while (c == ' ' || c == '\t' || c == '\r' || c == '\n') c = getc_wrap(fp);
    if (c == EOF) { return Token{TokenType::T_EOF, ""}; }

    // 标识符/关键字（大小写不敏感判断关键字，但保留原始大小写）
    if (is_ident_start(c)) {
        std::string lex;
        lex.push_back((char) c);
        while (true) {
            int d = getc_wrap(fp);
            if (!is_ident_continue(d)) {
                ungetc_wrap(d, fp);
                break;
            }
            lex.push_back((char) d);
        }
        std::string low = to_lower(lex);
        if (low == "int") return {TokenType::KW_INT, lex};
        if (low == "void") return {TokenType::KW_VOID, lex};
        if (low == "return")return {TokenType::KW_RETURN, lex};
        if (low == "const") return {TokenType::KW_CONST, lex};
        if (low == "float") return {TokenType::KW_FLOAT, lex};
        if (low == "if") return {TokenType::KW_IF, lex};
        if (low == "else") return {TokenType::KW_ELSE, lex};
        return {TokenType::IDENT, lex};
    }

    // 数字：整数或浮点（简单实现）
    if (std::isdigit(c)) {
        std::string num;
        num.push_back((char) c);
        int d = getc_wrap(fp);
        if (d == '.') {
            num.push_back('.');
            int e = getc_wrap(fp);
            while (std::isdigit(e)) {
                num.push_back((char) e);
                e = getc_wrap(fp);
            }
            ungetc_wrap(e, fp);
            Token t{TokenType::FLOATCONST, num};
            t.fval = std::strtod(num.c_str(), nullptr);
            return t;
        } else {
            while (std::isdigit(d)) {
                num.push_back((char) d);
                d = getc_wrap(fp);
            }
            ungetc_wrap(d, fp);
            Token t{TokenType::INTCONST, num};
            t.ival = std::strtoll(num.c_str(), nullptr, 10);
            return t;
        }
    }

    // 两字符运算符
    auto two = [&](char a, char b, TokenType ty, const char *face) -> bool {
        if (c == a) {
            int d = getc_wrap(fp);
            if (d == b) {
                buf.emplace_back(Token{ty, face});
                return true;
            }
            ungetc_wrap(d, fp);
        }
        return false;
    };
    if (two('=', '=', TokenType::EQ, "==")) return buf.back();
    if (two('!', '=', TokenType::NEQ, "!=")) return buf.back();
    if (two('<', '=', TokenType::LE, "<=")) return buf.back();
    if (two('>', '=', TokenType::GE, ">=")) return buf.back();
    if (two('&', '&', TokenType::AND, "&&")) return buf.back();
    if (two('|', '|', TokenType::OR, "||")) return buf.back();

    // 单字符
    auto one = [&](char ch, TokenType ty, const char *face) -> bool {
        if (c == ch) {
            buf.emplace_back(Token{ty, face});
            return true;
        }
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

    // 其它字符：忽略（贴近参考行为）
    return read_one();
}
