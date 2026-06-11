#include <stdio.h>
#include "main.h"

extern char prompt_str[];// Prompt string
char *ext_cmds[160];// Array to hold external commands
extern job *head;// Head of the job list
char *cmd;// Command string
int pid    = 0;// PID of the currently running foreground process
int status = 0;// Status of the last executed command

void signal_handler(int sig)
{
    if (pid > 0)// If a foreground process is running, send the signal to it
        kill(pid, sig);
    else
    {
        write(STDOUT_FILENO, "\n", 1);// Print a newline to move to the next line after Ctrl+C or Ctrl+Z
        write(STDOUT_FILENO, prompt_str, strlen(prompt_str));// Re-display the prompt after handling the signal
    }
}
void sigchld_handler(int sig)
{
    int pid, status;// Wait for any child process to change state without blocking
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0)// Loop to reap all terminated child processes
    {
        if (WIFEXITED(status) || WIFSIGNALED(status))// If the child process exited normally or was terminated by a signal, remove it from the job list
            delete_by_pid(pid);// Remove the job from the list based on its PID
    }
}

void scan_input(char *prompt, char *input_str)
{
    extract_external_commands();// Extract external commands from file
    // Set up signal handlers
    signal(SIGINT,  signal_handler);
    signal(SIGTSTP, signal_handler);
    signal(SIGCHLD, sigchld_handler);
    while (1)// Main loop to read and execute commands
    {
        printf(ANSI_COLOR_GREEN "%s" ANSI_COLOR_RESET, prompt);// Display prompt
        fflush(stdout);// flush stdout to ensure prompt is displayed before input
        if (fgets(input_str, 100, stdin) == NULL)// Read user input
        {
            input_str[0] = '\0';// Handle EOF (Ctrl+D)
            continue; 
        }
        input_str[strcspn(input_str, "\n")] = '\0';// Remove trailing newline character
        if (strlen(input_str) == 0)// Ignore empty input
            continue;
        if (!strncmp(input_str, "PS1=", 4))// Handle prompt change
        {
            if (strchr(input_str + 4, ' ') != NULL)// Check for spaces in the new prompt
                printf(ANSI_COLOR_RED "ERROR: Prompt cannot contain spaces\n" ANSI_COLOR_RESET);
            else
                strcpy(prompt, input_str + 4);// Update prompt string
            continue;
        }
        int bg = 0;// Check for background execution
        if (input_str[strlen(input_str) - 1] == '&')// If command ends with '&', set background flag and remove '&' from input
        {
            bg = 1; // Set background flag
            input_str[strlen(input_str) - 1] = '\0';// Remove '&' from input string
            int len = strlen(input_str);
            if (len > 0 && input_str[len - 1] == ' ')// Remove trailing space if present after removing '&'
                input_str[len - 1] = '\0';
        }
        cmd     = get_command(input_str);// Extract command from input
        int ret = check_command_type(cmd);// Check if command is built-in, external, or not found
        if (ret == BUILTIN)// If built-in command, execute it
        {
            execute_internal_commands(input_str);// Execute built-in command
        }
        else if (ret == EXTERNAL)// If external command, execute it
        {
            pid = fork();// Fork a child process to execute the command
            if (pid > 0)// Parent process
            {
                char cmd_copy[100];
                strncpy(cmd_copy, input_str, sizeof(cmd_copy) - 1);
                cmd_copy[sizeof(cmd_copy) - 1] = '\0';
                if (bg)// If background execution, add job to list and print message
                {
                    insert_first(pid, cmd_copy, JOB_RUNNING);
                    printf(ANSI_COLOR_YELLOW "[%d] running in bg\n" ANSI_COLOR_RESET, pid);
                    pid = 0;
                }
                else// If foreground execution, wait for child process to finish and update status
                {
                    int wstatus;
                    waitpid(pid, &wstatus, WUNTRACED);
                    status = wstatus;
                    if (WIFSTOPPED(wstatus))// If child process is stopped, add job to list and print message
                    {
                        insert_first(pid, cmd_copy, JOB_STOPPED);
                        printf(ANSI_COLOR_YELLOW "\nStopped: %s\n" ANSI_COLOR_RESET, cmd_copy);
                    }
                    pid = 0;
                }
            }
            else// Child process executes the external command
            {
                signal(SIGINT,  SIG_DFL);// Reset signal handlers to default in child process
                signal(SIGTSTP, SIG_DFL);
                signal(SIGCHLD, SIG_DFL);
                char exec_copy[100];
                strncpy(exec_copy, input_str, sizeof(exec_copy) - 1);
                exec_copy[sizeof(exec_copy) - 1] = '\0';
                execute_external_commands(exec_copy);// Execute the external command
                exit(1);// Exit child process after execution
            }
        }
        else// If command not found, print error message
        {
            printf(ANSI_COLOR_RED "%s: Command not found\n" ANSI_COLOR_RESET, cmd);
        }
        pid = 0;// Reset pid for next command
    }
}