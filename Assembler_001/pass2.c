#include "pass2.h"
#include <stdbool.h>
#include "line.h"
#include "instruction_table.h"
#include "symbol_table.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "pass1.h"
#include "errors.h"

#define BYTE_ARRAY_SIZE 0xFE00 
#define PROGRAM_START 0x100

static uint8_t byte_array[BYTE_ARRAY_SIZE];
static int cur_address_pos = 0;

static bool write_instruction(Line *line);
static int get_rm_by_regs_in_mem(Register_16 regs[2], int n_regs);
static bool get_operand_value(const Operand *op, long *result, int line_no);
static void write_unit(long value, Size unit);
static bool fits_unit(long value, Size unit);

// Writes one byte at the current address, then moves to the next one
static void write_data8(uint8_t data)
{
    byte_array[cur_address_pos - PROGRAM_START] = data;
    cur_address_pos++;
}

// Writes a word: low byte first (1234h -> 34 12), like the 8086
static void write_data16(uint16_t data)
{
    write_data8(data & 0xff);
    write_data8(data >> 8);
}
// --------------------------------------------

static int find_op_type_position(const OpType ops[2], OpType target)
{
    if (ops[0] == target) return 0;
    if (ops[1] == target) return 1;
    return -1;
}

static int get_rm_by_regs_in_mem(Register_16 regs[2], int n_regs)
{
    if(n_regs == 0) return 6;  // special case
    if(n_regs == 1)
    {
        switch (regs[0])
        {
        case SI:
            return 4;
        case DI:
            return 5;
        case BP:
            return 6;
        case BX:
            return 7;        
        default:
            return -1;
        }
    }

    // 2 registers: one of bx/bp and one of si/di, written in any order ([si+bx] = [bx+si])
    Register_16 base  = (regs[0] == BX || regs[0] == BP) ? regs[0] : regs[1];
    Register_16 index = (regs[0] == SI || regs[0] == DI) ? regs[0] : regs[1];

    if (base == BX && index == SI) return 0;
    if (base == BX && index == DI) return 1;
    if (base == BP && index == SI) return 2;
    if (base == BP && index == DI) return 3;
    return -1;
}

static bool write_instruction(Line *line)
{
    const InstrForm *inst_f = line->form;
    
    // perfix writing 
    for (int i = 0; i < line->n_ops; i++)
    {
        if (line->ops[i].kind == OP_MEM)
        {
            if (line->ops[i].mem.seg != -1)
            {
                write_data8(line->ops[i].mem.seg * 8 + 0x26);  // this is the formula *
                break;
            }
        }
    }

    // opcode writing
    uint8_t base_opcode = inst_f->opcode;

    if (!inst_f->is_ModRM)
    {
        if (inst_f->ops[0] == REG8 || inst_f->ops[0] == REG16)
        {
            base_opcode += line->ops[0].reg;
        }
        else if (inst_f->ops[0] == SREG)
        {
            base_opcode += line->ops[0].reg << 3;
        }
        
    }

    write_data8(base_opcode);

    // modRM writing
    if (inst_f->is_ModRM)
    {
        uint8_t mod = 0;  // 2 bit
        uint8_t reg = 0;  // 3 bit
        uint8_t rm = 0;   // 3 bit
        int disp_size = 0;   

        if (inst_f->digit != -1)
        {
            // its a group
            reg = inst_f->digit;
        }
        else
        {
            int posr = -1; 
            posr = find_op_type_position(inst_f->ops, REG8);
            if (posr == -1)
                posr = find_op_type_position(inst_f->ops, REG16);
            if (posr == -1)
                posr = find_op_type_position(inst_f->ops, SREG);
            
            if (posr == -1)                                       
            {                                                                            
                add_error(line->line_no, "bug: no register slot in this form");                                   
                return false;                                    
            }                                               

            Operand *cur_reg = &line->ops[posr];
            reg = cur_reg->reg;
        }

        int pos = -1; 
        pos = find_op_type_position(inst_f->ops, RM8);
        if (pos == -1)
            pos = find_op_type_position(inst_f->ops, RM16);
        if (pos == -1)
            pos = find_op_type_position(inst_f->ops, MEM32);

        if (pos == -1)                                                          
        {                                                                      
            add_error(line->line_no, "bug: no RM8 / RM16 / MEM32 slot in this form");                                                     
            return false;                                                    
        }

        Operand *cur_rm = &line->ops[pos];
        switch (cur_rm->kind)
        {
            case OP_MEM:
            {
                int rm_value = get_rm_by_regs_in_mem(cur_rm->mem.regs, cur_rm->mem.n_regs); 
                if (rm_value == -1)                                
                {                                                            
                    add_error(line->line_no, "bug: these registers can't be inside [ ]");                                             
                    return false;                                              
                }                                                         
                rm = rm_value;
                disp_size = displacement_size(cur_rm);
                if (cur_rm->mem.n_regs == 0){
                    mod = 0;
                }
                else{
                    mod = disp_size;
                }
                break;
            }
            case OP_REG8:
            case OP_REG16:
            {
                mod = 3;
                rm = cur_rm->reg;
                break;
            }
        
            default:
            {
                add_error(line->line_no, "bug: the r/m operand is not a register or memory");                                                        
                return false;     
            }                                                  
        }

        uint8_t modrm = (mod << 6) | (reg << 3) | rm;
        write_data8(modrm);

        // the number part after ModRM:  [bx+4] -> 04,  [var] -> var's address
        if (disp_size > 0)
        {
            long disp_value = cur_rm->mem.disp;             // the number part:  +4
            if (cur_rm->mem.disp_name != NULL)              // plus the name part:  [var]
            {
                NameData *d = find_by_name(cur_rm->mem.disp_name);
                if (d == NULL)
                {
                    add_error(line->line_no, "name '%s' is not defined", cur_rm->mem.disp_name);
                    return false;
                }
                disp_value += d->value;                     // variable's address, or constant's value
            }
            write_unit(disp_value, disp_size);              // 1 or 2 bytes, low byte first
        }
    }

    // imm writing
    int imm_pos = -1;
    if (inst_f->ops[0] == IMM) imm_pos = 0;
    else if (inst_f->ops[1] == IMM || inst_f->ops[1] == IMM8S) imm_pos = 1;
    if (imm_pos != -1)
    {
        long res;
        if(!get_operand_value(&line->ops[imm_pos], &res, line->line_no)) return false;
        if (!fits_unit(res, inst_f->imm_size))
        {
            add_error(line->line_no, "value %ld does not fit in %d byte(s)", res, inst_f->imm_size);
            return false;
        }
        write_unit(res, inst_f->imm_size);
    }

    // moffs
    int posm = find_op_type_position(inst_f->ops, MOFFS);
    if (posm != -1)
    {
        Operand *moff_op = &line->ops[posm];
        long cur_off = 0;
        if (moff_op->mem.disp_name != NULL)
        {
            NameData *d = find_by_name(moff_op->mem.disp_name);
            if (d == NULL)
            {
                add_error(line->line_no, "name '%s' is not defined", moff_op->mem.disp_name);
                return false;
            }
            cur_off += d->value;
        }
        cur_off += moff_op->mem.disp;
        write_unit(cur_off, inst_f->imm_size);

    }
    // jmps - relative, far
    // Relative
    int posj = -1;
    posj = find_op_type_position(inst_f->ops, LBL_REL8);
    if (posj == -1)
        posj = find_op_type_position(inst_f->ops, LBL_SHORT);
    if (posj == -1)
        posj = find_op_type_position(inst_f->ops, LBL_NEAR);
    if (posj != -1)
    {
        Operand *jmp_op = &line->ops[posj];
        NameData *d = find_by_name(jmp_op->text);
        if (d == NULL)
        {
            add_error(line->line_no, "name '%s' is not defined", jmp_op->text);
            return false;
        }
        if (d->kind != PROC && d->kind != LABLE)
        {
            add_error(line->line_no, "jump target '%s' must be a label or a proc", jmp_op->text);
            return false;
        }
        long distance = d->value - (line->address + line->size);
        if (inst_f->imm_size == SIZE_BYTE && (distance > 127 || distance < -128))
        {
            add_error(line->line_no, "jump out of range");
            return false;
        }
        write_unit(distance, inst_f->imm_size);
    }

    // far  
    int posf = find_op_type_position(inst_f->ops, LBL_FAR);
    if (posf != -1)
    {
        Operand *far_op = &line->ops[posf];
        NameData *d = find_by_name(far_op->text);
        if (d == NULL)
        {
            add_error(line->line_no, "name '%s' is not defined", far_op->text);
            return false;
        }
        if (d->kind != PROC && d->kind != LABLE)
        {
            add_error(line->line_no, "jump target '%s' must be a label or a proc", far_op->text);
            return false;
        }
        write_unit(d->value, SIZE_WORD);        // offset:  where in the segment
        write_unit(0x0050, SIZE_WORD);          // segment: the program's segment (same as @data)
    }

    // Far address:  jmp 1234h:5678h  ->  offset first, then segment
    int posa = find_op_type_position(inst_f->ops, FAR_ADDR);
    if (posa != -1)
    {
        Operand *addr_op = &line->ops[posa];
        write_unit(addr_op->far_addr.offset, SIZE_WORD);
        write_unit(addr_op->far_addr.segment, SIZE_WORD);
    }

    return true;

}

static bool get_operand_value(const Operand *op, long *result, int line_no)
{
    switch (op->kind)
    {
    case OP_NAME:
    {
        NameData *d = find_by_name(op->text);
        if (d == NULL)
        {
            add_error(line_no, "name '%s' is not defined", op->text);
            return false;
        }
        *result = d->value;
        return true;
    }
    case OP_Q:
    {
        *result = 0;
        return true;
    }
    case OP_STRING:
    {
        long num = 0;
        size_t len = strlen(op->text);
        for (size_t i = 0; i < len; i++)
        {
            num = num << 8;
            num += (unsigned char)op->text[i];
        }
        *result = num;
        return true;
    }
    case OP_NUMBER:
    {
        *result = op->val;
        return true;
    }
    case OP_AT_DATA:
    {
        *result = 0x0050;
        return true;
    }
    
    default:
    {
        add_error(line_no, "this operand is not a value"); 
        return false;
    }
    }
}

// Writes a value in 'unit' bytes, low byte first:  db -> 1 byte,  dw -> 2,  dd -> 4
static void write_unit(long value, Size unit)
{
    unsigned long v = (unsigned long)value;    // unsigned, so -1 becomes FF FF... safely
    for (int i = 0; i < (int)unit; i++)
    {
        write_data8(v & 0xff);
        v >>= 8;
    }
}

// Does the value fit in 'unit' bytes?  (signed or unsigned: db takes -128..255)
static bool fits_unit(long value, Size unit)
{
    switch (unit)
    {
    case SIZE_BYTE: return value >= -128   && value <= 0xFF;
    case SIZE_WORD: return value >= -32768 && value <= 0xFFFF;
    default:        return value >= -2147483648L && value <= 0xFFFFFFFFL;
    }
}

// Writes one value of a db / dw / dd line.  The same cases as get_unit_op in pass 1.
// Returns false on an error (already printed).
static bool write_unit_operand(const Operand *op, Size unit, int line_no)
{
    switch (op->kind)
    {
    case OP_STRING:
        if (unit == SIZE_BYTE)                  // db 'Hi$': one byte per character
        {
            for (size_t i = 0; op->text[i] != '\0'; i++)
                write_data8((unsigned char)op->text[i]);
            return true;
        }
        break;                                  // dw 'AB' / dd 'ABCD': one value, like a number

    case OP_DUP:                                // 10 dup (?)   SCREEN_W dup (0)   2 dup (3 dup (1))
    {
        long count = op->val;
        if (op->text != NULL)                   // the count is a constant
            count = find_by_name(op->text)->value;  // pass 1 already checked it exists and is a constant
        for (long i = 0; i < count; i++)
        {
            if (!write_unit_operand(op->inner, unit, line_no))
                return false;                   // stop at the first error, don't repeat it count times
        }
        return true;
    }

    default:                                    // number, ?, name: one value
        break;
    }

    long value;
    if (!get_operand_value(op, &value, line_no))
        return false;
    if (!fits_unit(value, unit))
    {
        add_error(line_no, "value %ld does not fit in %d byte(s)", value, (int)unit); 
        return false;
    }
    write_unit(value, unit);
    return true;
}

static Size get_size_by_token(TokenType tt)
{
    if (tt == T_DB) return SIZE_BYTE;
    if (tt == T_DW) return SIZE_WORD;
    if (tt == T_DD) return SIZE_DWORD;
    return SIZE_NONE;
}

static void pass2_line(Line *line)
{
    cur_address_pos = line->address;
    if (line->size == 0) return;
    switch (line->head_type)
    {
    case T_DB: case T_DW: case T_DD:
        {
            Size cur_unit = get_size_by_token(line->head_type);
            for (int i = 0; i < line->n_ops; i++)
            {
                if (!write_unit_operand(&line->ops[i], cur_unit, line->line_no))
                    return;
            }
            break;
        }
    case T_NAME:
        {
            if (!write_instruction(line))
                    return;
            break;
        }
    
    default:
        {
            break;
        }
    }


    // check valid
    if (cur_address_pos != line->address + line->size)
    {
        add_error(line->line_no, "bug : pass1 differ from pass2 in calculating th address");
    }
}

static void handle_end(Line *line)
{
    cur_address_pos = PROGRAM_START;
    if (line->n_ops > 0)
    {
        write_data8(0xe9);
        NameData *d = find_by_name(line->ops[0].text);
        write_data16(d->value - (PROGRAM_START + 3));  // near jump
    }
     
}
void pass2_lines(Line *lines, int n_lines)
{
    handle_end(&lines[n_lines - 1]);
    for(int i = 0; i < n_lines; i++)
    {
        pass2_line(&lines[i]);

    }
}

// Prints the bytes pass 2 wrote, one row per line that has bytes:
//   ADDR  BYTES                        LINE
//   0100  E9 1D 00                     (entry jump to the END label)
//   0103  89 07                        5
// Long data lines show their first 8 bytes and then "..."
void pass2_print_bytes(const Line *lines, int n_lines)
{
    printf("\nADDR  BYTES                        LINE\n");

    if (n_lines > 0 && lines[0].address == PROGRAM_START + 3)      // END has a label: the jump is at 100h
    {
        printf("%04X  ", PROGRAM_START);
        for (int k = 0; k < 3; k++)
            printf("%02X ", byte_array[k]);
        printf("%*s(entry jump to the END label)\n", 29 - 3 * 3, "");
    }

    for (int i = 0; i < n_lines; i++)
    {
        const Line *ln = &lines[i];
        if (ln->size == 0)
            continue;                                               // no bytes: label, equ, proc, ...

        printf("%04X  ", ln->address);
        int shown = (ln->size > 8) ? 8 : ln->size;
        for (int k = 0; k < shown; k++)
            printf("%02X ", byte_array[ln->address - PROGRAM_START + k]);
        if (ln->size > 8)
            printf("... ");
        int used = shown * 3 + ((ln->size > 8) ? 4 : 0);
        printf("%*s%d\n", 29 - used, "", ln->line_no);
    }
}

