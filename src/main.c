#include <stdio.h>
#include <stdint.h>

#include "mem.h"
#include "str.h"

int main(void)
{
    char *greeting = Str_cat("Hello, ", 1, 0, "World!", 1, 0);
    printf("%s\n", greeting);
    FREE(greeting);
    return 0;
}
