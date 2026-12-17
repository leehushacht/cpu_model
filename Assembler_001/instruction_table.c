#include "instruction_table.h"
#include <string.h>
#include <strings.h>

static Instruction instr_table[MAX_INSTRS];
static int         n_instrs = 0;

void fill_instruction_table(void)
{
    //       op1        op2       opcode ModRM  digit imm
    instr_table[0] = (Instruction){ "mov", 14, {
        { { ACC8,      MOFFS }, 0xA0, false, -1, 2 },   // mov al, [num_byte]
        { { ACC16,     MOFFS }, 0xA1, false, -1, 2 },   // mov ax, [num_word]
        { { MOFFS,     ACC8  }, 0xA2, false, -1, 2 },   // mov [num_byte], al
        { { MOFFS,     ACC16 }, 0xA3, false, -1, 2 },   // mov [num_word], ax
        { { REG8,      IMM   }, 0xB0, false, -1, 1 },   // mov al, 5      (B0 + reg)
        { { REG16,     IMM   }, 0xB8, false, -1, 2 },   // mov ax, 5      (B8 + reg)
        { { RM8,       REG8  }, 0x88, true,  -1, 0 },   // mov [bx], al
        { { RM16,      REG16 }, 0x89, true,  -1, 0 },   // mov [bx], ax
        { { REG8,      RM8   }, 0x8A, true,  -1, 0 },   // mov al, [bx]
        { { REG16,     RM16  }, 0x8B, true,  -1, 0 },   // mov ax, [bx]
        { { RM16,      SREG  }, 0x8C, true,  -1, 0 },   // mov ax, ds
        { { SREG,      RM16  }, 0x8E, true,  -1, 0 },   // mov ds, ax
        { { RM8,       IMM   }, 0xC6, true,   0, 1 },   // mov [byte bx], 5
        { { RM16,      IMM   }, 0xC7, true,   0, 2 },   // mov [word bx], 5
    }};

    instr_table[1] = (Instruction){ "add", 9, {
        { { RM8,       REG8  }, 0x00, true,  -1, 0 },   // add [bx], al
        { { RM16,      REG16 }, 0x01, true,  -1, 0 },   // add [bx], ax
        { { REG8,      RM8   }, 0x02, true,  -1, 0 },   // add al, [bx]
        { { REG16,     RM16  }, 0x03, true,  -1, 0 },   // add ax, [bx]
        { { ACC8,      IMM   }, 0x04, false, -1, 1 },   // add al, 5
        { { RM8,       IMM   }, 0x80, true,   0, 1 },   // add [byte bx], 5
        { { RM16,      IMM8S }, 0x83, true,   0, 1 },   // add cx, 5   (-128..127)
        { { ACC16,     IMM   }, 0x05, false, -1, 2 },   // add ax, 300
        { { RM16,      IMM   }, 0x81, true,   0, 2 },   // add cx, 300
    }};

    instr_table[2] = (Instruction){ "or", 9, {
        { { RM8,       REG8  }, 0x08, true,  -1, 0 },   // or [bx], al
        { { RM16,      REG16 }, 0x09, true,  -1, 0 },   // or [bx], ax
        { { REG8,      RM8   }, 0x0A, true,  -1, 0 },   // or al, [bx]
        { { REG16,     RM16  }, 0x0B, true,  -1, 0 },   // or ax, [bx]
        { { ACC8,      IMM   }, 0x0C, false, -1, 1 },   // or al, 5
        { { RM8,       IMM   }, 0x80, true,   1, 1 },   // or [byte bx], 5
        { { RM16,      IMM8S }, 0x83, true,   1, 1 },   // or cx, 5   (-128..127)
        { { ACC16,     IMM   }, 0x0D, false, -1, 2 },   // or ax, 300
        { { RM16,      IMM   }, 0x81, true,   1, 2 },   // or cx, 300
    }};

    instr_table[3] = (Instruction){ "adc", 9, {
        { { RM8,       REG8  }, 0x10, true,  -1, 0 },   // adc [bx], al
        { { RM16,      REG16 }, 0x11, true,  -1, 0 },   // adc [bx], ax
        { { REG8,      RM8   }, 0x12, true,  -1, 0 },   // adc al, [bx]
        { { REG16,     RM16  }, 0x13, true,  -1, 0 },   // adc ax, [bx]
        { { ACC8,      IMM   }, 0x14, false, -1, 1 },   // adc al, 5
        { { RM8,       IMM   }, 0x80, true,   2, 1 },   // adc [byte bx], 5
        { { RM16,      IMM8S }, 0x83, true,   2, 1 },   // adc cx, 5   (-128..127)
        { { ACC16,     IMM   }, 0x15, false, -1, 2 },   // adc ax, 300
        { { RM16,      IMM   }, 0x81, true,   2, 2 },   // adc cx, 300
    }};

    instr_table[4] = (Instruction){ "sbb", 9, {
        { { RM8,       REG8  }, 0x18, true,  -1, 0 },   // sbb [bx], al
        { { RM16,      REG16 }, 0x19, true,  -1, 0 },   // sbb [bx], ax
        { { REG8,      RM8   }, 0x1A, true,  -1, 0 },   // sbb al, [bx]
        { { REG16,     RM16  }, 0x1B, true,  -1, 0 },   // sbb ax, [bx]
        { { ACC8,      IMM   }, 0x1C, false, -1, 1 },   // sbb al, 5
        { { RM8,       IMM   }, 0x80, true,   3, 1 },   // sbb [byte bx], 5
        { { RM16,      IMM8S }, 0x83, true,   3, 1 },   // sbb cx, 5   (-128..127)
        { { ACC16,     IMM   }, 0x1D, false, -1, 2 },   // sbb ax, 300
        { { RM16,      IMM   }, 0x81, true,   3, 2 },   // sbb cx, 300
    }};

    instr_table[5] = (Instruction){ "and", 9, {
        { { RM8,       REG8  }, 0x20, true,  -1, 0 },   // and [bx], al
        { { RM16,      REG16 }, 0x21, true,  -1, 0 },   // and [bx], ax
        { { REG8,      RM8   }, 0x22, true,  -1, 0 },   // and al, [bx]
        { { REG16,     RM16  }, 0x23, true,  -1, 0 },   // and ax, [bx]
        { { ACC8,      IMM   }, 0x24, false, -1, 1 },   // and al, 5
        { { RM8,       IMM   }, 0x80, true,   4, 1 },   // and [byte bx], 5
        { { RM16,      IMM8S }, 0x83, true,   4, 1 },   // and cx, 5   (-128..127)
        { { ACC16,     IMM   }, 0x25, false, -1, 2 },   // and ax, 300
        { { RM16,      IMM   }, 0x81, true,   4, 2 },   // and cx, 300
    }};

    instr_table[6] = (Instruction){ "sub", 9, {
        { { RM8,       REG8  }, 0x28, true,  -1, 0 },   // sub [bx], al
        { { RM16,      REG16 }, 0x29, true,  -1, 0 },   // sub [bx], ax
        { { REG8,      RM8   }, 0x2A, true,  -1, 0 },   // sub al, [bx]
        { { REG16,     RM16  }, 0x2B, true,  -1, 0 },   // sub ax, [bx]
        { { ACC8,      IMM   }, 0x2C, false, -1, 1 },   // sub al, 5
        { { RM8,       IMM   }, 0x80, true,   5, 1 },   // sub [byte bx], 5
        { { RM16,      IMM8S }, 0x83, true,   5, 1 },   // sub cx, 5   (-128..127)
        { { ACC16,     IMM   }, 0x2D, false, -1, 2 },   // sub ax, 300
        { { RM16,      IMM   }, 0x81, true,   5, 2 },   // sub cx, 300
    }};

    instr_table[7] = (Instruction){ "xor", 9, {
        { { RM8,       REG8  }, 0x30, true,  -1, 0 },   // xor [bx], al
        { { RM16,      REG16 }, 0x31, true,  -1, 0 },   // xor [bx], ax
        { { REG8,      RM8   }, 0x32, true,  -1, 0 },   // xor al, [bx]
        { { REG16,     RM16  }, 0x33, true,  -1, 0 },   // xor ax, [bx]
        { { ACC8,      IMM   }, 0x34, false, -1, 1 },   // xor al, 5
        { { RM8,       IMM   }, 0x80, true,   6, 1 },   // xor [byte bx], 5
        { { RM16,      IMM8S }, 0x83, true,   6, 1 },   // xor cx, 5   (-128..127)
        { { ACC16,     IMM   }, 0x35, false, -1, 2 },   // xor ax, 300
        { { RM16,      IMM   }, 0x81, true,   6, 2 },   // xor cx, 300
    }};

    instr_table[8] = (Instruction){ "cmp", 9, {
        { { RM8,       REG8  }, 0x38, true,  -1, 0 },   // cmp [bx], al
        { { RM16,      REG16 }, 0x39, true,  -1, 0 },   // cmp [bx], ax
        { { REG8,      RM8   }, 0x3A, true,  -1, 0 },   // cmp al, [bx]
        { { REG16,     RM16  }, 0x3B, true,  -1, 0 },   // cmp ax, [bx]
        { { ACC8,      IMM   }, 0x3C, false, -1, 1 },   // cmp al, 5
        { { RM8,       IMM   }, 0x80, true,   7, 1 },   // cmp [byte bx], 5
        { { RM16,      IMM8S }, 0x83, true,   7, 1 },   // cmp cx, 5   (-128..127)
        { { ACC16,     IMM   }, 0x3D, false, -1, 2 },   // cmp ax, 300
        { { RM16,      IMM   }, 0x81, true,   7, 2 },   // cmp cx, 300
    }};

    instr_table[9] = (Instruction){ "inc", 3, {
        { { REG16,     NONE  }, 0x40, false, -1, 0 },   // inc ax        (40 + reg)
        { { RM8,       NONE  }, 0xFE, true,   0, 0 },   // inc [byte bx]
        { { RM16,      NONE  }, 0xFF, true,   0, 0 },   // inc [word bx]
    }};

    instr_table[10] = (Instruction){ "dec", 3, {
        { { REG16,     NONE  }, 0x48, false, -1, 0 },   // dec ax        (48 + reg)
        { { RM8,       NONE  }, 0xFE, true,   1, 0 },   // dec [byte bx]
        { { RM16,      NONE  }, 0xFF, true,   1, 0 },   // dec [word bx]
    }};

    instr_table[11] = (Instruction){ "push", 3, {
        { { SREG,      NONE  }, 0x06, false, -1, 0 },   // push es       (06 + sreg*8)
        { { REG16,     NONE  }, 0x50, false, -1, 0 },   // push ax       (50 + reg)
        { { RM16,      NONE  }, 0xFF, true,   6, 0 },   // push [word bx]
    }};

    instr_table[12] = (Instruction){ "pop", 3, {
        { { SREG,      NONE  }, 0x07, false, -1, 0 },   // pop ds        (07 + sreg*8, not cs)
        { { REG16,     NONE  }, 0x58, false, -1, 0 },   // pop ax        (58 + reg)
        { { RM16,      NONE  }, 0x8F, true,   0, 0 },   // pop [word bx]
    }};

    instr_table[13] = (Instruction){ "pushf", 1, {
        { { NONE,      NONE  }, 0x9C, false, -1, 0 },   // pushf
    }};

    instr_table[14] = (Instruction){ "popf", 1, {
        { { NONE,      NONE  }, 0x9D, false, -1, 0 },   // popf
    }};

    instr_table[15] = (Instruction){ "jmp", 6, {
        { { LBL_SHORT, NONE  }, 0xEB, false, -1, 1 },   // jmp short done
        { { LBL_NEAR,  NONE  }, 0xE9, false, -1, 2 },   // jmp done
        { { LBL_FAR,   NONE  }, 0xEA, false, -1, 4 },   // jmp far ptr done
        { { FAR_ADDR,  NONE  }, 0xEA, false, -1, 4 },   // jmp 1234h:5678h
        { { RM16,      NONE  }, 0xFF, true,   4, 0 },   // jmp [word bx]
        { { MEM32,     NONE  }, 0xFF, true,   5, 0 },   // jmp [dword ptr far_ptr]
    }};

    instr_table[16] = (Instruction){ "call", 5, {
        { { LBL_NEAR,  NONE  }, 0xE8, false, -1, 2 },   // call print
        { { LBL_FAR,   NONE  }, 0x9A, false, -1, 4 },   // call far print
        { { FAR_ADDR,  NONE  }, 0x9A, false, -1, 4 },   // call 1234h:5678h
        { { RM16,      NONE  }, 0xFF, true,   2, 0 },   // call [word bx]
        { { MEM32,     NONE  }, 0xFF, true,   3, 0 },   // call dword [bx]
    }};

    instr_table[17] = (Instruction){ "jo",     1, { { { LBL_REL8, NONE }, 0x70, false, -1, 1 } }};
    instr_table[18] = (Instruction){ "jno",    1, { { { LBL_REL8, NONE }, 0x71, false, -1, 1 } }};
    instr_table[19] = (Instruction){ "jb",     1, { { { LBL_REL8, NONE }, 0x72, false, -1, 1 } }};
    instr_table[20] = (Instruction){ "jc",     1, { { { LBL_REL8, NONE }, 0x72, false, -1, 1 } }};
    instr_table[21] = (Instruction){ "jnae",   1, { { { LBL_REL8, NONE }, 0x72, false, -1, 1 } }};
    instr_table[22] = (Instruction){ "jae",    1, { { { LBL_REL8, NONE }, 0x73, false, -1, 1 } }};
    instr_table[23] = (Instruction){ "jnb",    1, { { { LBL_REL8, NONE }, 0x73, false, -1, 1 } }};
    instr_table[24] = (Instruction){ "jnc",    1, { { { LBL_REL8, NONE }, 0x73, false, -1, 1 } }};
    instr_table[25] = (Instruction){ "je",     1, { { { LBL_REL8, NONE }, 0x74, false, -1, 1 } }};
    instr_table[26] = (Instruction){ "jz",     1, { { { LBL_REL8, NONE }, 0x74, false, -1, 1 } }};
    instr_table[27] = (Instruction){ "jne",    1, { { { LBL_REL8, NONE }, 0x75, false, -1, 1 } }};
    instr_table[28] = (Instruction){ "jnz",    1, { { { LBL_REL8, NONE }, 0x75, false, -1, 1 } }};
    instr_table[29] = (Instruction){ "jbe",    1, { { { LBL_REL8, NONE }, 0x76, false, -1, 1 } }};
    instr_table[30] = (Instruction){ "jna",    1, { { { LBL_REL8, NONE }, 0x76, false, -1, 1 } }};
    instr_table[31] = (Instruction){ "ja",     1, { { { LBL_REL8, NONE }, 0x77, false, -1, 1 } }};
    instr_table[32] = (Instruction){ "jnbe",   1, { { { LBL_REL8, NONE }, 0x77, false, -1, 1 } }};
    instr_table[33] = (Instruction){ "js",     1, { { { LBL_REL8, NONE }, 0x78, false, -1, 1 } }};
    instr_table[34] = (Instruction){ "jns",    1, { { { LBL_REL8, NONE }, 0x79, false, -1, 1 } }};
    instr_table[35] = (Instruction){ "jp",     1, { { { LBL_REL8, NONE }, 0x7A, false, -1, 1 } }};
    instr_table[36] = (Instruction){ "jpe",    1, { { { LBL_REL8, NONE }, 0x7A, false, -1, 1 } }};
    instr_table[37] = (Instruction){ "jnp",    1, { { { LBL_REL8, NONE }, 0x7B, false, -1, 1 } }};
    instr_table[38] = (Instruction){ "jpo",    1, { { { LBL_REL8, NONE }, 0x7B, false, -1, 1 } }};
    instr_table[39] = (Instruction){ "jl",     1, { { { LBL_REL8, NONE }, 0x7C, false, -1, 1 } }};
    instr_table[40] = (Instruction){ "jnge",   1, { { { LBL_REL8, NONE }, 0x7C, false, -1, 1 } }};
    instr_table[41] = (Instruction){ "jge",    1, { { { LBL_REL8, NONE }, 0x7D, false, -1, 1 } }};
    instr_table[42] = (Instruction){ "jnl",    1, { { { LBL_REL8, NONE }, 0x7D, false, -1, 1 } }};
    instr_table[43] = (Instruction){ "jle",    1, { { { LBL_REL8, NONE }, 0x7E, false, -1, 1 } }};
    instr_table[44] = (Instruction){ "jng",    1, { { { LBL_REL8, NONE }, 0x7E, false, -1, 1 } }};
    instr_table[45] = (Instruction){ "jg",     1, { { { LBL_REL8, NONE }, 0x7F, false, -1, 1 } }};
    instr_table[46] = (Instruction){ "jnle",   1, { { { LBL_REL8, NONE }, 0x7F, false, -1, 1 } }};
    instr_table[47] = (Instruction){ "loop",   1, { { { LBL_REL8, NONE }, 0xE2, false, -1, 1 } }};
    instr_table[48] = (Instruction){ "loopz",  1, { { { LBL_REL8, NONE }, 0xE1, false, -1, 1 } }};
    instr_table[49] = (Instruction){ "loope",  1, { { { LBL_REL8, NONE }, 0xE1, false, -1, 1 } }};
    instr_table[50] = (Instruction){ "loopnz", 1, { { { LBL_REL8, NONE }, 0xE0, false, -1, 1 } }};
    instr_table[51] = (Instruction){ "loopne", 1, { { { LBL_REL8, NONE }, 0xE0, false, -1, 1 } }};
    instr_table[52] = (Instruction){ "jcxz",   1, { { { LBL_REL8, NONE }, 0xE3, false, -1, 1 } }};

    instr_table[53] = (Instruction){ "ret", 2, {
        { { NONE,      NONE  }, 0xC3, false, -1, 0 },   // ret
        { { IMM,       NONE  }, 0xC2, false, -1, 2 },   // ret 4
    }};

    instr_table[54] = (Instruction){ "retf", 2, {
        { { NONE,      NONE  }, 0xCB, false, -1, 0 },   // retf
        { { IMM,       NONE  }, 0xCA, false, -1, 2 },   // retf 4
    }};

    instr_table[55] = (Instruction){ "int",  1, { { { IMM,  NONE }, 0xCD, false, -1, 1 } }};   // int 21h
    instr_table[56] = (Instruction){ "iret", 1, { { { NONE, NONE }, 0xCF, false, -1, 0 } }};
    instr_table[57] = (Instruction){ "hlt",  1, { { { NONE, NONE }, 0xF4, false, -1, 0 } }};

    n_instrs = 58;

    // more to come, related to the emulator process
}

const Instruction* get_instruction_data(const char *name)
{
    for (int i = 0; i < n_instrs; i++)
    {
        if (strcasecmp(name, instr_table[i].name) == 0)
        {
            return &instr_table[i];
        }
    }
    return NULL;
}




