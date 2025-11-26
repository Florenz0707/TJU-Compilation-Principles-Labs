#ifndef GRAMMAR_H
#define GRAMMAR_H

#include "parser.h"

// Represents a production rule: Head -> Body
typedef struct {
    NonTerminal head;
    Symbol* body;
    int body_length;
} ProductionRule;

// Global array holding all grammar rules
extern ProductionRule grammar_rules[];
extern const int NUM_RULES;

// Function to initialize the grammar rules
void initialize_grammar();

#endif // GRAMMAR_H
