%{
#include <stdlib.h>
#include <string.h>
#include "token.h"

Token t1;
%}

%option noyywrap yylineno nounput noinput case-insensitive

DIGIT   [0-9]
HEX     [0-9a-f]
BIN     [01]
ALNUM   [a-z0-9_]

%%
[ \t\r]+            { /* skip spaces */ }
";"[^\n]*           { /* skip comment until end of line */ }
\n                  { return T_NEWLINE; }

","                 { return T_COMMA; }
":"                 { return T_COLON; }
"["                 { return T_LBRACKET; }
"]"                 { return T_RBRACKET; }
"+"                 { return T_PLUS; }
"-"                 { return T_MINUS; }
"("                 { return T_LPAREN; }
")"                 { return T_RPAREN; }
"?"                 { return T_QUESTION; }
"="                 { return T_EQUAL; }
"equ"               { return T_EQUAL; }

"db"                { return T_DB; }
"dw"                { return T_DW; }
"dd"                { return T_DD; }
"proc"              { return T_PROC; }
"endp"              { return T_ENDP; }
"ideal"             { return T_IDEAL; }
"model"             { return T_MODEL; }
"stack"             { return T_STACK; }
"dataseg"           { return T_DATASEG; }
"codeseg"           { return T_CODESEG; }
"end"               { return T_END; }
"@data"             { return T_AT_DATA; }
"byte"              { return T_BYTE; }
"word"              { return T_WORD; }
"dword"             { return T_DWORD; }
"ptr"               { return T_PTR; }
"offset"            { return T_OFFSET; }
"short"             { return T_SHORT; }
"near"              { return T_NEAR; }
"far"               { return T_FAR; }
"dup"               { return T_DUP; }

"ax"                { t1.val = AX; return T_REG16; }
"cx"                { t1.val = CX; return T_REG16; }
"dx"                { t1.val = DX; return T_REG16; }
"bx"                { t1.val = BX; return T_REG16; }
"sp"                { t1.val = SP; return T_REG16; }
"bp"                { t1.val = BP; return T_REG16; }
"si"                { t1.val = SI; return T_REG16; }
"di"                { t1.val = DI; return T_REG16; }

"al"                { t1.val = AL; return T_REG8; }
"cl"                { t1.val = CL; return T_REG8; }
"dl"                { t1.val = DL; return T_REG8; }
"bl"                { t1.val = BL; return T_REG8; }
"ah"                { t1.val = AH; return T_REG8; }
"ch"                { t1.val = CH; return T_REG8; }
"dh"                { t1.val = DH; return T_REG8; }
"bh"                { t1.val = BH; return T_REG8; }

"es"                { t1.val = ES; return T_SREG; }
"cs"                { t1.val = CS; return T_SREG; }
"ss"                { t1.val = SS; return T_SREG; }
"ds"                { t1.val = DS; return T_SREG; }

'[^'\n]*'           { t1.text = strndup(yytext + 1, yyleng - 2); return T_STRING; }
'[^'\n]*            { t1.text = strdup(yytext); return T_BAD; }   /* no closing quote */
\"[^\"\n]*\"        { t1.text = strndup(yytext + 1, yyleng - 2); return T_STRING; }
\"[^\"\n]*          { t1.text = strdup(yytext); return T_BAD; }   /* no closing quote */

{DIGIT}{HEX}*h      { t1.val = strtol(yytext, NULL, 16); return T_NUMBER; }
{BIN}+b             { t1.val = strtol(yytext, NULL, 2);  return T_NUMBER; }
{DIGIT}+            { t1.val = strtol(yytext, NULL, 10); return T_NUMBER; }
{DIGIT}{ALNUM}*     { t1.text = strdup(yytext); return T_BAD; }

[a-z_]{ALNUM}*      { t1.text = strdup(yytext); return T_NAME; }

.                   { t1.text = strdup(yytext); return T_BAD; }

%%

Token lex_next(void)
{
    Token empty = {0};
    t1 = empty;                     /* reset: text = NULL, val = 0 */

    t1.type = yylex();              /* the rule fills val or text  */
    t1.line = (t1.type == T_NEWLINE) ? yylineno - 1 : yylineno;

    return t1;
}