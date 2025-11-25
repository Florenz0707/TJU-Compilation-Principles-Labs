#include "tokens.h"
#include <iostream>

int g_action_seq = 0;
std::string g_current_face_symbol;

void set_face_symbol(const std::string &s) {
    g_current_face_symbol = s;
}

void print_line(const std::string &stack_top, const std::string &face, const std::string &act) {
    ++g_action_seq;
    std::cout << g_action_seq << "\t" << stack_top << "#" << face << "\t" << act << "\n";
}

void print_move(const std::string &token_name) {
    print_line(token_name, g_current_face_symbol, "move");
}

void print_reduction(const std::string &lhs, const std::string &rhs_face) {
    print_line(lhs, rhs_face, "reduction");
}

void print_accept() {
    print_line("Program", "EOF", "accept");
}

void print_error_line() {
    print_line("Program", g_current_face_symbol, "error");
}
