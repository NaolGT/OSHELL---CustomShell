#define _GNU_SOURCE
#include "oshell.h"
#include <string.h>
#include <unistd.h> //provides access, fork, execv
#include <sys/wait.h> //provides waitpid
#include <stdlib.h>
#include <fcntl.h>

/* Check if command has redirection and extract filename */
int has_redirection(char *cmd, char **filename) {
    int redir_count = 0;
    char *p = cmd;
    char *last_redir = NULL;
    
    /* Count redirections and find last one */
    while ((p = strchr(p, '>')) != NULL) {
        redir_count++;
        last_redir = p;
        p++;
    }
    
    if (redir_count == 0)
        return 0;
    
    if (redir_count > 1) {
        print_error();
        return -1;  /* Error: multiple redirections */
    }
    
    /* Extract filename after > */
    char *file_start = last_redir + 1;
    while (*file_start == ' ' || *file_start == '\t')
        file_start++;
    
    if (*file_start == '\0') {
        print_error();
        return -1;  /* Error: no filename */
    }
    
    /* Copy filename and remove trailing whitespace */
    static char fname[MAX_LINE];
    int i = 0;
    while (file_start[i] && file_start[i] != ' ' && file_start[i] != '\t' && 
           file_start[i] != '\n' && file_start[i] != ';' && 
           file_start[i] != '&' && file_start[i] != '|')
        i++;
    
    strncpy(fname, file_start, i);
    fname[i] = '\0';
    
    /* Check for multiple filenames (space after filename) */
    char *check = file_start + i;
    while (*check == ' ' || *check == '\t')
        check++;
    if (*check != '\0' && *check != '\n' && *check != ';' && 
        *check != '&' && *check != '|') {
        print_error();
        return -1;  /* Error: multiple filenames */
    }
    
    *filename = fname;
    
    /* Remove redirection from command */
    *last_redir = '\0';
    
    return 1;
}

/* Execute a single command with args */
int execute_single_command(char **args) {
    if (!args[0])
        return 0;
    
    /* Check if it's a builtin */
    int r = handle_builtin(args);
    if (r >= 0) {
        return r;
    }
    
    /* Search for command in PATH */
    char *cmd_path = find_in_path(args[0]);
    
    if (!cmd_path) {
        /* Command not found or not executable */
        print_error();
        /* Check if it exists but not executable vs not found */
        if (strchr(args[0], '/') && access(args[0], F_OK) == 0) {
            return 126;  /* Exists but not executable */
        }
        return 127;  /* Not found */
    }
    
    /* Execute external command */
    pid_t pid = fork();
    if (pid == 0) {
        execv(cmd_path, args);
        exit(127);
    }
    
    int status;
    waitpid(pid, &status, 0);
    return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
}

/* Main command executor */
int execute_command(char *line) {
    /* Remove comments */
    char *comment = strchr(line, '#');
    if (comment)  //comment is a char pointer to the first occurrence of '#'
        *comment = '\0'; //if comment is #, it will be replaced with null character
    
    /* Expand variables */
    char *expanded = expand_vars(line);
    
    /* Make a working copy */
    char work[MAX_LINE];
    strncpy(work, expanded, MAX_LINE - 1);
    work[MAX_LINE - 1] = '\0';
    
    /* Split by ; (sequential execution) */
    char *saveptr_seq;
    char *seq_cmd = strtok_r(work, ";\n", &saveptr_seq);
    
    while (seq_cmd) {
        seq_cmd = trim(seq_cmd);
        
        if (*seq_cmd == '\0') {
            seq_cmd = strtok_r(NULL, ";\n", &saveptr_seq);
            continue;
        }
        
        /* Check for parallel execution (&) */
        char *amp_pos = strchr(seq_cmd, '&');
        if (amp_pos) {
            /* Check if it's && (conditional AND) */
            if (*(amp_pos + 1) == '&') {
                /* Conditional AND: cmd1 && cmd2 */
                *amp_pos = '\0';
                char *cmd1 = trim(seq_cmd);
                char *cmd2 = trim(amp_pos + 2);
                
                /* Handle redirection for cmd1 */
                char *redir_file = NULL;
                int redir_result = has_redirection(cmd1, &redir_file);
                if (redir_result < 0) {
                    seq_cmd = strtok_r(NULL, ";\n", &saveptr_seq);
                    continue;
                }
                
                int saved_stdout = -1, saved_stderr = -1;
                if (redir_result > 0) {
                    int fd = open(redir_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                    if (fd < 0) {
                        print_error();
                        seq_cmd = strtok_r(NULL, ";\n", &saveptr_seq);
                        continue;
                    }
                    saved_stdout = dup(STDOUT_FILENO);
                    saved_stderr = dup(STDERR_FILENO);
                    dup2(fd, STDOUT_FILENO);
                    dup2(fd, STDERR_FILENO);
                    close(fd);
                }
                
                /* Execute cmd1 */
                char *args1[64];
                char cmd1_copy[MAX_LINE];
                strncpy(cmd1_copy, cmd1, MAX_LINE - 1);
                parse_args(cmd1_copy, args1);
                last_status = execute_single_command(args1);
                
                if (redir_result > 0) {
                    dup2(saved_stdout, STDOUT_FILENO);
                    dup2(saved_stderr, STDERR_FILENO);
                    close(saved_stdout);
                    close(saved_stderr);
                }
                
                /* Execute cmd2 only if cmd1 succeeded */
                if (last_status == 0) {
                    redir_file = NULL;
                    redir_result = has_redirection(cmd2, &redir_file);
                    if (redir_result < 0) {
                        seq_cmd = strtok_r(NULL, ";\n", &saveptr_seq);
                        continue;
                    }
                    
                    if (redir_result > 0) {
                        int fd = open(redir_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                        if (fd < 0) {
                            print_error();
                            seq_cmd = strtok_r(NULL, ";\n", &saveptr_seq);
                            continue;
                        }
                        saved_stdout = dup(STDOUT_FILENO);
                        saved_stderr = dup(STDERR_FILENO);
                        dup2(fd, STDOUT_FILENO);
                        dup2(fd, STDERR_FILENO);
                        close(fd);
                    }
                    
                    char *args2[64];
                    char cmd2_copy[MAX_LINE];
                    strncpy(cmd2_copy, cmd2, MAX_LINE - 1);
                    parse_args(cmd2_copy, args2);
                    last_status = execute_single_command(args2);
                    
                    if (redir_result > 0) {
                        dup2(saved_stdout, STDOUT_FILENO);
                        dup2(saved_stderr, STDERR_FILENO);
                        close(saved_stdout);
                        close(saved_stderr);
                    }
                }
            } else {
                /* Parallel execution: cmd1 & cmd2 & ... */
                char *par_cmds[64];
                int par_count = 0;
                
                char *saveptr_par;
                char *par_cmd = strtok_r(seq_cmd, "&", &saveptr_par);
                while (par_cmd && par_count < 64) {
                    par_cmds[par_count++] = trim(par_cmd);
                    par_cmd = strtok_r(NULL, "&", &saveptr_par);
                }
                
                /* Fork and execute each command */
                pid_t pids[64];
                int pid_count = 0;
                
                for (int i = 0; i < par_count; i++) {
                    if (*par_cmds[i] == '\0')
                        continue;
                    
                    char *redir_file = NULL;
                    int redir_result = has_redirection(par_cmds[i], &redir_file);
                    if (redir_result < 0)
                        continue;
                    
                    pid_t pid = fork();
                    if (pid == 0) {
                        /* Child process */
                        if (redir_result > 0) {
                            int fd = open(redir_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                            if (fd < 0) {
                                print_error();
                                exit(1);
                            }
                            dup2(fd, STDOUT_FILENO);
                            dup2(fd, STDERR_FILENO);
                            close(fd);
                        }
                        
                        char *args[64];
                        char cmd_copy[MAX_LINE];
                        strncpy(cmd_copy, par_cmds[i], MAX_LINE - 1);
                        parse_args(cmd_copy, args);
                        int status = execute_single_command(args);
                        exit(status);
                    }
                    pids[pid_count++] = pid;
                }
                
                /* Wait for all parallel commands */
                for (int i = 0; i < pid_count; i++) {
                    int status;
                    waitpid(pids[i], &status, 0);
                    last_status = WIFEXITED(status) ? WEXITSTATUS(status) : 1;
                }
            }
        } else {
            /* Check for || (conditional OR) */
            char *or_pos = strstr(seq_cmd, "||");
            if (or_pos) {
                *or_pos = '\0';
                char *cmd1 = trim(seq_cmd);
                char *cmd2 = trim(or_pos + 2);
                
                /* Handle redirection for cmd1 */
                char *redir_file = NULL;
                int redir_result = has_redirection(cmd1, &redir_file);
                if (redir_result < 0) {
                    seq_cmd = strtok_r(NULL, ";\n", &saveptr_seq);
                    continue;
                }
                
                int saved_stdout = -1, saved_stderr = -1;
                if (redir_result > 0) {
                    int fd = open(redir_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                    if (fd < 0) {
                        print_error();
                        seq_cmd = strtok_r(NULL, ";\n", &saveptr_seq);
                        continue;
                    }
                    saved_stdout = dup(STDOUT_FILENO);
                    saved_stderr = dup(STDERR_FILENO);
                    dup2(fd, STDOUT_FILENO);
                    dup2(fd, STDERR_FILENO);
                    close(fd);
                }
                
                /* Execute cmd1 */
                char *args1[64];
                char cmd1_copy[MAX_LINE];
                strncpy(cmd1_copy, cmd1, MAX_LINE - 1);
                parse_args(cmd1_copy, args1);
                last_status = execute_single_command(args1);
                
                if (redir_result > 0) {
                    dup2(saved_stdout, STDOUT_FILENO);
                    dup2(saved_stderr, STDERR_FILENO);
                    close(saved_stdout);
                    close(saved_stderr);
                }
                
                /* Execute cmd2 only if cmd1 failed */
                if (last_status != 0) {
                    redir_file = NULL;
                    redir_result = has_redirection(cmd2, &redir_file);
                    if (redir_result < 0) {
                        seq_cmd = strtok_r(NULL, ";\n", &saveptr_seq);
                        continue;
                    }
                    
                    if (redir_result > 0) {
                        int fd = open(redir_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                        if (fd < 0) {
                            print_error();
                            seq_cmd = strtok_r(NULL, ";\n", &saveptr_seq);
                            continue;
                        }
                        saved_stdout = dup(STDOUT_FILENO);
                        saved_stderr = dup(STDERR_FILENO);
                        dup2(fd, STDOUT_FILENO);
                        dup2(fd, STDERR_FILENO);
                        close(fd);
                    }
                    
                    char *args2[64];
                    char cmd2_copy[MAX_LINE];
                    strncpy(cmd2_copy, cmd2, MAX_LINE - 1);
                    parse_args(cmd2_copy, args2);
                    last_status = execute_single_command(args2);
                    
                    if (redir_result > 0) {
                        dup2(saved_stdout, STDOUT_FILENO);
                        dup2(saved_stderr, STDERR_FILENO);
                        close(saved_stdout);
                        close(saved_stderr);
                    }
                }
            } else {
                /* Simple command with possible redirection */
                char *redir_file = NULL;
                int redir_result = has_redirection(seq_cmd, &redir_file);
                if (redir_result < 0) {
                    seq_cmd = strtok_r(NULL, ";\n", &saveptr_seq);
                    continue;
                }
                
                int saved_stdout = -1, saved_stderr = -1;
                if (redir_result > 0) {
                    int fd = open(redir_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                    if (fd < 0) {
                        print_error();
                        seq_cmd = strtok_r(NULL, ";\n", &saveptr_seq);
                        continue;
                    }
                    saved_stdout = dup(STDOUT_FILENO);
                    saved_stderr = dup(STDERR_FILENO);
                    dup2(fd, STDOUT_FILENO);
                    dup2(fd, STDERR_FILENO);
                    close(fd);
                }
                
                char *args[64];
                char cmd_copy[MAX_LINE];
                strncpy(cmd_copy, seq_cmd, MAX_LINE - 1);
                parse_args(cmd_copy, args);
                last_status = execute_single_command(args);
                
                if (redir_result > 0) {
                    dup2(saved_stdout, STDOUT_FILENO);
                    dup2(saved_stderr, STDERR_FILENO);
                    close(saved_stdout);
                    close(saved_stderr);
                }
            }
        }
        
        seq_cmd = strtok_r(NULL, ";\n", &saveptr_seq);
    }
    
    return last_status;
}
