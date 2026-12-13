#ifndef DEBUG_H
#define DEBUG_H

#include <stdio.h>

#ifdef LOG
#define DBG(...) do { fputs("[dbg] ", stderr); fprintf(stderr, __VA_ARGS__); } while (0)
#else
#define DBG(...) do { } while (0)
#endif

#endif
