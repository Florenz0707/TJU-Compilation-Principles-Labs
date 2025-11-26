#pragma once

#include <string>
#include <cstdint>

// Printing state (to mimic ref outputs)
extern int g_action_seq;
extern std::string g_current_face_symbol;

void set_face_symbol(const std::string &s);

void print_line(const std::string &stack_top, const std::string &face, const std::string &act);

void print_move(const std::string &token_name);

void print_reduction(const std::string &lhs, const std::string &rhs_face);

void print_accept();

void print_error_line();

enum class TokenType : int {
    KW_INT, KW_VOID, KW_RETURN, KW_CONST, KW_FLOAT, KW_IF, KW_ELSE,
    IDENT, INTCONST, FLOATCONST,
    PLUS, MINUS, MUL, DIV, MOD,
    ASSIGN, EQ, NEQ, LE, GE, LT, GT,
    AND, OR, NOT,
    LPAREN, RPAREN, LBRACE, RBRACE, SEMI, COMMA,
    T_EOF,
};

struct Token {
    TokenType type;
    std::string lexeme;     // original face text, case preserved
    int64_t ival = 0;       // optional
    double fval = 0.0;      // optional
};
