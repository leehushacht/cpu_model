#ifndef PASS2_H
#define PASS2_H
#include <stdbool.h>
#include "line.h"

void pass2_lines(Line *lines, int n_lines);
void pass2_print_bytes(const Line *lines, int n_lines);   // the bytes of every line, for checking

#endif