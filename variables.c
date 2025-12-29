#include "oshell.h"
#include <stdlib.h>
#include <unistd.h>
#include <ctype.h>
#include <stdio.h>

char *expand_vars(char *line) {
    static char buf[MAX_LINE];
    char *p = line, *b = buf;

    while (*p) {
        if (*p == '$') {
            p++;
            if (*p == '?') {
                b += sprintf(b, "%d", last_status);
                p++;
            } else if (*p == '$') {
                b += sprintf(b, "%d", getpid());
                p++;
            } else {
                char name[128];
                int i = 0;
                while (isalnum(*p) || *p == '_')
                    name[i++] = *p++;
                name[i] = 0;
                char *val = getenv(name);
                if (val) b += sprintf(b, "%s", val);
            }
        } else {
            *b++ = *p++;
        }
    }
    *b = 0;
    return buf;
}
