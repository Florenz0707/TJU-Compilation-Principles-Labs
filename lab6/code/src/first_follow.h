#ifndef FIRST_FOLLOW_H
#define FIRST_FOLLOW_H

#include "parser.h"
#include <stdbool.h>

// The number of terminals to consider for the sets.
// We'll use 288, which is the highest token value from parser.tab.h + 1.
#define NUM_TERMINALS 288

// Data structures to hold the FIRST and FOLLOW sets.
// first_sets[NonTerminal][Terminal] is true if Terminal is in FIRST(NonTerminal).
// follow_sets[NonTerminal][Terminal] is true if Terminal is in FOLLOW(NonTerminal).
extern bool first_sets[NT_constExp + 1][NUM_TERMINALS];
extern bool follow_sets[NT_constExp + 1][NUM_TERMINALS];

// Special value for epsilon in the sets.
// We can't use a real token value, so we'll handle it separately.
extern bool first_set_has_epsilon[NT_constExp + 1];

// Function to compute the FIRST and FOLLOW sets for the grammar.
void compute_first_and_follow_sets();

#endif // FIRST_FOLLOW_H
