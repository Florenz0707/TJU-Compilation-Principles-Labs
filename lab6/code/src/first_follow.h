#ifndef FIRST_FOLLOW_H
#define FIRST_FOLLOW_H

#include "parser.h"
#include <stdbool.h>

#define NUM_TERMINALS 288

extern bool first_sets[NUM_NON_TERMINALS][NUM_TERMINALS];
extern bool follow_sets[NUM_NON_TERMINALS][NUM_TERMINALS];
extern bool first_set_has_epsilon[NUM_NON_TERMINALS];

void compute_first_and_follow_sets();

#endif // FIRST_FOLLOW_H
