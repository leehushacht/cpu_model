#include <stdio.h>
#include "base_parser.h"
#include "line.h"
#include "instruction_table.h"
#include "pass1.h"
#include "symbol_table.h"
#include "pass2.h"
#include "errors.h"

static FILE *f = NULL;

static int open_file(char *arg)
{
    f = fopen(arg, "r");
    if (f == NULL)
    {
        printf("can't open %s\n", arg);
        return 2;
    }
    return 0;
}

// Usage:  ./assembler file.asm      (or:  ./assembler < file.asm)
int main(int argc, char **argv)
{
    f = stdin;
    if (argc > 1)
    {
        if(open_file(argv[1]) > 0)
        {
            return 2;
        }
    }

    int n_lines = 0;
    Line *lines = parse_lines(&n_lines, f);

    fill_instruction_table();
    pass1_lines(lines, n_lines);
    print_lines(lines, n_lines);

    // pass 2 only when the parser and pass 1 found no errors
    if (get_errors_count() == 0)
    {
        pass2_lines(lines, n_lines);
        pass2_print_bytes(lines, n_lines);
    }

    // all the errors, once, sorted by line
    int errors = get_errors_count();
    printf("\n");
    print_errors();
    printf("\n%d lines, %d errors\n", n_lines, errors);

    // free only after the passes are done with the lines
    free_all_errors();
    free_symbol_table();
    free_lines(lines, n_lines);
    if (f != stdin)
        fclose(f);

    return (errors == 0) ? 0 : 1;
}