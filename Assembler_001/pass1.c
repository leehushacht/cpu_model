#include "pass1.h"
#include "symbol_table.h"
#include "instruction_table.h"
#include <string.h>
#include <strings.h>
#include <stdio.h>

static int  n_errors = 0; 
static uint16_t address_offset = 0x100;
static NameData *open_proc = NULL;

static long get_unit_op(Operand *op, TokenType head, int line_no);

int pass1_errors(void)
{
    return n_errors;
}

// The value of an equ:  a number (10),  a character ('A' = 65),  or another constant (MAX)
// Returns false if it can't be known here.
static bool constant_value(const Operand *op, long *value)
{
    switch (op->kind)
    {
    case OP_NUMBER:
        *value = op->val;
        return true;

    case OP_STRING:                             // 'A' -> 65,  'AB' -> 4142h
    {
        size_t len = strlen(op->text);
        if (len == 0 || len > 2)
            return false;
        *value = (unsigned char)op->text[0];
        if (len == 2)
            *value = (*value << 8) | (unsigned char)op->text[1];
        return true;
    }

    case OP_NAME:                               // another constant, defined before this line
    {
        NameData *d = find_by_name(op->text);
        if (d == NULL || d->kind != CONSTANT)
            return false;
        *value = d->value;
        return true;
    }

    default:
        return false;
    }
}
 
void handle_symbols(Line *ln, bool failed)
{
    switch (ln->head_type)
        {
        case T_DB:
        case T_DW:
        case T_DD:                              // msg db 'Hi$'  ->  variable
            if (ln->label != NULL)
            {
                if (add_name(ln->label, address_offset, VAR, ln->line_no))
                {
                    NameData *d = find_by_name(ln->label);
                    d->uint_size = (ln->head_type == T_DB) ? SIZE_BYTE
                            : (ln->head_type == T_DW) ? SIZE_WORD : SIZE_DWORD;
                }
                else
                    n_errors++;
            }
            break;

        case T_EQUAL:                           // MAX equ 10  ->  constant, value = the number
            if (ln->label != NULL && ln->n_ops == 1  && !failed)
            {
                long value;
                if (!constant_value(&ln->ops[0], &value))
                {
                    printf("error: line %d: the value of %s is not known here\n", ln->line_no, ln->label);
                    n_errors++;
                }
                else if (!add_name(ln->label, value, CONSTANT, ln->line_no))
                    n_errors++;
            }
            break;

        case T_PROC:                            // proc main far  ->  proc, the name is the operand
        {
            if (ln->n_ops < 1 || ln->ops[0].kind != OP_NAME)
            {
                if (!failed)                    // a failed line was already reported by the parser
                {
                    printf("error: line %d: proc needs a name\n", ln->line_no);
                    n_errors++;
                }
                break;
            }
            const char *name = ln->ops[0].text;

            if (open_proc != NULL)              // a proc inside a proc
            {
                printf("error: line %d: proc %s starts inside proc %s (line %d), which has no endp\n",
                       ln->line_no, name, open_proc->name, open_proc->line_defined);
                n_errors++;
            }

            if (add_name(name, address_offset, PROC, ln->line_no))
                find_by_name(name)->distance = ln->ops[0].distance;
            else
                n_errors++;                     // add_name already printed why

            open_proc = find_by_name(name);     // this proc is open now, even after an error,
            break;                              // so its endp won't report a second error
        }

        case T_ENDP:
        {
            if (failed)                         // the parser already reported this line
            {
                open_proc = NULL;
                break;
            }
            if (open_proc == NULL)
            {
                printf("error: line %d: endp without proc\n", ln->line_no);
                n_errors++;
                break;
            }
            if (ln->n_ops > 1 || (ln->n_ops == 1 && ln->ops[0].kind != OP_NAME))
            {
                printf("error: line %d: endp must be followed by the proc name, or nothing\n", ln->line_no);
                n_errors++;
            }
            else if (ln->n_ops == 1 && strcasecmp(ln->ops[0].text, open_proc->name) != 0)
            {
                printf("error: line %d: endp %s does not match proc %s (line %d)\n",
                       ln->line_no, ln->ops[0].text, open_proc->name, open_proc->line_defined);
                n_errors++;
            }
            open_proc = NULL;                   // closed, even after an error
            break;
        }

        default:                                // start:  or  start: mov ax, 1  ->  label
            if (ln->label != NULL)
            {
                if (!add_name(ln->label, address_offset, LABLE, ln->line_no))
                    n_errors++;
            }
            break;
        }
}
// { { REG16,     RM16  }, 0x8B, true,  -1, 0 },   // mov ax, [bx]
// Is this operand a register (8-bit, 16-bit or segment)?
static bool is_register(const Operand *op)
{
    return op->kind == OP_REG8 || op->kind == OP_REG16 || op->kind == OP_SREG;
}

// The size of the register in the line (byte or word), or SIZE_NONE if the line has no register.
//   mov [bx], ax  ->  word
static Size register_size(const Line *ln)
{
    if (ln->n_ops >= 1 && is_register(&ln->ops[0]))
        return ln->ops[0].access_size;
    if (ln->n_ops >= 2 && is_register(&ln->ops[1]))
        return ln->ops[1].access_size;
    return SIZE_NONE;
}

// The size of a memory operand, from the first of these that tells:
//   1. a size written in the line:   [byte bx]
//   2. the variable inside [ ]:      [num_word]    -> word (it was defined with dw)
//   3. the register in the line:     mov [bx], ax  -> word
// SIZE_NONE if none of them tells:   mov [bx], 5
static Size memory_size(const Line *ln, const Operand *op)
{
    if (op->access_size != SIZE_NONE)
        return op->access_size;

    if (op->mem.disp_name != NULL)
    {
        NameData *d = find_by_name(op->mem.disp_name);
        if (d != NULL && d->kind == VAR)
            return d->uint_size;
    }

    return register_size(ln);
}

// Can this operand be an immediate value?   5   'A'   @data   offset msg   MAX (a constant)
static bool is_immediate(const Operand *op)
{
    switch (op->kind)
    {
    case OP_NUMBER:
    case OP_AT_DATA:
        return true;

    case OP_STRING:                             // 'A' or 'AB': fits in a byte or a word
    {
        size_t len = strlen(op->text);
        return len == 1 || len == 2;
    }

    case OP_NAME:
    {
        if (op->distance != DIST_NONE)          // short x / near x / far x: a jump target, not a value
            return false;
        if (op->is_offset)                      // offset msg: the address of msg is a value
            return true;
        NameData *d = find_by_name(op->text);
        return d == NULL || d->kind == CONSTANT;   // a constant, or a name not defined yet
    }

    default:
        return false;
    }
}

// Does this operand (from the line) fit this type (from a form)?
static bool operand_fits(const Line *ln, const Operand *op, OpType type)
{
    switch (type)
    {
    // ---- registers ----
    case REG8:   return op->kind == OP_REG8;
    case REG16:  return op->kind == OP_REG16;
    case SREG:   return op->kind == OP_SREG;
    case ACC8:   return op->kind == OP_REG8  && op->reg == AL;
    case ACC16:  return op->kind == OP_REG16 && op->reg == AX;

    // ---- register or memory ----
    case RM8:    return op->kind == OP_REG8
                     || (op->kind == OP_MEM && memory_size(ln, op) == SIZE_BYTE);
    case RM16:   return op->kind == OP_REG16
                     || (op->kind == OP_MEM && memory_size(ln, op) == SIZE_WORD);
    case MEM32:  return op->kind == OP_MEM && memory_size(ln, op) == SIZE_DWORD;
    case MOFFS:  return op->kind == OP_MEM && op->mem.n_regs == 0
                     && memory_size(ln, op) == register_size(ln);

    // ---- values ----
    case IMM:    return is_immediate(op);
    case IMM8S:
    {
        long value;                             // must be known now, and fit in a signed byte
        return constant_value(op, &value) && value >= -128 && value <= 127;
    }

    // ---- jump targets ----
    case LBL_REL8:                              // je / loop / jcxz: always short
        return op->kind == OP_NAME && !op->is_offset
            && (op->distance == DIST_NONE || op->distance == DIST_SHORT);

    case LBL_SHORT:                             // jmp short
    {
        if (op->kind != OP_NAME || op->is_offset)
            return false;
        if (op->distance == DIST_SHORT)         // the programmer wrote short
            return true;
        if (op->distance != DIST_NONE)          // wrote near or far
            return false;
        NameData *d = find_by_name(op->text);
        if (d == NULL)                          // not defined yet (forward): can't know the distance
            return false;
        if ((d->kind != LABLE && d->kind != PROC) || d->distance == DIST_FAR)
            return false;
        long offset = d->value - (ln->address + 2);     // from the end of this 2-byte jump
        return offset >= -128 && offset <= 127;
    }

    case LBL_NEAR:                              // jmp / call inside the program
    {
        if (op->kind != OP_NAME || op->is_offset)
            return false;
        if (op->distance == DIST_NEAR)
            return true;
        if (op->distance != DIST_NONE)
            return false;
        NameData *d = find_by_name(op->text);
        return !(d != NULL && d->kind == PROC && d->distance == DIST_FAR);  // not a far proc
    }

    case LBL_FAR:                               // jmp far / call far
    {
        if (op->kind != OP_NAME || op->is_offset)
            return false;
        if (op->distance == DIST_FAR)
            return true;
        if (op->distance != DIST_NONE)
            return false;
        NameData *d = find_by_name(op->text);
        return d != NULL && d->kind == PROC && d->distance == DIST_FAR;     // a far proc
    }

    case FAR_ADDR:
        return op->kind == OP_FAR_ADDR;         // 1234h:5678h

    case NONE:
    default:
        return false;                           // NONE is only for a missing operand (see find_form)
    }
}

// Step 3: the first form of the instruction that the line's operands fit, or NULL if none fits.
static const InstrForm *find_form(const Instruction *inst_p, const Line *ln)
{
    if (ln->n_ops > 2)
        return NULL;                            // no 8086 instruction has more than 2 operands

    for (int i = 0; i < inst_p->n_forms; i++)
    {
        const InstrForm *form = &inst_p->forms[i];
        bool fits = true;

        for (int k = 0; k < 2; k++)             // the form's 2 slots
        {
            if (k < ln->n_ops)
                fits = fits && operand_fits(ln, &ln->ops[k], form->ops[k]);
            else
                fits = fits && form->ops[k] == NONE;    // the line has no operand here
        }

        if (fits)
            return form;
    }
    return NULL;
}

// Can memory go in a slot of this type?
static bool is_memory_slot(OpType t)
{
    return t == RM8 || t == RM16 || t == MEM32 || t == MOFFS;
}

// The line's memory operand, or NULL if there is none.
// The form says which slot CAN hold memory; the operand's kind says if it really IS memory.
static Operand *find_memory_operand(const InstrForm *form, Line *ln)
{
    if (ln->n_ops >= 1 && is_memory_slot(form->ops[0]) && ln->ops[0].kind == OP_MEM)
        return &ln->ops[0];
    if (ln->n_ops >= 2 && is_memory_slot(form->ops[1]) && ln->ops[1].kind == OP_MEM)
        return &ln->ops[1];
    return NULL;
}

// How many bytes the displacement inside [ ] takes: 0, 1 or 2
uint16_t displacement_size(const Operand *op)
{
    long value = op->mem.disp;                  // the number part:  [bx+2] -> 2

    if (op->mem.disp_name != NULL)              // there is a name inside [ ]
    {
        NameData *d = find_by_name(op->mem.disp_name);
        if (d == NULL || d->kind != CONSTANT)      // a variable, a label, or not defined yet: an address
            return 2;
        value += d->value;                      // a constant is just a number:  [bx+SCREEN_W]
    }

    if (op->mem.n_regs == 0)                    // no registers: a direct address, always 2 bytes
        return 2;

    if (value == 0)                             // [bx], [bx+si]: nothing to add
    {
        bool only_bp = (op->mem.n_regs == 1 && op->mem.regs[0] == BP);
        return only_bp ? 1 : 0;                 // except [bp] alone: it must be written as [bp+0]
    }

    if (value >= -128 && value <= 127)          // fits in one signed byte
        return 1;
    return 2;
}

// Step 4: how many bytes this line takes with the form that was already chosen.
//   [prefix] [opcode] [ModRM] [displacement] [immediate]
static uint16_t calculate_form_size(const InstrForm *form, Line *ln)
{
    // pieces the form decides
    uint16_t size = 1;                          // opcode: always 1
    if (form->is_ModRM)
        size += 1;                              // ModRM
    size += form->imm_size;                     // immediate (or jump offset / address)

    // pieces the line decides
    Operand *mem = find_memory_operand(form, ln);
    if (mem != NULL)
    {
        if (mem->mem.seg != -1)
            size += 1;                          // prefix:  es: cs: ss: ds:
        if (form->is_ModRM)
            size += displacement_size(mem);     // A0-A3 have no ModRM: their address is already in imm_size
    }
    return size;
}

// The total units of a db / dw / dd line, or -1 if one of its values has an error.
static long get_dbwdline_size(Line *ln)
{
    long full_line_size = 0;
    for (int i = 0; i < ln->n_ops; i++)
    {
        long cur = get_unit_op(&ln->ops[i], ln->head_type, ln->line_no);
        if (cur < 0)
            return -1; 
        full_line_size += cur;
    }
    return full_line_size;
}

static long get_unit_op(Operand *op, TokenType head, int line_no)
{

    switch (op->kind)
    {
    case OP_DUP:
    {
        // recursive *
        if (op->text != NULL)
        {
            // its a constant!
            NameData *tmp = find_by_name(op->text);
            if (tmp == NULL) 
            {
                printf("error: line %d: dup count '%s' is not defined (it must be a constant defined before this line)\n", line_no, op->text);
                n_errors++;
                return -1;
            }
            if (tmp->kind != CONSTANT)
            {
                printf("error: line %d: dup count '%s' is not a constant\n", line_no, op->text);
                n_errors++;
                return -1;
            }
            long const_value = tmp->value;
            if (const_value < 1)
            {
                printf("error: line %d: dup count '%s' must be at least 1 (it is %ld)\n", line_no, op->text, const_value);
                n_errors++;
                return -1;
            }
            return const_value * get_unit_op(op->inner, head, line_no);
        }
        else
        {
            if (op->val < 1)
            {
                printf("error: line %d: dup count must be at least 1 (it is %ld)\n", line_no, (long)op->val);
                n_errors++;
                return -1;
            }
            return op->val * get_unit_op(op->inner, head, line_no);
        }
    }
    case OP_NUMBER:
    {
        return 1;
    }
    case OP_STRING:
    {
        if (strlen(op->text) == 0) 
        {
                printf("error: line %d: empty string\n", line_no);
                n_errors++;
                return -1;
        } 
        if (head == T_DW) 
        {
            if (strlen(op->text) > 2)
            {
                printf("error: line %d: string '%s' is too long for dw (at most 2 characters)\n", line_no, op->text);
                n_errors++;
                return -1;
            } 
            return 1;
        }
        if (head == T_DD) 
        {
            if (strlen(op->text) > 4)
            {
                printf("error: line %d: string '%s' is too long for dd (at most 4 characters)\n", line_no, op->text);
                n_errors++;
                return -1;
            } 
            return 1;
        }
        return strlen(op->text);
    }
    case OP_Q:
    {
        return 1;
    }
    case OP_NAME:
    {
        return 1;
    }
    default:
    {
        printf("error: line %d: a data value must be a number, a string, ?, a name or dup\n", line_no);
        n_errors++;
        return -1;
    }
    }
}

static long handle_dbwd(Line *ln)
{
    switch (ln->head_type)
    {
    case T_DB:
        return get_dbwdline_size(ln);
    case T_DW:
        return get_dbwdline_size(ln) * 2;
    case T_DD:
        return get_dbwdline_size(ln) * 4;
    default:
        return 0;
    }

}
static uint16_t handle_instruction(Line *ln, bool faild)
{
    if (!faild)
    {
        switch (ln->head_type)
        {
        case T_NAME:                                // an instruction:  mov ax, 5
        {
            const Instruction *inst_p = get_instruction_data(ln->head);
            if (inst_p == NULL)
            {
                printf("error: line %d: unknown instruction '%s'\n", ln->line_no, ln->head);
                n_errors++;
                return 0;
            }
            const InstrForm *inst_f_p = find_form(inst_p, ln);
            if (inst_f_p == NULL)
            {
                printf("error: line %d: illegal operands for '%s'\n", ln->line_no, ln->head);
                n_errors++;
                return 0;
            }
            ln->form = inst_f_p;
            return calculate_form_size(inst_f_p, ln);
        }
        case T_DB: case T_DD: case T_DW:            // data:  msg db 'Hi$'
        {
            long  line_size = handle_dbwd(ln);
            if (line_size < 0)
            {
                
                return 0;
            }
            if (line_size > 0xffff) 
            { 
                printf("error: line %d: data too large (%ld bytes, at most 65535)\n", ln->line_no, line_size);
                n_errors++; 
                return 0;
            }
            return line_size;
        }
        default:                                    // directives and label-only lines
            return 0;
        }
    }
    return 0;                                       // a failed line takes no bytes
}

static void handle_end(Line *line)
{
    if (line->head_type != T_END)
    {
        printf("error: missing END at the end of the program\n");
        n_errors++;
        return;
    }
    if (line->failed) return;
    if (line->n_ops == 0) return;
    if (line->n_ops > 1)
    {
        printf("error: line %d: END must be followed by one label, or nothing\n", line->line_no);
        n_errors++;
        return;
    }        
    if (line->ops[0].kind != OP_NAME)
    {
        printf("error: line %d: END must be followed by a label, or nothing\n", line->line_no);
        n_errors++;
        return;
    }
    if (line->ops[0].is_offset || line->ops[0].distance != DIST_NONE)
    {
        printf("error: line %d: END must be followed by a plain label (no offset, short, near or far)\n", line->line_no);
        n_errors++;
        return;
    }
    // the handle is in here - > update the offset
    address_offset += 3;
}

// After the loop: the name after END must exist, and be a label or a proc
static void check_end(Line *line)
{
    if (line->head_type != T_END) return;
    if (line->failed) return;
    if (line->n_ops != 1) return;
    if (line->ops[0].kind != OP_NAME) return;
    if (line->ops[0].is_offset || line->ops[0].distance != DIST_NONE) return;   // handle_end already reported it

    NameData *d = find_by_name(line->ops[0].text);
    if (d == NULL)
    {
        printf("error: line %d: END label '%s' is not defined\n", line->line_no, line->ops[0].text);
        n_errors++;
        return;
    }
    if (d->kind != LABLE && d->kind != PROC)
    {
        printf("error: line %d: END label '%s' must be a label or a proc\n", line->line_no, line->ops[0].text);
        n_errors++;
    }
}

bool pass1_lines(Line *lines, int n_lines)
{
    open_proc = NULL;
    address_offset = 0x100;
    // look for END first for the offset update. 100h -> 103h
    if (n_lines < 1)
    {
        n_errors++;
        printf("error: missing END at the end of the program\n");
        return false;
    }
    handle_end(&lines[n_lines - 1]);
    for (int i = 0; i < n_lines; i++)
    {
        Line *ln = &lines[i];
        ln->address = address_offset;               // the line starts here
        handle_symbols(ln, ln->failed);             // names get this same address
        ln->size = handle_instruction(ln, ln->failed);
        if ((long)address_offset + ln->size > 0xFF00)
        {
            printf("error: line %d: program too large (it goes past FF00h)\n", ln->line_no);
            n_errors++;
            return false;
        }
        address_offset += ln->size;                 // the next line starts after this one
    }
    check_end(&lines[n_lines - 1]);
    if (open_proc != NULL)
    {
        printf("error: proc %s (line %d) has no endp\n", open_proc->name, open_proc->line_defined);
        n_errors++;
    }
    return n_errors == 0;
}