#ifndef MAIN_H
#define MAIN_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>

#define BUILTIN    1
#define EXTERNAL   2
#define NO_COMMAND 3

#define JOB_STOPPED 2
#define JOB_RUNNING 1

#define ANSI_COLOR_RED     "\x1b[31m"
#define ANSI_COLOR_GREEN   "\x1b[32m"
#define ANSI_COLOR_YELLOW  "\x1b[33m"
#define ANSI_COLOR_BLUE    "\x1b[34m"
#define ANSI_COLOR_RESET   "\x1b[0m"
typedef struct job
{
    int    id;
    pid_t  pid;
    int    state;  
    char   cmd[100];
    struct job *next;
} job;

void scan_input(char *prompt, char *input_string);
char *get_command(char *input_string);

int  check_command_type(char *command);
void execute_internal_commands(char *input_string);
void execute_external_commands(char *input_string);
void extract_external_commands(void);

void insert_first(pid_t pid, char *cmd, int state);
void delete_first(void);
void delete_by_pid(pid_t pid);
void print_list(void);
void fg_job(void);
void bg_job(void);

#endif