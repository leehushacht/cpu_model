#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "line.h"


static const char *reg8_names[]  = { "al", "cl", "dl", "bl", "ah", "ch", "dh", "bh" };
static const char *reg16_names[] = { "ax", "cx", "dx", "bx", "sp", "bp", "si", "di" };
static const char *sreg_names[]  = { "es", "cs", "ss", "ds" };


static const char *size_name(Size s)
{
    switch (s)
    {
    case SIZE_BYTE:  return "byte ";
    case SIZE_WORD:  return "word ";
    case SIZE_DWORD: return "dword ";
    default:         return "";
    }
}

static const char *distance_name(Distance d)
{
    switch (d)
    {
    case DIST_SHORT: return "short ";
    case DIST_NEAR:  return "near ";
    case DIST_FAR:   return "far ";
    default:         return "";
    }
}


// Frees what an operand owns (not the operand itself)
void operand_free(Operand *op)
{
    free(op->text);
    free(op->mem.disp_name);
    if (op->inner != NULL)          // dup: free what is repeated (can be another dup)
    {
        operand_free(op->inner);
        free(op->inner);
    }
    memset(op, 0, sizeof *op);
}

// Frees everything a line owns
void line_free(Line *ln)
{
    free(ln->label);
    free(ln->head);
    for (int i = 0; i < ln->n_ops; i++)
        operand_free(&ln->ops[i]);
    free(ln->ops);
    memset(ln, 0, sizeof *ln);
}

// Prints one operand, without a newline:   MEM word [es: bx+si+num_word+4]
void print_operand(const Operand *op)
{
    switch (op->kind)
    {
    case OP_REG8:    printf("REG8 %s",  reg8_names[op->reg]);  break;
    case OP_REG16:   printf("REG16 %s", reg16_names[op->reg]); break;
    case OP_SREG:    printf("SREG %s",  sreg_names[op->reg]);  break;
    case OP_NUMBER:  printf("NUM %ld", op->val);               break;
    case OP_STRING:  printf("STR '%s'", op->text);             break;
    case OP_Q:       printf("?");                              break;
    case OP_AT_DATA: printf("@DATA");                          break;

    case OP_NAME:
        printf("NAME %s%s%s", distance_name(op->distance),
               op->is_offset ? "offset " : "", op->text);
        break;

    case OP_FAR_ADDR:
        printf("FAR_ADDR %04X:%04X", op->far_addr.segment, op->far_addr.offset);
        break;

    case OP_MEM:
    {
        printf("MEM %s[", size_name(op->access_size));
        if (op->mem.seg != -1)
            printf("%s: ", sreg_names[op->mem.seg]);
        bool first = true;                      // nothing printed inside [ ] yet
        for (int i = 0; i < op->mem.n_regs; i++)
        {
            printf("%s%s", first ? "" : "+", reg16_names[op->mem.regs[i]]);
            first = false;
        }
        if (op->mem.disp_name != NULL)
        {
            printf("%s%s", first ? "" : "+", op->mem.disp_name);
            first = false;
        }
        if (op->mem.disp != 0 || first)
            printf(first ? "%ld" : "%+ld", op->mem.disp);   // %+ld prints the sign: +4, -2
        printf("]");
        break;
    }

    case OP_DUP:
        if (op->text != NULL)
            printf("DUP %s x (", op->text);     // count is a constant: SCREEN_W dup (...)
        else
            printf("DUP %ld x (", op->val);
        print_operand(op->inner);               // what is repeated (can be another dup)
        printf(")");
        break;
    }
}

// Prints a whole line:  label, head, then one operand per row
void print_line(const Line *ln)
{
    printf("%3d:%s", ln->line_no, ln->failed ? "  FAILED" : "");
    if (ln->label != NULL)
        printf("  label=%s", ln->label);
    if (ln->head_type == T_NAME)
        printf("  instr=%s", ln->head);
    else if (ln->head_type != T_EOF)
        printf("  directive=%s", token_name(ln->head_type));
    printf("\n");

    for (int i = 0; i < ln->n_ops; i++)
    {
        printf("       operand: ");
        print_operand(&ln->ops[i]);
        printf("\n");
    }
}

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

// The whole table: a header, then one row per line
void print_lines(const Line *lines, int n_lines)
{
    printf("\nADDR  SIZE  LINE  LABEL      HEAD     OPERANDS\n");
    for (int i = 0; i < n_lines; i++)
        print_row(&lines[i]);
}

void free_lines(Line *lines, int n_lines)
{
    for (int i = 0; i < n_lines; i++)
        line_free(&lines[i]);
    free(lines);
}