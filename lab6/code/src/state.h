#ifndef STATE_H
#define STATE_H

#include "parser.h"

// --- Shared Global State for Printing ---
extern int action_seq;
extern char current_face_symbol[256];

// --- Printing Function Prototypes ---

// Updates the current input symbol being processed.
void set_face_symbol(const char* s);

// Prints a move action (matching a terminal).
void print_move(const char* stack_top_token_name);

// Prints a reduction action (applying a production rule).
void print_reduction(int rule_no, const char* lhs_str, const char* rhs_str);

// Prints the final accept message.
void print_accept();

// Prints an error message.
void print_error(const char* message);

// --- Name Conversion Prototypes ---
const char* token_type_to_string(TokenType type);
const char* non_terminal_to_string(NonTerminal nt);

#endif // STATE_H
