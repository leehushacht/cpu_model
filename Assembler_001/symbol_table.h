#ifndef SYMBOLE_TABLE_H
#define SYMBOLE_TABLE_H

#include "line.h"
#include <stdbool.h>
#define TABLE_SIZE 2048


typedef enum{
    // lable:, var db..., const equ..., proc main  
    LABLE,
    VAR,
    CONSTANT,
    PROC
} Kind;

typedef struct NameData
{
    char *name;
    long value;  // address (label, var, proc) or the number (const)
    Kind kind;
    int line_defined;
    Size uint_size;  // VAR only: byte / word / dword (from db / dw / dd)
    Distance distance;  // PROC only: near / far
} NameData;

bool add_name(const char *name, long val, Kind k, int line);
NameData *find_by_name(const char *name);
void free_symbol_table(void);


#endif