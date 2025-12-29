#include "oshell.h"
#include <unistd.h>
#include <string.h>
#include <ctype.h>

void print_error(void) {
    write(STDERR_FILENO, ERR_MSG, strlen(ERR_MSG));
}

char *trim(char *s) {
    while (isspace(*s)) s++;
    if (*s == 0) return s;

    char *end = s + strlen(s) - 1;
    while (end > s && isspace(*end)) *end-- = 0;
    return s;
}

int count_args(char **args) {
    int count = 0;
    while (args[count])
        count++;
    return count;
}
