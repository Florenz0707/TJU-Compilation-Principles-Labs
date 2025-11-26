#include "lexer.h"
#include "state.h" // Include the new state header
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

// Use _stricmp for case-insensitive comparison on Windows
#ifdef _WIN32
#define strcasecmp _stricmp
#else
#include <strings.h>
#endif

static const char* source_code;
static int current_pos = 0;
static int current_line = 1;

// Helper to create a token
static Token make_token(TokenType type, const char* text, int length) {
    char* token_text = (char*)malloc(length + 1);
    if (!token_text) {
        fprintf(stderr, "Memory allocation failed in make_token\n");
        exit(1);
    }
    strncpy(token_text, text, length);
    token_text[length] = '\0';
    return (Token){type, token_text, current_line};
}

// Helper to check for keywords (now case-insensitive)
static TokenType check_keyword(const char* text) {
    if (strcasecmp(text, "int") == 0) return KW_INT;
    if (strcasecmp(text, "void") == 0) return KW_VOID;
    if (strcasecmp(text, "return") == 0) return KW_RETURN;
    if (strcasecmp(text, "const") == 0) return KW_CONST;
    if (strcasecmp(text, "float") == 0) return KW_FLOAT;
    if (strcasecmp(text, "if") == 0) return KW_IF;
    if (strcasecmp(text, "else") == 0) return KW_ELSE;
    return IDENT;
}

void init_lexer(const char* source) {
    source_code = source;
    current_pos = 0;
    current_line = 1;
}

void free_token(Token token) {
    if (token.text != NULL) {
        free(token.text);
    }
}

Token get_next_token() {
    while (source_code[current_pos] != '\0') {
        char current_char = source_code[current_pos];

        if (isspace(current_char)) {
            if (current_char == '\n') current_line++;
            current_pos++;
            continue;
        }

        if (isalpha(current_char) || current_char == '_') {
            int start = current_pos;
            while (isalnum(source_code[current_pos]) || source_code[current_pos] == '_') {
                current_pos++;
            }
            int length = current_pos - start;
            char* text = (char*)malloc(length + 1);
            strncpy(text, &source_code[start], length);
            text[length] = '\0';
            TokenType type = check_keyword(text);
            Token token = make_token(type, text, length);
            set_face_symbol(token.text); // Update the face symbol
            free(text); // Free the temporary buffer
            return token;
        }

        if (isdigit(current_char)) {
            int start = current_pos;
            while (isdigit(source_code[current_pos])) current_pos++;
            if (source_code[current_pos] == '.') {
                current_pos++;
                while (isdigit(source_code[current_pos])) current_pos++;
                Token token = make_token(FLOATCONST, &source_code[start], current_pos - start);
                set_face_symbol(token.text);
                return token;
            }
            Token token = make_token(INTCONST, &source_code[start], current_pos - start);
            set_face_symbol(token.text);
            return token;
        }

        #define CHECK_TWO_CHAR_OP(c1, c2, tok, str) \
            if (source_code[current_pos] == c1 && source_code[current_pos + 1] == c2) { \
                current_pos += 2; Token t = make_token(tok, str, 2); set_face_symbol(t.text); return t; \
            }
        CHECK_TWO_CHAR_OP('=', '=', EQ, "=="); CHECK_TWO_CHAR_OP('!', '=', NEQ, "!=");
        CHECK_TWO_CHAR_OP('<', '=', LE, "<="); CHECK_TWO_CHAR_OP('>', '=', GE, ">=");
        CHECK_TWO_CHAR_OP('&', '&', AND, "&&"); CHECK_TWO_CHAR_OP('|', '|', OR, "||");

        #define CHECK_ONE_CHAR_OP(c, tok, str) \
            if (source_code[current_pos] == c) { \
                current_pos++; Token t = make_token(tok, str, 1); set_face_symbol(t.text); return t; \
            }
        CHECK_ONE_CHAR_OP('+', PLUS, "+"); CHECK_ONE_CHAR_OP('-', MINUS, "-");
        CHECK_ONE_CHAR_OP('*', MUL, "*"); CHECK_ONE_CHAR_OP('/', DIV, "/");
        CHECK_ONE_CHAR_OP('%', MOD, "%"); CHECK_ONE_CHAR_OP('=', ASSIGN, "=");
        CHECK_ONE_CHAR_OP('<', LT, "<"); CHECK_ONE_CHAR_OP('>', GT, ">");
        CHECK_ONE_CHAR_OP('!', NOT, "!"); CHECK_ONE_CHAR_OP('(', LPAREN, "(");
        CHECK_ONE_CHAR_OP(')', RPAREN, ")"); CHECK_ONE_CHAR_OP('{', LBRACE, "{");
        CHECK_ONE_CHAR_OP('}', RBRACE, "}"); CHECK_ONE_CHAR_OP(';', SEMI, ";");
        CHECK_ONE_CHAR_OP(',', COMMA, ",");

        // Unrecognized character
        Token err_token = make_token(ERROR, &current_char, 1);
        set_face_symbol(err_token.text);
        current_pos++;
        return err_token;
    }
    Token eof_token = make_token(END_OF_FILE, "EOF", 3);
    set_face_symbol(eof_token.text);
    return eof_token;
}
