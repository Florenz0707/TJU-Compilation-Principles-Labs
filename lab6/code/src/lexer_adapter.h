#pragma once

#include "tokens.h"
#include <cstdio>
#include <vector>

class Lexer {
public:
    explicit Lexer(FILE *f);

    const Token &peek(int k = 1);

    Token next();

    bool eof();

private:
    FILE *fp;
    std::vector <Token> buf;

    Token read_one();
};
