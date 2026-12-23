#ifndef PASS1_H
#define PASS1_H
#include "line.h"



bool pass1_lines(Line *lines, int n_lines);

int pass1_errors(void);

uint16_t displacement_size(const Operand *op);

#endif