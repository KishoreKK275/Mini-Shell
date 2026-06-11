#include<stdio.h>
#include"main.h"

char prompt_str[30] = "Minishell$:"; // default prompt

int main()
{
    char input_str[100];// buffer to store user input
    system("clear"); 
    scan_input(prompt_str, input_str);// start scanning user input
    return 0;
}