#ifndef INSTRUCTION_TABLE_H
#define INSTRUCTION_TABLE_H
#include <stdint.h>
#include <stdbool.h>

#define MAX_FORMS  16    // mov has the most: 14
#define MAX_INSTRS 64    // 58 used

typedef enum {
    NONE,       // empty slot
    REG8, REG16, SREG,
    IMM,        // number, constant, 'A', offset x, @data
    IMM8S,      // a number known now that fits -128..127   (the short 83 form)
    RM8, RM16,  // register or memory of that size
    ACC8,       // only al                                  (short forms)
    ACC16,      // only ax                                  (short forms)
    MOFFS,      // [name] or [number], no registers          (A0-A3)
    MEM32,      // dword memory                              (jmp [dword ptr far_ptr])
    LBL_REL8,   // label for je/loop/jcxz (always short, range checked in pass 2)
    LBL_SHORT,  // jmp: 'short' written, or a known label behind you that is close
    LBL_NEAR,   // jmp/call to a label, no 'far'
    LBL_FAR,    // 'far' written, or a far proc
    FAR_ADDR    // 1234h:5678h
} OpType;


typedef struct InstrForm{
    OpType ops[2];
    uint8_t opcode;
    bool is_ModRM;
    int digit;       // fixed number for ModRM's reg field, -1 if none
    int imm_size;
} InstrForm;

typedef struct {
    const char *name;
    int n_forms;
    InstrForm forms[MAX_FORMS];
} Instruction;


void fill_instruction_table(void);

const Instruction* get_instruction_data(const char *name);

#endif