#include "symbol_table.h"
#include "util.h"
#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include "errors.h"

static int n_names = 0; 
static NameData *table[TABLE_SIZE];

static bool add_to_table(unsigned entry, const char *name, long val, Kind k, int line);

static unsigned hash_name(const char *name)
{
    unsigned h = 5381;
    for (int i = 0; name[i] != '\0'; i++)
        h = h * 33 + tolower((unsigned char)name[i]);
    return h % TABLE_SIZE;
}

NameData *find_by_name(const char *name)
{
    unsigned entry = hash_name(name);
    int counter = 0;
    while (counter < TABLE_SIZE)
    {
        unsigned i = (entry+counter) % TABLE_SIZE;
        if (table[i])
        {
            char *tmp_name = table[i]->name;
            if (strcasecmp(tmp_name, name) == 0)
            {
                return table[i];
            }
        }
        else
        {
            return NULL;
        }
        counter++;
    }
    return NULL;
}

void free_symbol_table(void)
{
    for(int i = 0; i < TABLE_SIZE; i++)
    {
        if (table[i])
        {
            free(table[i]->name);
            free(table[i]);
            table[i] = NULL;
        }
    }
    n_names = 0;
}

bool add_name(const char *name, long val, Kind k, int line)
{
    if (n_names >= TABLE_SIZE / 2)  // my decsion - for efficienty
    {
        add_error(line, "too many names (can't add '%s')", name);
        return false;
    }
    unsigned entry = hash_name(name);
    return add_to_table(entry, name, val, k, line);
}

static bool add_to_table(unsigned entry, const char *name, long val, Kind k, int line)
{
    int counter = 0;
    while (counter < TABLE_SIZE)
    {
        unsigned i = (entry+counter) % TABLE_SIZE;
        if (table[i])
        {
            char *tmp_name = table[i]->name;
            if (strcasecmp(tmp_name, name) == 0)
            {
                add_error(line, "name '%s' is already defined (line %d)", name, table[i]->line_defined);
                return false;
            }
        }
        else
        {
            table[i] = (NameData*)xmalloc(sizeof(NameData));
            table[i]->value = val;
            table[i]->kind = k;
            table[i]->line_defined = line;
            table[i]->name = strdup(name);
            table[i]->uint_size = SIZE_NONE;
            table[i]->distance = DIST_NONE;
            n_names++;
            return true;
        }
        counter++;
    }
    // not possible
    return false;
}

