#ifndef PARSER_H
#define PARSER_H

#include <stdio.h>
#include <stdbool.h>
#include "line.h"

Line* parse_lines(int *num_lines, FILE *f);

#endif
