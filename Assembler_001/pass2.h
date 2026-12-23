#ifndef PASS2_H
#define PASS2_H
#include <stdbool.h>
#include "line.h"

bool pass2_lines(Line *lines, int n_lines);
int pass2_errors(void);
void pass2_print_bytes(const Line *lines, int n_lines);   // the bytes of every line, for checking

#endif