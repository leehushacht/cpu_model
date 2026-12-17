#include <stdlib.h>
#include "token.h"


static const char *token_names[] = {
    [T_EOF]       = "EOF",
    [T_NEWLINE]   = "NEWLINE",

    [T_REG8]      = "REG8",
    [T_REG16]     = "REG16",
    [T_SREG]      = "SREG",

    [T_COMMA]     = "COMMA",
    [T_COLON]     = "COLON",
    [T_LBRACKET]  = "LBRACKET",
    [T_RBRACKET]  = "RBRACKET",
    [T_PLUS]      = "PLUS",
    [T_MINUS]     = "MINUS",
    [T_LPAREN]    = "LPAREN",
    [T_RPAREN]    = "RPAREN",
    [T_QUESTION]  = "QUESTION",
    [T_EQUAL]     = "EQUAL",

    [T_NAME]      = "NAME",
    [T_NUMBER]    = "NUMBER",
    [T_STRING]    = "STRING",

    [T_BYTE]      = "BYTE",
    [T_WORD]      = "WORD",
    [T_DWORD]     = "DWORD",
    [T_PTR]       = "PTR",
    [T_OFFSET]    = "OFFSET",
    [T_SHORT]     = "SHORT",
    [T_FAR]       = "FAR",
    [T_NEAR]      = "NEAR",
    [T_DUP]       = "DUP",

    [T_DW]        = "DW",
    [T_DB]        = "DB",
    [T_DD]        = "DD",
    [T_PROC]      = "PROC",
    [T_ENDP]      = "ENDP",
    [T_IDEAL]     = "IDEAL",
    [T_MODEL]     = "MODEL",
    [T_STACK]     = "STACK",
    [T_DATASEG]   = "DATASEG",
    [T_CODESEG]   = "CODESEG",
    [T_END]       = "END",
    [T_AT_DATA]   = "@DATA",

    [T_BAD]       = "BAD",
};

const char *token_name(TokenType t)
{
    int count = sizeof(token_names) / sizeof(token_names[0]);
    int i = (int)t;
    if (i < 0 || i >= count || token_names[i] == NULL)
        return "???";
    return token_names[i];
}