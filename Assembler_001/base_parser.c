#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdbool.h>
#include "base_parser.h"
#include "util.h"

Token lex_next(void);               // from asm.l
int yylex_destroy(void);            // from flex: frees the lexer's own memory
extern FILE *yyin;                  // from flex: the file the lexer reads

static bool parse_operand(Operand *op);
static void parser_close(void);

static Token t_cur;                 // the token we are looking at
static Line  l_cur;                 // the line being parsed
static int   n_errors = 0;          // errors in the whole file


// The current token, for error messages: "COMMA", or "bad token '12x'"
static const char *cur_desc(void)
{
    static char buf[80];
    if (t_cur.type == T_BAD && t_cur.text != NULL)
    {
        snprintf(buf, sizeof buf, "bad token '%s'", t_cur.text);
        return buf;
    }
    return token_name(t_cur.type);
}

// Every error goes through here: prints it with the line number,
// counts it, and marks the line as failed.  Use it like printf.
static void error(const char *fmt, ...)
{
    printf("error: line %d: ", l_cur.line_no);
    va_list args;
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
    printf("\n");

    n_errors++;
    l_cur.failed = true;
}

static void get_token(void)
{
    free(t_cur.text);               // text nobody took is freed here
    t_cur = lex_next();
}

static bool at_end(void)
{
    return t_cur.type == T_NEWLINE || t_cur.type == T_EOF;
}

static bool is_directive(void)
{
    switch (t_cur.type)
    {
    case T_PROC: case T_ENDP: case T_END: case T_DATASEG: case T_CODESEG:
    case T_IDEAL: case T_MODEL: case T_STACK: case T_DW: case T_DB: case T_DD: case T_EQUAL:
        return true;
    default:
        return false;
    }
}


// The head: an instruction (mov) or a directive (db, proc, ...)
static bool parse_head(void)
{
    if (t_cur.type == T_NAME)
    {
        l_cur.head = t_cur.text;            // take the text
        t_cur.text = NULL;
        l_cur.head_type = T_NAME;
        return true;
    }
    if (is_directive())
    {
        l_cur.head = NULL;
        l_cur.head_type = t_cur.type;
        return true;
    }
    error("expected an instruction or a directive, got %s", cur_desc());
    return false;
}

// Memory operand: [bx]  [bx+4]  [bp-2]  [bx+si+4]  [num_byte]  [byte bx]  [es:di]
// Starts ON '[' and stops ON ']' (the get_token at the end of parse_operand eats it).
static bool parse_mem(Operand *op)
{
    op->kind = OP_MEM;
    bool has_base  = false;     // bx or bp already seen
    bool has_index = false;     // si or di already seen
    int  sign = 1;              // +1 or -1: the sign before the next part

    get_token();                // eat '['

    // optional size, only right after '[':  [byte ...]  [word ptr ...]
    if (t_cur.type == T_BYTE || t_cur.type == T_WORD || t_cur.type == T_DWORD)
    {
        if (op->access_size != SIZE_NONE)      // already set outside: byte [byte bx]
        {
            error("size given twice");
            return false;
        }
        if (t_cur.type == T_DWORD)
            op->access_size = SIZE_DWORD;
        else
            op->access_size = (t_cur.type == T_BYTE) ? SIZE_BYTE : SIZE_WORD;
        get_token();            // eat byte/word/dword
        if (t_cur.type == T_PTR)
            get_token();        // eat optional ptr
    }

    // optional segment override:  [es:di]
    if (t_cur.type == T_SREG)
    {
        if (op->mem.seg != -1)          // already set outside: es:[ds:di]
        {
            error("segment override given twice");
            return false;
        }
        int save_seg = t_cur.val;
        get_token();
        if (t_cur.type != T_COLON)
        {
            error("expected ':' after the segment register, got %s", cur_desc());
            return false;
        }
        get_token();
        op->mem.seg = save_seg;
    }

    while (true)
    {
        // one part: a register, a number or a name
        switch (t_cur.type)
        {
        case T_REG16:
        {
            int r = t_cur.val;
            if (sign < 0)
            {
                error("a register can't be subtracted");
                return false;
            }
            if (r == BX || r == BP)
            {
                if (has_base)
                {
                    error("only one of bx/bp inside [ ]");
                    return false;
                }
                has_base = true;
            }
            else if (r == SI || r == DI)
            {
                if (has_index)
                {
                    error("only one of si/di inside [ ]");
                    return false;
                }
                has_index = true;
            }
            else
            {
                error("only bx, bp, si, di can be inside [ ]");
                return false;
            }
            op->mem.regs[op->mem.n_regs] = r;   // never more than 2: one base + one index
            op->mem.n_regs++;
            break;
        }
        case T_NUMBER:
            op->mem.disp += sign * t_cur.val;   // add, so [bx+2+3] gives 5
            break;

        case T_NAME:
            if (sign < 0)
            {
                error("a name can't be subtracted");
                return false;
            }
            if (op->mem.disp_name != NULL)
            {
                error("only one name inside [ ]");
                return false;
            }
            op->mem.disp_name = t_cur.text;
            t_cur.text = NULL;
            break;

        default:
            error("expected a register, number or name inside [ ], got %s", cur_desc());
            return false;
        }
        get_token();

        // after a part: '+', '-' or ']'
        if (t_cur.type == T_PLUS)
            sign = 1;
        else if (t_cur.type == T_MINUS)
            sign = -1;
        else if (t_cur.type == T_RBRACKET)
            return true;                        // stay ON ']'
        else
        {
            error("expected '+', '-' or ']' inside [ ], got %s", cur_desc());
            return false;
        }
        get_token();                            // eat '+' / '-'
    }
}

// After the count of a dup:  10 dup (?)   SCREEN_W dup (0)   2 dup (3 dup (0))
// Starts ON 'dup' and stops ON ')' (the get_token at the end of parse_operand eats it).
// The count is already in op: op->val (a number) or op->text (a name).
static bool parse_dup(Operand *op)
{
    if (l_cur.head_type != T_DB && l_cur.head_type != T_DW && l_cur.head_type != T_DD)
    {
        error("dup can only be used after db, dw or dd");
        return false;
    }
    if (op->text == NULL && op->val <= 0)
    {
        error("dup count must be at least 1");
        return false;
    }
    op->kind = OP_DUP;

    get_token();                        // eat 'dup'
    if (t_cur.type != T_LPAREN)
    {
        error("expected '(' after dup, got %s", cur_desc());
        return false;
    }
    get_token();                        // eat '('

    op->inner = xrealloc(NULL, sizeof(Operand));
    if (!parse_operand(op->inner))      // what is repeated; stops after it
        return false;

    OperandKind k = op->inner->kind;
    if (k != OP_NUMBER && k != OP_Q && k != OP_STRING && k != OP_NAME && k != OP_DUP)
    {
        error("only a number, ?, string, name or dup can be inside dup ( )");
        return false;
    }
    if (t_cur.type != T_RPAREN)
    {
        error("expected ')' after the dup value, got %s", cur_desc());
        return false;
    }
    return true;                        // stay ON ')'
}

// For  offset x,  short x,  near [ptr] x,  far [ptr] x:  the name after the keyword.
// Starts ON the keyword and stops ON the name.
static bool parse_name_after(Operand *op, const char *keyword, bool allow_ptr)
{
    get_token();                        // eat the keyword
    if (allow_ptr && t_cur.type == T_PTR)
        get_token();                    // eat optional ptr
    if (t_cur.type != T_NAME)
    {
        error("expected a name after %s, got %s", keyword, cur_desc());
        return false;
    }
    op->kind = OP_NAME;
    op->text = t_cur.text;
    t_cur.text = NULL;
    return true;
}

// For  byte [..],  word ptr [..],  dword [..]:  the memory operand after the size.
// Starts ON the size keyword and stops ON ']'.
static bool parse_sized_mem(Operand *op, Size size, const char *keyword)
{
    get_token();                        // eat byte/word/dword
    if (t_cur.type == T_PTR)
        get_token();                    // eat optional ptr
    if (t_cur.type != T_LBRACKET)
    {
        error("expected '[' after %s, got %s", keyword, cur_desc());
        return false;
    }
    op->access_size = size;                    // before parse_mem, so it can catch "size given twice"
    return parse_mem(op);
}

// One operand. Everything is decided by the first token.
// Returns false on an error (and the operand must not be used).
static bool parse_operand(Operand *op)
{
    memset(op, 0, sizeof *op);
    op->mem.seg = -1;
    switch (t_cur.type)
    {
    case T_NUMBER:
    {
        long first = t_cur.val;
        get_token();                        // look at what comes after the number

        if (t_cur.type == T_COLON)          // far address:  1234h:5678h
        {
            get_token();                    // eat ':'
            if (t_cur.type != T_NUMBER)
            {
                error("expected a number after ':' in a far address, got %s", cur_desc());
                return false;
            }
            if (first > 0xFFFF || t_cur.val > 0xFFFF)
            {
                error("far address parts must be at most FFFFh");
                return false;
            }
            op->kind = OP_FAR_ADDR;
            op->far_addr.segment = first;
            op->far_addr.offset  = t_cur.val;
            break;                          // the final get_token eats the offset
        }

        if (t_cur.type == T_DUP)            // dup:  10 dup (?)
        {
            op->val = first;
            if (!parse_dup(op))
                return false;
            break;                          // the final get_token eats ')'
        }

        // plain number: we are already ON the next token, so don't eat it
        op->kind = OP_NUMBER;
        op->val = first;
        return true;
    }

    case T_MINUS:
    {
        get_token();                        // eat '-'
        if (t_cur.type != T_NUMBER)
        {
            error("expected a number after '-', got %s", cur_desc());
            return false;
        }
        long keep_val = -t_cur.val;
        get_token();                        // look at what comes after the number
        if (t_cur.type == T_DUP || t_cur.type == T_COLON)
        {
            error("a negative number can't be a dup count or a far address segment");
            return false;
        }
        op->kind = OP_NUMBER;
        op->val = keep_val;
        return true;                        // already ON the next token
    }

    case T_REG16:
        op->kind = OP_REG16;
        op->access_size = SIZE_WORD;
        op->reg = t_cur.val;
        break;

    case T_REG8:
        op->kind = OP_REG8;
        op->access_size = SIZE_BYTE;
        op->reg = t_cur.val;
        break;

    case T_SREG:
    {
        int keep_seg = t_cur.val;
        get_token();                        // look at what comes after it
        if (t_cur.type == T_COLON)          // override:  es:[di]
        {
            op->mem.seg = keep_seg;         // before parse_mem, so it can catch "given twice"
            get_token();                    // eat ':'
            if (t_cur.type != T_LBRACKET)
            {
                error("expected '[' after the segment override, got %s", cur_desc());
                return false;
            }
            if (!parse_mem(op))
                return false;
            break;                          // the final get_token eats ']'
        }
        // plain segment register: we are already ON the next token
        op->kind = OP_SREG;
        op->access_size = SIZE_WORD;
        op->reg = keep_seg;
        return true;
    }

    case T_NAME:
        op->text = t_cur.text;              // keep the name
        t_cur.text = NULL;
        get_token();                        // look at what comes after the name

        if (t_cur.type == T_DUP)            // dup with a constant count:  SCREEN_W dup (?)
        {
            if (!parse_dup(op))
                return false;
            break;                          // the final get_token eats ')'
        }
        // plain name: we are already ON the next token
        op->kind = OP_NAME;
        return true;

    case T_STRING:
        op->kind = OP_STRING;
        op->text = t_cur.text;
        t_cur.text = NULL;
        break;

    case T_AT_DATA:
        op->kind = OP_AT_DATA;
        break;

    case T_QUESTION:
        op->kind = OP_Q;
        break;

    case T_LBRACKET:
        if (!parse_mem(op))
            return false;
        break;

    case T_BYTE:
        if (!parse_sized_mem(op, SIZE_BYTE, "byte"))
            return false;
        break;

    case T_WORD:
        if (!parse_sized_mem(op, SIZE_WORD, "word"))
            return false;
        break;

    case T_DWORD:
        if (!parse_sized_mem(op, SIZE_DWORD, "dword"))
            return false;
        break;

    case T_OFFSET:
        if (!parse_name_after(op, "offset", false))
            return false;
        op->is_offset = true;
        break;

    case T_SHORT:
        if (!parse_name_after(op, "short", false))
            return false;
        op->distance = DIST_SHORT;
        break;

    case T_NEAR:
        if (!parse_name_after(op, "near", true))
            return false;
        op->distance = DIST_NEAR;
        break;

    case T_FAR:
        if (!parse_name_after(op, "far", true))
            return false;
        op->distance = DIST_FAR;
        break;

    default:
        error("expected an operand, got %s", cur_desc());
        return false;
    }
    get_token();                            // eat the operand's last token
    return true;
}

// Parses one operand straight into a new place at the end of l_cur.ops.
// Returns false (and doesn't count the place) if the operand had an error.
static bool add_operand(void)
{
    l_cur.ops = xrealloc(l_cur.ops, (l_cur.n_ops + 1) * sizeof(Operand));  // room for one more
    Operand *op = &l_cur.ops[l_cur.n_ops];                                  // the new, empty place
    if (!parse_operand(op))
    {
        operand_free(op);               // free what it took before the error
        return false;
    }
    l_cur.n_ops++;                      // now it counts
    return true;
}

// The name at the start of a line, if there is one:
//   start:          -> label (the colon is eaten)
//   num_byte db 12  -> label (db stays in t_cur for the head step)
//   MAX equ 10      -> label (equ stays in t_cur for the head step)
//   mov ax, 5       -> not a label, it's the instruction: saved as the head
static void parse_label(void)
{
    if (t_cur.type != T_NAME)
        return;                         // no name at the start, nothing to do

    char *name = t_cur.text;            // keep the name
    t_cur.text = NULL;
    get_token();                        // the next token decides what the name was

    switch (t_cur.type)
    {
    case T_COLON:
        l_cur.label = name;
        get_token();                    // eat the colon
        break;

    case T_DB:
    case T_DW:
    case T_DD:
    case T_EQUAL:
        l_cur.label = name;             // db/dw/dd/equ stays for the head step
        break;

    default:
        l_cur.head = name;              // it was the instruction
        l_cur.head_type = T_NAME;
        break;
    }
}

// The operands, separated by commas, plus  proc main far/near
static void parse_operands(void)
{
    if (add_operand())
    {
        while (t_cur.type == T_COMMA)
        {
            get_token();                // eat ','
            if (!add_operand())
                break;
        }
    }

    // proc main far  /  proc main near
    if (!l_cur.failed && (t_cur.type == T_NEAR || t_cur.type == T_FAR))
    {
        if (l_cur.head_type != T_PROC)
        {
            error("near/far at the end of a line is only allowed after a proc name");
        }
        else if (l_cur.n_ops != 1 || l_cur.ops[0].kind != OP_NAME)
        {
            error("proc needs a name before near/far");
        }
        else
        {
            l_cur.ops[0].distance = (t_cur.type == T_FAR) ? DIST_FAR : DIST_NEAR;
            get_token();                // eat near/far
        }
    }
}

// Checks that need the whole line
static void check_line(void)
{
    TokenType h = l_cur.head_type;

    if ((h == T_DB || h == T_DW || h == T_DD) && l_cur.n_ops == 0)
        error("%s needs at least one value", token_name(h));

    if (h == T_EQUAL)
    {
        if (l_cur.label == NULL)
            error("a constant needs a name:  NAME equ value");
        else if (l_cur.n_ops != 1)
            error("a constant needs exactly one value");
        else if (l_cur.ops[0].kind != OP_NUMBER && l_cur.ops[0].kind != OP_STRING
                 && l_cur.ops[0].kind != OP_NAME)
            error("a constant's value must be a number, a character or a name");
    }
}


// Parses the next line into l_cur.
// Returns false at the end of the file, true otherwise.
static bool parse_next_line(void)
{
    memset(&l_cur, 0, sizeof l_cur);    // head_type = T_EOF: no head yet

    get_token();
    if (t_cur.type == T_EOF)
        return false;
    l_cur.line_no = t_cur.line;
    if (t_cur.type == T_NEWLINE)
        return true;                    // empty line

    // 1. label / variable name (or the instruction itself)
    parse_label();

    // 2. the head, if parse_label didn't already find it
    bool head_ok = true;
    if (!at_end() && l_cur.head_type == T_EOF)
    {
        head_ok = parse_head();
        if (head_ok)
            get_token();                // eat the head
    }

    // 3. the operands
    if (head_ok && !at_end())
        parse_operands();

    // 4. checks on the whole line, and nothing may be left over
    if (head_ok && !l_cur.failed)
    {
        check_line();
        if (!at_end() && !l_cur.failed)
            error("unexpected %s at the end of the line", cur_desc());
    }

    // 5. after an error we may be in the middle of the line: skip the rest
    while (!at_end())
        get_token();

    return true;
}




// ---------------------------------------------------------------------------
static void parser_open(FILE *f)
{
    yyin = f;
}

// The next line goes into *out, which then owns its memory (free it with line_free).
// Returns false at the end of the file. out->failed says if the line had an error.
static bool parse_line(Line *out)
{
    if (!parse_next_line())
        return false;
    *out = l_cur;
    return true;
}

Line* parse_lines(int *num_lines, FILE *f)
{
    parser_open(f);

    // all the lines, for pass 1 and pass 2
    Line *lines = NULL;                 
    int n_lines = 0;
    Line ln;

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
        if (ln.head_type == T_END)
        {
            // reach the last thing TASM support (END)
            break;
        }
    }
    *num_lines = n_lines;
    parser_close();
    return lines;
}

int parser_errors(void)
{
    return n_errors;
}

static void parser_close(void)
{
    free(t_cur.text);
    t_cur.text = NULL;
    yylex_destroy();
}
