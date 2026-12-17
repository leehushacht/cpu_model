#ifndef TOKEN_H
#define TOKEN_H

typedef enum {
   AL, CL, DL, BL, AH, CH, DH, BH 
} Register_8;

typedef enum {
    AX, CX, DX, BX, SP, BP, SI, DI
} Register_16;

typedef enum {
    ES, CS, SS, DS
} Seg_Register;

// tokens
typedef enum{
    T_EOF = 0,
    T_NEWLINE,

    // registers
    T_REG8,
    T_REG16,
    T_SREG,         // es cs ss ds

    // punctuation
    T_COMMA,        // ,
    T_COLON,        // :   (labels, es:)
    T_LBRACKET,     // [
    T_RBRACKET,     // ]
    T_PLUS,         // +
    T_MINUS,        // -
    T_LPAREN,       // (   dup(...)
    T_RPAREN,       // )
    T_QUESTION,     // ?   db ?
    T_EQUAL,        // =

    // values
    T_NAME,
    T_NUMBER,
    T_STRING,

    // operand keywords
    T_BYTE,
    T_WORD, 
    T_DWORD,
    T_PTR, 
    T_OFFSET, 
    T_SHORT,
    T_FAR,
    T_NEAR,
    T_DUP,

    // directives
    T_DW,
    T_DB,
    T_DD,
    T_PROC,
    T_ENDP,
    T_IDEAL,
    T_DATASEG,
    T_CODESEG,
    T_STACK,
    T_MODEL,
    T_END,
    T_AT_DATA,  // @data

    //
    T_BAD

} TokenType;


typedef struct{
    TokenType type;
    int line;
    long val;
    char* text;
}Token;

const char *token_name(TokenType t);     // for debug and error messages: T_COMMA -> "COMMA"


#endif