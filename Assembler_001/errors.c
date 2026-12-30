#include "errors.h"
#include "util.h"
#include "string.h"
#include "stdlib.h"
#include <stdio.h>
#include <stdarg.h>
#include <ctype.h>

#define SIZE_TEXT 256

static Error *error_list = NULL;
static int error_n = 0;


void add_error(int line, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    
    char text[SIZE_TEXT];
    vsnprintf(text, SIZE_TEXT, fmt, args);

    va_end(args);

    error_list = xrealloc(error_list, sizeof(Error)*(error_n+1));
    error_list[error_n].text = xmalloc(sizeof(char) * (strlen(text) + 1));
    error_list[error_n].line = line;
    strcpy(error_list[error_n].text, text);
    error_n++;
}


Error* get_errors()
{
    return error_list;
}

int get_errors_count()
{
    return error_n;
}

void free_all_errors()
{
    for (int i = 0; i < error_n; i++)
    {
        free(error_list[i].text);
    }
    free(error_list);
    error_list = NULL;
    error_n = 0;
}

// Sorts the errors by line number. Insertion sort: errors on the same line
// keep the order they were added in, and the list is short.
static void sort_errors_by_line(void)
{
    for (int i = 1; i < error_n; i++)
    {
        Error cur = error_list[i];
        int j = i - 1;
        while (j >= 0 && error_list[j].line > cur.line)     // '>' not '>=': equal lines stay in order
        {
            error_list[j + 1] = error_list[j];              // move the bigger one up
            j--;
        }
        error_list[j + 1] = cur;
    }
}

// Prints all the errors, sorted by line:   error: line 17: name 'msg' is already defined (line 16)
// An error with no line (line 0 or less) is printed without one:   error: missing END ...
void print_errors(void)
{
    sort_errors_by_line();
    for (int i = 0; i < error_n; i++)
    {
        if (error_list[i].line > 0)
            printf("error: line %d: %s\n", error_list[i].line, error_list[i].text);
        else
            printf("error: %s\n", error_list[i].text);
    }
}