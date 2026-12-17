#ifndef UTIL_H
#define UTIL_H

#include <stddef.h>

void *xrealloc(void *p, size_t size);   // realloc that stops the program if memory runs out
void *xmalloc(size_t size);

#endif
