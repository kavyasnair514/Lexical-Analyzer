#ifndef LEXER_H
#define LEXER_H
#include<stdio.h>

#define normal 0
#define string 1
#define character 2
#define preprocessor 3
#define multilinecomnt 4
#define singlelinecomnt 5
#define BUFF_SIZE 100
#define MAX 100

extern int current_line;
extern char buffer[BUFF_SIZE];
extern int buf_index;
extern int state;


void lexer_state_handler(int,FILE * );
int symbol(char);
int is_operator(char);
void check_keyword(char []);
void check_eof_errors();
void check_missing_semicolon(int);
#endif