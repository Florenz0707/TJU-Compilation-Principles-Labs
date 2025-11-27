#include "first_follow.h"
#include "grammar.h"
#include <stdio.h>
#include <stdbool.h>

// Global storage for the FIRST and FOLLOW sets
bool first_sets[NUM_NON_TERMINALS][NUM_TERMINALS];
bool follow_sets[NUM_NON_TERMINALS][NUM_TERMINALS];
bool first_set_has_epsilon[NUM_NON_TERMINALS];

// --- Helper to add to a set, returns true if changed ---
bool add_to_set(bool set[], int terminal) {
    if (!set[terminal]) {
        set[terminal] = true;
        return true;
    }
    return false;
}

// --- Function to compute FIRST sets ---
void compute_first_sets() {
    for (int i = 0; i < NUM_NON_TERMINALS; i++) {
        for (int j = 0; j < NUM_TERMINALS; j++) first_sets[i][j] = false;
        first_set_has_epsilon[i] = false;
    }

    bool changed = true;
    while (changed) {
        changed = false;
        for (int i = 0; i < NUM_RULES; i++) {
            ProductionRule rule = grammar_rules[i];
            NonTerminal head = rule.head;
            if (rule.body_length == 0) {
                if (!first_set_has_epsilon[head]) { first_set_has_epsilon[head] = true; changed = true; }
                continue;
            }
            bool all_previous_epsilon = true;
            for (int j = 0; j < rule.body_length; j++) {
                Symbol symbol = rule.body[j];
                if (symbol.type == SYMBOL_TERMINAL) {
                    if (add_to_set(first_sets[head], symbol.value.terminal)) changed = true;
                    all_previous_epsilon = false;
                    break;
                } else {
                    NonTerminal nt_body = symbol.value.non_terminal;
                    for (int k = 0; k < NUM_TERMINALS; k++) {
                        if (first_sets[nt_body][k] && add_to_set(first_sets[head], k)) changed = true;
                    }
                    if (!first_set_has_epsilon[nt_body]) {
                        all_previous_epsilon = false;
                        break;
                    }
                }
            }
            if (all_previous_epsilon && !first_set_has_epsilon[head]) {
                first_set_has_epsilon[head] = true;
                changed = true;
            }
        }
    }
    printf("FIRST sets computed.\n");
}

// --- Function to compute FOLLOW sets ---
void compute_follow_sets() {
    for (int i = 0; i < NUM_NON_TERMINALS; i++) {
        for (int j = 0; j < NUM_TERMINALS; j++) follow_sets[i][j] = false;
    }

    // Rule 1: Add EOF to FOLLOW(StartSymbol)
    follow_sets[NT_Program][END_OF_FILE] = true;

    bool changed = true;
    while (changed) {
        changed = false;
        for (int i = 0; i < NUM_RULES; i++) {
            ProductionRule rule = grammar_rules[i];
            NonTerminal head = rule.head;

            for (int j = 0; j < rule.body_length; j++) {
                Symbol B = rule.body[j];
                if (B.type == SYMBOL_TERMINAL) continue;

                // For a rule A -> ...B C..., add FIRST(C) to FOLLOW(B)
                bool all_beta_epsilon = true;
                for (int k = j + 1; k < rule.body_length; k++) {
                    Symbol C = rule.body[k];
                    if (C.type == SYMBOL_TERMINAL) {
                        if (add_to_set(follow_sets[B.value.non_terminal], C.value.terminal)) changed = true;
                        all_beta_epsilon = false;
                        break;
                    } else {
                        for (int l = 0; l < NUM_TERMINALS; l++) {
                            if (first_sets[C.value.non_terminal][l] && add_to_set(follow_sets[B.value.non_terminal], l)) changed = true;
                        }
                        if (!first_set_has_epsilon[C.value.non_terminal]) {
                            all_beta_epsilon = false;
                            break;
                        }
                    }
                }

                // If C... can be epsilon or B is the last symbol, add FOLLOW(A) to FOLLOW(B)
                if (all_beta_epsilon) {
                    for (int k = 0; k < NUM_TERMINALS; k++) {
                        if (follow_sets[head][k] && add_to_set(follow_sets[B.value.non_terminal], k)) changed = true;
                    }
                }
            }
        }
    }
    printf("FOLLOW sets computed.\n");
}

void compute_first_and_follow_sets() {
    initialize_grammar();
    compute_first_sets();
    compute_follow_sets();
}
