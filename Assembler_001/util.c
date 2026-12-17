#include <stdio.h>
#include <stdlib.h>
#include "util.h"

// realloc that stops the program if there is no memory left
void *xrealloc(void *p, size_t size)
{
    void *q = realloc(p, size);
    if (q == NULL)
    {
        printf("fatal: out of memory\n");
        exit(2);
    }
    return q;
}

void *xmalloc(size_t size)
{
    void *q = malloc(size);
    if (q == NULL)
    {
        printf("fatal: out of memory\n");
        exit(2);
    }
    return q;
}
