#include <stdio.h>
#include <stdbool.h>
#include "base_parser.h"
#include "line.h"
#include "util.h"
#include "instruction_table.h"
#include "pass1.h"
#include "symbol_table.h"

// One row per line:  address  size  line  label  head  operands
static void print_row(const Line *ln)
{
    const char *head = "";
    if (ln->head_type == T_NAME)
        head = ln->head;
    else if (ln->head_type != T_EOF)
        head = token_name(ln->head_type);

    printf("%04X  %4d  %4d  %-10s %-8s", ln->address, ln->size, ln->line_no,
           ln->label ? ln->label : "", head);

    for (int i = 0; i < ln->n_ops; i++)
    {
        fputs(i == 0 ? " " : ", ", stdout);
        print_operand(&ln->ops[i]);
    }
    if (ln->failed)
        fputs("   <- FAILED", stdout);
    printf("\n");
}

// Usage:  ./assembler file.asm      (or:  ./assembler < file.asm)
int main(int argc, char **argv)
{
    FILE *f = stdin;
    if (argc > 1)
    {
        f = fopen(argv[1], "r");
        if (f == NULL)
        {
            printf("can't open %s\n", argv[1]);
            return 2;
        }
    }
    parser_open(f);

    Line *lines = NULL;                 // all the lines, for pass 1 and pass 2
    int   n_lines = 0;
    Line  ln;

    while (parse_line(&ln))
    {
        // keep failed lines too: pass 1 still needs their labels
        bool empty = (ln.label == NULL && ln.head_type == T_EOF && !ln.failed);
        if (empty)
        {
            line_free(&ln);
            continue;
        }
        lines = xrealloc(lines, (n_lines + 1) * sizeof(Line));
        lines[n_lines] = ln;            // the array owns the line's memory now
        n_lines++;
    }

    fill_instruction_table();
    pass1_lines(lines, n_lines);

    printf("\nADDR  SIZE  LINE  LABEL      HEAD     OPERANDS\n");
    for (int i = 0; i < n_lines; i++)
        print_row(&lines[i]);

    int errors = parser_errors() + pass1_errors();
    printf("\n%d lines, %d parser errors, %d pass 1 errors\n",
           n_lines, parser_errors(), pass1_errors());

    // free only after the passes are done with the lines
    free_symbol_table();
    for (int i = 0; i < n_lines; i++)
        line_free(&lines[i]);
    free(lines);
    parser_close();
    if (f != stdin)
        fclose(f);

    return (errors == 0) ? 0 : 1;
}