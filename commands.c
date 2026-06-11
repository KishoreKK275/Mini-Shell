#include <stdio.h>
#include "main.h"

extern char *ext_cmds[160];// Array to hold external commands
extern int pid;
extern int status;
// Array of built-in commands
char *builtins[] = { "echo", "printf", "read", "cd", "pwd", "pushd", "popd", "dirs", "let","eval", "fg", "bg",
                     "jobs","set", "unset", "export", "declare", "typeset","readonly", "getopts", "source",
                     "exit", "exec", "shopt", "caller", "true","type", "hash", "bind", "help", NULL};
job *head  = NULL;// Head of the linked list to manage jobs
int job_id = 1;// Global job ID counter
char *get_command(char *str)// Function to extract the first command from the input string
{
    static char word[64];// Static buffer to hold the extracted command
    int i = 0;
    while (*str && *str != ' ' && *str != '\t' && *str != '\n' && i < 63)// Loop to copy characters until a space, tab, or newline is encountered
        word[i++] = *str++;
    word[i] = '\0';
    return word;
}
int check_command_type(char *cmd)// Function to determine if the command is built-in, external, or not found
{
    for (int i = 0; builtins[i]; i++)// Loop through built-in commands to check for a match
        if (!strcmp(cmd, builtins[i]))
            return BUILTIN;// Return BUILTIN if a match is found

    for (int i = 0; ext_cmds[i]; i++)// Loop through external commands to check for a match
        if (!strcmp(cmd, ext_cmds[i]))
            return EXTERNAL;// Return EXTERNAL if a match is found in the external commands list

    return NO_COMMAND;// Return NO_COMMAND if the command is not found in either list
}

void insert_first(pid_t pid, char *cmd, int state)
{
    job *new = malloc(sizeof(job));// Allocate memory for a new job
    if (new == NULL)
        return;
    // Initialize the new job's fields
    new->id = job_id++;
    new->pid = pid;
    new->state = state;
    strcpy(new->cmd, cmd);
    new->next = NULL;
    // Insert new job in the linked list
    if (head == NULL)
    {
        head = new;
    }
    else
    {
        job *temp = head;
        while (temp->next)
            temp = temp->next;

        temp->next = new;
    }
}
void delete_by_pid(pid_t pid)
{
    job *prev = NULL, *temp = head;
    while (temp)// Loop through the linked list to find the job with the specified PID
    {
        if (temp->pid == pid)// If a match is found, remove the job from the list and free its memory
        {
            if (prev)
                prev->next = temp->next;
            else
                head = temp->next;
            free(temp);
            return;
        }
        // Move to the next job in the list
        prev = temp;
        temp = temp->next;
    }
}
void delete_first()
{
    if (!head) return;// If the list is empty, return
    job *temp = head;// Store the current head of the list
    head = head->next;// Update the head to the next job in the list
    free(temp);// Free the memory of the removed job
}
void print_list()
{
    if (!head)// If the list is empty, print a message and return
    {
        printf(ANSI_COLOR_RED "There are no pending jobs\n" ANSI_COLOR_RESET);
        return;
    }
    // Loop through the linked list and print the details of each job
    job *temp = head;
    int display_id = 1; // Variable to assign display IDs to jobs in the output
    while (temp)
    {
        const char *state_str =(temp->state == JOB_RUNNING) ? "Running" : "Stopped";// Determine the state of the job as a string for display
        printf("[%d] %d %-10s %s\n",display_id, temp->pid, state_str, temp->cmd);// Print the job details in a formatted manner
        temp = temp->next;// Move to the next job in the list
        display_id++; // Increment the display ID for the next job
    }
}
void fg_job()
{
    // Loop through the linked list to find the most recently stopped job
    job *t = NULL;
    job *temp = head;
    while (temp)// Loop through the linked list to find the most recently stopped job
    {
        if (temp->state == JOB_STOPPED)// If a stopped job is found, store it in variable t
            t = temp;
        temp = temp->next;
    }
    if (!t || t->state != JOB_STOPPED)// If no stopped job is found, print a message and return
    {
        printf(ANSI_COLOR_RED "There are no pending jobs\n" ANSI_COLOR_RESET);
        return;
    }
    pid = t->pid;// Set the global PID variable to the PID of the job to be brought to the foreground
    if (kill(pid, SIGCONT) == -1)// Send a SIGCONT signal to the process to continue its execution
    {
        perror("fg");
        pid = 0;
        return;
    }
    waitpid(pid, &status, WUNTRACED);// Wait for the process to change state (either exit or stop)
    if (!WIFSTOPPED(status))// If the process has exited, remove it from the job list
        delete_by_pid(pid);
    else
        t->state = JOB_STOPPED;// If the process is stopped, update its state in the job list
    pid = 0;// Reset the global PID variable to indicate that no process is currently in the foreground
}
void bg_job()
{
    // Loop through the linked list to find the most recently stopped job
    job *t = NULL;
    job *temp = head;
    while (temp)
    {
        if (temp->state == JOB_STOPPED)// If a stopped job is found, store it in variable t
            t = temp;
        temp = temp->next;
    }
    if (!t || t->state != JOB_STOPPED)// If no stopped job is found, print a message and return
    {
        printf(ANSI_COLOR_RED "There are no pending jobs\n" ANSI_COLOR_RESET);
        return;
    }
    if (kill(t->pid, SIGCONT) == -1)// Send a SIGCONT signal to the process to continue its execution in the background
    {
        perror("bg");
        return;
    }
    // Update the state of the job to running and print a message indicating that the job has been resumed in the background
    t->state = JOB_RUNNING;
    int display_id = 1;// Variable to assign display IDs to jobs in the output
    job *tmp = head;// Loop through the linked list to find the display ID of the job that has been resumed
    while (tmp && tmp != t)// Loop through the linked list to find the display ID of the job that has been resumed
    {
        display_id++;
        tmp = tmp->next;
    }
    printf(ANSI_COLOR_YELLOW "[%d]+ %s &\n" ANSI_COLOR_RESET,display_id, t->cmd);// Print a message indicating that the job has been resumed in the background, including its display ID and command
}
void execute_internal_commands(char *input_str)// Function to execute built-in commands based on the input string
{
    if (!strcmp(input_str, "exit"))// If the command is "exit", terminate the shell
        exit(0);
    else if (!strcmp(input_str, "pwd"))// If the command is "pwd", print the current working directory
    {
        char buf[256];// Buffer to hold the current working directory
        getcwd(buf, sizeof(buf));// Get the current working directory and store it in the buffer
        printf("%s\n", buf);
    }
    else if (!strncmp(input_str, "cd", 2))// If the command starts with "cd", change the current working directory
    {
        if (strlen(input_str) <= 2)// If the command is just "cd" without any arguments, change to the home directory
            chdir(getenv("HOME"));
        else if (chdir(input_str + 3) != 0)// If the command is "cd" followed by a directory path, attempt to change to that directory and print an error message if it fails
            perror("cd");
    }
    else if (!strcmp(input_str, "jobs"))// If the command is "jobs", print the list of current jobs
        print_list();
    else if (!strcmp(input_str, "fg"))// If the command is "fg", bring the most recently stopped job to the foreground
        fg_job();
    else if (!strcmp(input_str, "bg"))// If the command is "bg", resume the most recently stopped job in the background
        bg_job();
    else if (!strcmp(input_str, "echo $$"))// If the command is "echo $$", print the PID of the shell process
        printf("%d\n", getpid());
    else if (!strcmp(input_str, "echo $?"))// If the command is "echo $?", print the exit status of the last executed command
        printf("%d\n", WEXITSTATUS(status));// WEXITSTATUS is a macro to extract the exit status from the status variable
    else if (!strcmp(input_str, "echo $SHELL"))// If the command is "echo $SHELL", print the value of the SHELL environment variable, which typically contains the path to the shell executable
        printf("%s\n", getenv("SHELL"));// getenv is a function to retrieve the value of an environment variable
}
void execute_external_commands(char *cmd)// Function to execute external commands, including handling of pipelines
{
    char *cmds[10];// Array to hold individual commands in a pipeline
    int n = 0;// Variable to count the number of commands in the pipeline
    char *t = strtok(cmd, "|");// Use strtok to split the input command string into individual commands based on the pipe character
    while (t)// Loop to store each command in the cmds array until there are no more commands to process
    {
        cmds[n++] = t;// Store the current command in the cmds array and increment the command count
        t = strtok(NULL, "|");// Continue to split the input string until all commands have been extracted
    }
    if (n == 1)// If there is only one command (no pipeline), execute it directly
    {
        char *argv[10];// Array to hold the arguments for the command
        int i = 0;// Variable to count the number of arguments for the command
        char *a = strtok(cmds[0], " ");// Use strtok to split the command into arguments based on spaces
        while (a)// Loop to store each argument in the argv array until there are no more arguments to process
        {
            argv[i++] = a;// Store the current argument in the argv array and increment the argument count
            a = strtok(NULL, " ");// Continue to split the command string until all arguments have been extracted
        }
        argv[i] = NULL;// Null-terminate the argv array to indicate the end of arguments for execvp
        execvp(argv[0], argv);// Execute the command using execvp, which replaces the current process image with a new process image specified by argv
        perror("execvp");
        exit(1);
    }

    int prev_fd = -1, fd[2];// Variables to manage file descriptors for piping between commands in the pipeline
    pid_t last_pid = -1;// Variable to store the PID of the last child process created for the pipeline
    for (int i = 0; i < n; i++)// Loop through each command in the pipeline to set up pipes and execute them
    {
        pipe(fd);// Create a pipe for inter-process communication between the current command and the next command in the pipeline
        pid_t cpid = fork();// Fork a new process to execute the current command in the pipeline
        if (cpid == 0)// If in the child process, set up the necessary file descriptors for input and output based on the position of the command in the pipeline
        {
            if (prev_fd != -1)// If this is not the first command in the pipeline, set up the input for the current command to read from the previous command's output  
            {
                dup2(prev_fd, 0);// Redirect the standard input (file descriptor 0) to read from the previous file descriptor (prev_fd), allowing the current command to receive input from the previous command in the pipeline
                close(prev_fd);// Close the previous file descriptor in the child process, as it is no longer needed after being duplicated to standard input
            }
            if (i < n - 1)// If this is not the last command in the pipeline, set up the output for the current command to write to the next command's input
                dup2(fd[1], 1);
            // Close the file descriptors for the pipe in the child process
            close(fd[0]);
            close(fd[1]);
            char *argv[10];// Array to hold the arguments for the current command
            int j = 0;
            char *a = strtok(cmds[i], " ");// Use strtok to split the current command into arguments based on spaces
            while (a)
            {
                argv[j++] = a;
                a = strtok(NULL, " ");// Continue to split the command string until all arguments have been extracted
            }
            argv[j] = NULL;
            execvp(argv[0], argv);// Execute the current command 
            perror("execvp");
            exit(1);
        }
        last_pid = cpid;// Store the PID of the last child process created for the pipeline
        if (prev_fd != -1)// If this is not the first command in the pipeline, close the previous file descriptor as it is no longer needed in the parent process
            close(prev_fd);
        close(fd[1]);// Close the write end of the pipe in the parent process, as it will only read from the pipe
        prev_fd = fd[0];// Update prev_fd to the read end of the pipe for the next iteration, allowing the next command in the pipeline to read from it
    }
    if (last_pid > 0)// After setting up and executing all commands in the pipeline, wait for the last child process to finish to ensure that the entire pipeline has completed before returning control to the shell
        waitpid(last_pid, NULL, 0);
}
void extract_external_commands(void)// Function to read external commands from a file and store them in the ext_cmds array
{
    FILE *fp = fopen("external_commands.txt", "r");// Open the file containing external commands for reading
    if (fp == NULL)
    {
        perror("fopen"); 
        return; 
    }
    char buffer[64];// Buffer to hold each line read from the file
    int i = 0;
    while (fgets(buffer, sizeof(buffer), fp))// Loop to read each line from the file until the end of the file is reached, storing each command in the ext_cmds array
    {
        buffer[strcspn(buffer, "\n")] = '\0';// Remove the newline character from the end of the line read from the file
        ext_cmds[i] = malloc(strlen(buffer) + 1);// Allocate memory for the current command in the ext_cmds array, ensuring enough space for the command string and a null terminator

        if (!ext_cmds[i]) 
        {
            perror("malloc"); 
            fclose(fp); 
            return; 
        }
        strcpy(ext_cmds[i], buffer);// Copy the command from the buffer into the allocated space in the ext_cmds array
        i++;
    }
    ext_cmds[i] = NULL;// Null-terminate the ext_cmds array to indicate the end of the list of external commands
    fclose(fp);// Close the file after reading all commands
}