#include "oshell.h"
#include <ctype.h>
#include <stddef.h>

int parse_args(char *cmd, char **args) { //**args is an array of strings */
    int argc = 0;

    while (*cmd) {
        /* skip whitespace */
        while (*cmd == ' ' || *cmd == '\t')
            cmd++;

        if (*cmd == '\0')
            break;

        /* quoted argument */
        if (*cmd == '"') {
            cmd++;               // skip opening quote
            args[argc++] = cmd;

            while (*cmd && *cmd != '"')
                cmd++;

            if (*cmd == '"')
                *cmd++ = '\0';   // remove closing quote
        }
        /* normal argument */
        else {
            args[argc++] = cmd;
            while (*cmd && *cmd != ' ' && *cmd != '\t')
                cmd++;
        }

        if (*cmd)
            *cmd++ = '\0';  //to terminate the argument
    }

    args[argc] = NULL; 
    return argc;
}
