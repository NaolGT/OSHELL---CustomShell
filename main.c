#include "oshell.h"
#include <unistd.h>
#include <stdlib.h>

int last_status = 0;

int main(int argc, char *argv[]) {
    FILE *input = stdin;
    int interactive = isatty(STDIN_FILENO);

    if (argc > 2) { //since it accepts only on batch file
        print_error();
        exit(1);
    }

    if (argc == 2) {
        input = fopen(argv[1], "r"); //r is for read mode
        if (!input) {
            print_error();
            exit(1);
        }
        interactive = 0;
    }

    setup_signals();  //handling signals like Ctrl+C to avoid terminating the shell
    init_default_path();    //path for executables like ls, cd, etc.

    char line[MAX_LINE];

    while (1) {
        if (interactive) {
            printf("$ ");
            fflush(stdout);
        }

        if (!fgets(line, sizeof(line), input))
            break;

        execute_command(line);
    }
    return last_status;
}
