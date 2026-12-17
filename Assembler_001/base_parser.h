#ifndef PARSER_H
#define PARSER_H

#include <stdio.h>
#include <stdbool.h>
#include "line.h"

void parser_open(FILE *f);      // which file to read
bool parse_line(Line *out);     // the next line into *out; false at end of file
int  parser_errors(void);       // how many errors so far
void parser_close(void);        // frees what the parser and the lexer still hold

#endif
