#include "parser.h"
#include "lexer.h"
#include "grammar.h"
#include "first_follow.h"
#include "state.h"
#include <stdio.h>
#include <stdlib.h>

#define STACK_SIZE 1024

static Symbol parsing_stack[STACK_SIZE];
static int stack_top = -1;
static Token current_token;

void push(Symbol s) {
    if (stack_top < STACK_SIZE - 1) parsing_stack[++stack_top] = s;
    else { fprintf(stderr, "Stack overflow\n"); exit(1); }
}

Symbol pop() {
    if (stack_top >= 0) return parsing_stack[stack_top--];
    else { fprintf(stderr, "Stack underflow\n"); exit(1); }
}

Symbol peek() {
    if (stack_top >= 0) return parsing_stack[stack_top];
    return (Symbol){.type = SYMBOL_TERMINAL, .value.terminal = END_OF_FILE};
}

int parsing_table[NUM_NON_TERMINALS][NUM_TERMINALS];

void build_parsing_table() {
    for (int i = 0; i < NUM_NON_TERMINALS; i++) {
        for (int j = 0; j < NUM_TERMINALS; j++) parsing_table[i][j] = -1;
    }

    for (int i = 0; i < NUM_RULES; i++) {
        ProductionRule rule = grammar_rules[i];
        NonTerminal A = rule.head;
        bool first_of_alpha_has_epsilon = false;

        if (rule.body_length == 0) {
            first_of_alpha_has_epsilon = true;
        } else {
            bool all_body_has_epsilon = true;
            for (int j = 0; j < rule.body_length; j++) {
                Symbol B = rule.body[j];
                if (B.type == SYMBOL_TERMINAL) {
                    if (parsing_table[A][B.value.terminal] == -1) parsing_table[A][B.value.terminal] = i;
                    all_body_has_epsilon = false;
                    break;
                } else {
                    for (int k = 0; k < NUM_TERMINALS; k++) {
                        if (first_sets[B.value.non_terminal][k]) {
                            if (parsing_table[A][k] == -1) parsing_table[A][k] = i;
                        }
                    }
                    if (!first_set_has_epsilon[B.value.non_terminal]) {
                        all_body_has_epsilon = false;
                        break;
                    }
                }
            }
            if (all_body_has_epsilon) first_of_alpha_has_epsilon = true;
        }

        if (first_of_alpha_has_epsilon) {
            for (int j = 0; j < NUM_TERMINALS; j++) {
                if (follow_sets[A][j]) {
                    if (parsing_table[A][j] == -1) parsing_table[A][j] = i;
                }
            }
        }
    }
}

void parse(const char* source_code) {
    compute_first_and_follow_sets();
    build_parsing_table();

    init_lexer(source_code);
    stack_top = -1;
    action_seq = 0;

    push((Symbol){.type = SYMBOL_TERMINAL, .value.terminal = END_OF_FILE});
    push((Symbol){.type = SYMBOL_NON_TERMINAL, .value.non_terminal = NT_Program});

    current_token = get_next_token();

    while (stack_top != -1) {
        Symbol top = peek();

        if (top.type == SYMBOL_TERMINAL) {
            if (top.value.terminal == current_token.type) {
                if (top.value.terminal == END_OF_FILE) break; // Accept on EOF match
                pop();
                print_move(token_type_to_string(current_token.type));
                free_token(current_token);
                current_token = get_next_token();
            } else {
                print_error("error");
                free_token(current_token);
                return;
            }
        } else { // Non-terminal
            int rule_idx = parsing_table[top.value.non_terminal][current_token.type];

            if (rule_idx != -1) {
                pop();
                ProductionRule rule = grammar_rules[rule_idx];

                // Simplified printing for reduction
                const char* lhs_str = non_terminal_to_string(rule.head);
                const char* rhs_str = "";
                if (rule.body_length > 0) {
                    if (rule.body[0].type == SYMBOL_TERMINAL) {
                        rhs_str = token_type_to_string(rule.body[0].value.terminal);
                    } else {
                        rhs_str = non_terminal_to_string(rule.body[0].value.non_terminal);
                    }
                }
                print_reduction(rule_idx, lhs_str, rhs_str);

                for (int j = rule.body_length - 1; j >= 0; j--) {
                    push(rule.body[j]);
                }
            } else {
                // Epsilon fallback: if epsilon in FIRST(top) and lookahead in FOLLOW(top)
                NonTerminal A = top.value.non_terminal;
                if (first_set_has_epsilon[A] && follow_sets[A][current_token.type]) {
                    pop();
                    print_reduction(-1, non_terminal_to_string(A), "");
                    continue; // do not consume input
                }
                print_error("error");
                free_token(current_token);
                return;
            }
        }
    }

    if (current_token.type == END_OF_FILE) {
        print_accept();
    }
    free_token(current_token);
}
