#include <stdio.h>
#include <stdlib.h>

#ifdef BAD
#define DEST "+r"
#else
#define DEST "+&r"
#endif

int main(int argc, char **argv)
{
    if (argc != 2)
        return 1;
    unsigned long a = strtoul(argv[1], NULL, 10);
    unsigned long b = a;
    __asm__("{.intel_syntax noprefix|}\n\t"
            "add %V0, 1\n\t"
            "add %V0, %V1\n\t"
            "{.att_syntax prefix|}"
            : DEST (a) : "r" (b) : "cc");
    printf("%lu\n", a);
    return 0;
}
