#ifndef LEXER_H
#define LEXER_H

// Token types for the C-- language, based on ref/parser.tab.h
typedef enum {
    // Keywords
    KW_INT = 257,
    KW_VOID = 258,
    KW_RETURN = 259,
    KW_CONST = 260,
    KW_FLOAT = 261,
    KW_IF = 262,
    KW_ELSE = 263,

    // Identifiers and Constants
    IDENT = 264,
    INTCONST = 265,
    FLOATCONST = 266,

    // Operators
    PLUS = 267,
    MINUS = 268,
    MUL = 269,
    DIV = 270,
    MOD = 271,
    ASSIGN = 272,
    EQ = 273,
    NEQ = 274,
    LE = 275,
    GE = 276,
    LT = 277,
    GT = 278,
    AND = 279,
    OR = 280,
    NOT = 281,

    // Punctuators
    LPAREN = 282,
    RPAREN = 283,
    LBRACE = 284,
    RBRACE = 285,
    SEMI = 286,
    COMMA = 287,

    // Special tokens for the parser
    END_OF_FILE = 0, // Using 0 for EOF is common
    ERROR = -1       // Using -1 for error
} TokenType;

// Structure to hold token information
typedef struct {
    TokenType type;
    char* text;       // The actual text of the token (e.g., variable name, number)
    int line;         // The line number where the token was found
} Token;

// Function prototypes for the lexer
void init_lexer(const char* source_code);
Token get_next_token();
void free_token(Token token);
const char* token_to_string(TokenType type);

#endif // LEXER_H
