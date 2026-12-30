#ifndef ERRORS_H
#define ERRORS_H

typedef struct Error
{
    int line;
    char *text;
} Error;

void add_error(int line, const char *fmt, ...);

Error* get_errors();

void free_all_errors();

int get_errors_count();

void print_errors(void);

#endif
