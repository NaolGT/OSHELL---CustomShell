#define _GNU_SOURCE
#include "oshell.h"
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

/* Global variables */
char *old_pwd = NULL;
Alias aliases[MAX_ALIASES];
int alias_count = 0;

extern char **environ;

/* Built-in: cd */
int builtin_cd(char **args) {
    int argc = count_args(args);
    
    if (argc > 2) {
        print_error();
        return 1;
    }
    
    char *dir = NULL;
    int print_dir = 0;
    
    if (argc == 1) {
        /* cd with no args -> go to HOME */
        dir = getenv("HOME");
    } else if (strcmp(args[1], "-") == 0) {
        /* cd - -> go to OLDPWD and print */
        dir = old_pwd;
        print_dir = 1;
    } else if (strcmp(args[1], "--") == 0) {
        /* cd -- -> go to OLDPWD, don't print */
        dir = old_pwd;
        print_dir = 0;
    } else {
        dir = args[1];
    }
    
    if (!dir) {
        print_error();
        return 1;
    }
    
    /* Get current directory before changing */
    char cwd[MAX_LINE];
    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        print_error();
        return 1;
    }
    
    /* Change directory */
    if (chdir(dir) != 0) {
        print_error();
        return 1;
    }
    
    /* Update OLDPWD */
    if (old_pwd)
        free(old_pwd);
    old_pwd = strdup(cwd);
    setenv("OLDPWD", cwd, 1);
    
    /* Update PWD */
    char new_cwd[MAX_LINE];
    if (getcwd(new_cwd, sizeof(new_cwd)) != NULL) {
        setenv("PWD", new_cwd, 1);
        if (print_dir)
            printf("%s\n", new_cwd);
    }
    
    return 0;
}

/* Built-in: env */
int builtin_env(char **args) {
    if (count_args(args) > 1) {
        print_error();
        return 1;
    }
    
    for (int i = 0; environ[i] != NULL; i++) {
        printf("%s\n", environ[i]);
    }
    return 0;
}

/* Built-in: setenv */
int builtin_setenv(char **args) {
    int argc = count_args(args);
    
    if (argc != 3) {
        print_error();
        return 1;
    }
    
    if (setenv(args[1], args[2], 1) != 0) {
        print_error();
        return 1;
    }
    
    return 0;
}

/* Built-in: unsetenv */
int builtin_unsetenv(char **args) {
    int argc = count_args(args);
    
    if (argc != 2) {
        print_error();
        return 1;
    }
    
    if (unsetenv(args[1]) != 0) {
        print_error();
        return 1;
    }
    
    return 0;
}

/* Built-in: alias */
int builtin_alias(char **args) {
    int argc = count_args(args);
    
    /* alias with no args: print all aliases */
    if (argc == 1) {
        for (int i = 0; i < alias_count; i++) {
            printf("%s='%s'\n", aliases[i].name, aliases[i].value);
        }
        return 0;
    }
    
    /* Process each argument */
    for (int i = 1; i < argc; i++) {
        char *eq = strchr(args[i], '=');
        
        if (eq == NULL) {
            /* Print specific alias: alias NAME */
            int found = 0;
            for (int j = 0; j < alias_count; j++) {
                if (strcmp(aliases[j].name, args[i]) == 0) {
                    printf("%s='%s'\n", aliases[j].name, aliases[j].value);
                    found = 1;
                    break;
                }
            }
            if (!found) {
                print_error();
                return 1;
            }
        } else {
            /* Define alias: alias NAME='VALUE' */
            *eq = '\0';
            char *name = args[i];
            char *value = eq + 1;
            
            /* Remove quotes from value if present */
            if (*value == '\'' || *value == '"') {
                value++;
                char *end = value + strlen(value) - 1;
                if (*end == '\'' || *end == '"')
                    *end = '\0';
            }
            
            /* Check if alias already exists */
            int found = -1;
            for (int j = 0; j < alias_count; j++) {
                if (strcmp(aliases[j].name, name) == 0) {
                    found = j;
                    break;
                }
            }
            
            if (found >= 0) {
                /* Update existing alias */
                free(aliases[found].value);
                aliases[found].value = strdup(value);
            } else {
                /* Add new alias */
                if (alias_count >= MAX_ALIASES) {
                    print_error();
                    return 1;
                }
                aliases[alias_count].name = strdup(name);
                aliases[alias_count].value = strdup(value);
                alias_count++;
            }
        }
    }
    
    return 0;
}

/* Main builtin handler */
int handle_builtin(char **args) {
    if (!args[0])
        return -1;
    
    /* Check for aliases first */
    for (int i = 0; i < alias_count; i++) {
        if (strcmp(args[0], aliases[i].name) == 0) {
            /* Expand alias - replace args[0] with alias value */
            /* For simplicity, we'll just replace the command name */
            /* A full implementation would parse the alias value */
            args[0] = aliases[i].value;
            break;
        }
    }
    
    if (strcmp(args[0], "exit") == 0) {
        if (args[1] && args[2]) {
            print_error();
            return 1;
        }
        exit(args[1] ? atoi(args[1]) : last_status);
    }
    
    if (strcmp(args[0], "cd") == 0)  //checking if command is cd
        return builtin_cd(args);
    
    if (strcmp(args[0], "env") == 0)
        return builtin_env(args);
    
    if (strcmp(args[0], "setenv") == 0)
        return builtin_setenv(args);
    
    if (strcmp(args[0], "unsetenv") == 0)
        return builtin_unsetenv(args);
    
    if (strcmp(args[0], "alias") == 0)
        return builtin_alias(args);
    
    if (strcmp(args[0], "path") == 0) {
        set_path(args);
        return 0;
    }
    
    return -1; // not a builtin
}
