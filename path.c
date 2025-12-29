#define _GNU_SOURCE
#include "oshell.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static char **shell_path = NULL;
static int path_count = 0;

void init_default_path(void) {
    shell_path = malloc(sizeof(char *));
    shell_path[0] = strdup("/bin");
    path_count = 1;
}

void set_path(char **args) {
    for (int i = 0; i < path_count; i++)
        free(shell_path[i]);
    free(shell_path);

    path_count = 0;
    while (args[path_count + 1])
        path_count++;

    shell_path = malloc(sizeof(char *) * path_count);
    for (int i = 0; i < path_count; i++)
        shell_path[i] = strdup(args[i + 1]);
}

char **get_shell_path(void) {
    return shell_path;
}

int get_path_count(void) {
    return path_count;
}

char *find_in_path(char *cmd) {
    static char full_path[MAX_LINE];
    
    /* If command contains /, it's an absolute or relative path */
    if (strchr(cmd, '/')) {
        /* Check if it exists and is executable */
        if (access(cmd, F_OK) == 0) {
            if (access(cmd, X_OK) == 0) {
                return cmd;  /* Executable */
            } else {
                return NULL;  /* Exists but not executable - caller should return 126 */
            }
        }
        return NULL;  /* Doesn't exist - caller should return 127 */
    }
    
    /* Search in path */
    for (int i = 0; i < path_count; i++) {
        snprintf(full_path, sizeof(full_path), "%s/%s", shell_path[i], cmd);
        
        if (access(full_path, F_OK) == 0) {
            if (access(full_path, X_OK) == 0) {
                return full_path;  /* Found and executable */
            } else {
                return NULL;  /* Found but not executable - 126 */
            }
        }
    }
    
    return NULL;  /* Not found in any path - 127 */
}
