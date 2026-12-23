#ifndef LINE_H
#define LINE_H

#include <stdlib.h>
#include <string.h>
#include "token.h"
#include <stdbool.h>
#include <stdint.h>

struct InstrForm;  

typedef enum {
    DIST_NONE,      // nothing written: pass 1 chooses
    DIST_SHORT,     // jmp short x
    DIST_NEAR,      // jmp near ptr x
    DIST_FAR        // jmp far ptr x,  proc main far
} Distance;

typedef enum {
    SIZE_NONE,      // unknown (a number like 5)
    SIZE_BYTE = 1,
    SIZE_WORD = 2,
    SIZE_DWORD = 4
} Size;

typedef enum {
    OP_REG8,
    OP_REG16,
    OP_SREG,
    OP_NUMBER,
    OP_NAME,
    OP_STRING,
    OP_MEM,
    OP_Q,
    OP_AT_DATA,
    OP_DUP,
    OP_FAR_ADDR
} OperandKind;

typedef struct {
    uint16_t segment;
    uint16_t offset;
} FarAddr;

typedef struct {
    Register_16 regs[2];
    int n_regs;
    int seg;          // es: override, or -1
    long disp;         // the number part:  +4
    char *disp_name;    // the name part:    [var]
} Mem;

typedef struct Operand {
    OperandKind kind;
    Size access_size;
    bool is_offset;         // offset msg
    Distance distance;      // short / near / far, for jump targets and proc names
    int reg;                // register number (which enum depends on kind)
    long val;               // number value, or dup count
    char *text;             // name or string, or the dup count when it is a constant
    FarAddr far_addr;       // only for OP_FAR_ADDR
    Mem mem;                // only for OP_MEM
    struct Operand *inner;  // only for OP_DUP: what is repeated
} Operand;

typedef struct {
    int line_no;
    char *label;            // "start", or NULL
    TokenType head_type;    // T_NAME for an instruction, T_DB / T_PROC / T_EQUAL / ... for directives, T_EOF if none
    char *head;             // the instruction word: "mov". NULL for directives
    Operand *ops;           // the list (grows as needed)
    int n_ops;
    bool failed;            // the line had an error

    // filled by pass 1
    uint16_t address;
    uint16_t size;

    const struct InstrForm *form;
} Line;

void operand_free(Operand *op);
void line_free(Line *ln);
void print_operand(const Operand *op);
void print_line(const Line *ln);
void print_lines(const Line *lines, int n_lines);
void free_lines(Line *lines, int n_lines);
#endif
