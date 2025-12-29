#ifndef OSHELL_H
#define OSHELL_H

#include <stdio.h>

#define MAX_LINE 1024
#define ERR_MSG "An error has occurred\n"
#define MAX_ALIASES 100

/* alias structure */
typedef struct {
    char *name;
    char *value;
} Alias;

/* globals */
extern int last_status;  // This externs are for values outside this file and can be accessed by other files that include this header
extern char *old_pwd;   //to store the previous working directory
extern Alias aliases[MAX_ALIASES]; 
extern int alias_count; 

/* utils */
void print_error(void);
char *trim(char *s);
int count_args(char **args);

/* path */
void init_default_path(void);
void set_path(char **args);
char *find_in_path(char *cmd);
char **get_shell_path(void);
int get_path_count(void);

/* variables */
char *expand_vars(char *line);

/* builtins */
int handle_builtin(char **args);
int builtin_cd(char **args);
int builtin_env(char **args);
int builtin_setenv(char **args);
int builtin_unsetenv(char **args);
int builtin_alias(char **args);

/* executor */
int execute_command(char *cmd);
int parse_args(char *cmd, char **args);
int execute_single_command(char **args);

/* redirection */
int has_redirection(char *cmd, char **filename);
int setup_redirection(char *filename);




/* signals */
void setup_signals(void);

#endif
