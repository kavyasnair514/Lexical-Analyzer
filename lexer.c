#include<stdio.h>
#include "lexer.h"
#include<string.h>
#include<ctype.h>

char stack[MAX];
int bracket_line[MAX];
int top=-1;
char buffer[BUFF_SIZE];
int buf_index=0;
int state=normal;
int construct_line=0;
int escape=0;
int current_line = 1;
char previous_token[BUFF_SIZE];
int previous_line = 1;
int previous_can_end = 0;
int previous_checked = 0;
int function_type = 0;
// 1 = printf
// 2 = scanf
// 3 = function declaration
int pending_function_type = 0;
int paren_count = 0;
int function_call_completed = 0;
int function_line = 0;
const char* res_kwords_data[] = {"const", "volatile", "extern", "auto", "register","static", "signed", "unsigned", "short", "long","double", "char", "int", "float", "struct","union", "enum", "void", "typedef"};
const char* res_kwords_non_data[] = {"goto", "return", "continue", "break","if", "else", "for", "while", "do","switch", "case", "default", "sizeof"};
const char operators[] = {'/', '+', '*', '-', '%', '=', '<', '>', '~', '&', '!', '^', '|'};
const char symbols[] = {'(', ')', '{', '}','[',']', ':',';','.',','};

void remember_token(char token[], int can_end){
    strcpy(previous_token, token);
    previous_line = current_line;
    previous_can_end = can_end;
    previous_checked = 0;
}
void check_missing_semicolon(int line)
{
    if(previous_can_end == 0){
        return;
    }
    if(previous_checked == 1){
        return;
    }
    if(previous_line >= line){
        return;
    }
    printf("ERROR: Missing semicolon after '%s' at line %d\n",previous_token, previous_line);
    previous_checked = 1;
}
void check_keyword(char buffer[]){
    for(int i = 0; i < sizeof(res_kwords_data) / sizeof(res_kwords_data[0]); i++){
        if(strcmp(buffer, res_kwords_data[i]) == 0){
            printf("%s : Data keyword\n",buffer);
            remember_token(buffer, 0);
            return;
        }
    }
    for(int i = 0; i < sizeof(res_kwords_non_data) / sizeof(res_kwords_non_data[0]); i++){
        if(strcmp(buffer, res_kwords_non_data[i]) == 0){
            printf("%s : non-Data keyword\n",buffer);
            if(strcmp(buffer, "return") == 0 || strcmp(buffer, "break") == 0 || strcmp(buffer, "continue") == 0){
                remember_token(buffer, 1);
            }
            else{
                remember_token(buffer, 0);
            }
            
            return;
        }
    }
    printf("%s : Identifier\n",buffer);
     if(function_type == 0 && paren_count == 0 && function_call_completed == 0){
        if(strcmp(buffer, "printf") == 0){
             pending_function_type = 1;
            function_line = current_line;
        }
        else if(strcmp(buffer, "scanf") == 0){
            pending_function_type = 2;
           function_line = current_line;
        }
        else{
            pending_function_type = 3;
           function_line = current_line;
        }
    }

    remember_token(buffer, 1);

}
int is_operator(char ch){
    for(int i=0;i<sizeof(operators)/sizeof(operators[0]);i++){
        if(operators[i]==ch){
            return 1;
        }
    }
    return 0;
}
int is_symbol(char ch)
{
    char *name[] = {"opening parenthesis","Closing parenthesis","Opening curly brace","Closing curly brace","Opening square bracket","Closing square bracket","colon","semicolon","dot","comma"};
    for(int i=0; i<sizeof(symbols)/sizeof(symbols[0]);i++){
        if(symbols[i] == ch){
            printf("%c : %s\n", ch, name[i]);
            if(ch=='(' || ch=='{' || ch=='['){
                stack[++top] = ch;
                bracket_line[top] = current_line;
                if(ch == '(' && pending_function_type != 0){
                    function_type = pending_function_type;
                    pending_function_type = 0;
                    paren_count = 1;
                }
                else if(ch == '(' && function_type != 0){
                    paren_count++;
                }
            }
            else if(ch==')' || ch=='}' || ch==']'){
                if(top==-1){
                   printf("ERROR: Unexpected closing bracket %c at line %d\n", ch,current_line);
                   return 1; 
                }
                if((ch == ')' && stack[top] == '(') || (ch == '}' && stack[top] == '{') || (ch == ']' && stack[top] == '[')){
                    if(ch == ')' && function_type != 0 && paren_count > 0){
                        paren_count--;
                        if(paren_count == 0){
                           function_call_completed = 1;
                        }
                    }
                    top--;
                }
               else{
                printf("ERROR: Mismatched bracket %c at line %d\n", ch,current_line);
               }
            }
            if(ch==';'){
                function_type = 0;
               pending_function_type = 0;
               paren_count = 0;
               function_call_completed = 0;
                remember_token(";",0);
            }
            else{
                 remember_token("",0);
            }
            return 1;
        }
    }

    return 0;
}

 void check_eof_errors(){
    while(top >= 0){
        printf("ERROR: Unclosed opening bracket '%c' from line %d\n",stack[top], bracket_line[top]);
        top--;
    }
     if(state==string){
        printf("ERROR: Unterminated string literal starting at line %d\n", construct_line);
    }
    if(state==character){
        printf("ERROR: Unterminated character constant starting at line %d\n", construct_line);
    }
     if(state==multilinecomnt){
        printf("ERROR: Unterminated multiline comment starting at line %d\n", construct_line);
    }
    if(function_call_completed == 1){
        printf("ERROR: Missing semicolon after function call at line %d\n",function_line);
    }
}
 void lexer_state_handler(int ch,FILE *fp){
    if(state==preprocessor){
         // Remove carriage return if present
        if(buf_index > 0 && buffer[buf_index - 1] == '\r')
        {
            buf_index--;
        }
        if(ch=='\n'){
            buffer[buf_index]='\0';
            printf("%s : preprocessor directive\n",buffer);
            buf_index=0;
            state=normal;
        }
        else{
            buffer[buf_index++]=ch;
        }
        return;
    }
    else if(state==singlelinecomnt){
        if(buf_index > 0 && buffer[buf_index - 1] == '\r')
        {
            buf_index--;
        }
        if(ch=='\n'){
            buffer[buf_index]='\0';
            printf("%s : single line comment\n",buffer);
            buf_index=0;
            state=normal;
        }
        else{
             buffer[buf_index++]=ch;
        }
        return;
    }
    else if(state==multilinecomnt){
        buffer[buf_index++]=ch;
        if(ch=='*'){
            int next=fgetc(fp);
            if(next=='/'){
               buffer[buf_index++]=next;
               buffer[buf_index]='\0';
               printf("%s : double line comment\n",buffer);
               buf_index=0;
                state=normal;
            }
            else{
                if(next!=EOF){
                    ungetc(next,fp);
                }
            }
        }
        return;
    }
    else if(state==string){
        if(ch == '\n' && escape == 0){
        printf("ERROR: Unterminated string literal starting at line %d\n",construct_line);

        state = normal;
        buf_index = 0;
        escape = 0;
        return;
        }
        buffer[buf_index++]=ch;

        if(escape == 1){
            escape = 0;
        }
        else if(ch == '\\'){
           escape = 1;
        }
        else if(ch=='"'){
            buffer[buf_index]='\0';
            printf("%s : string literal\n",buffer);
             remember_token(buffer, 1);
            buf_index=0;
            state=normal;
        }
        return;
    }
    else if(state==character){
        buffer[buf_index++]=ch;
         if(escape == 1){
            escape = 0;
        }
        else if(ch == '\\'){
           escape = 1;
        }
        else if(ch=='\''){
            buffer[buf_index]='\0';
            printf("%s :  character constant\n",buffer);
             remember_token(buffer, 1);
            buf_index=0;
            state=normal;
        }
        return;
    }
    if(ch=='/'){
        buf_index=0;
        buffer[buf_index++]=ch;
        int next=fgetc(fp);
        if(next=='/'){
             buffer[buf_index++]=next;
             state=singlelinecomnt;
             return;
        }
        else if(next=='*') {
            buffer[buf_index++]=next;
             state=multilinecomnt;
             construct_line=current_line;
             return;
        } 
        else{
            if(next!=EOF){
                ungetc(next,fp);
            }
        }
    }
    if(pending_function_type != 0 && !isspace((unsigned char)ch) && ch != '('){
        pending_function_type = 0;
    }
      if(function_call_completed == 1 && !isspace((unsigned char)ch) && ch != ';'){
        if(function_type == 3 && ch == '{'){

        }
        else{
            printf("ERROR: Missing semicolon after function call at line %d\n",function_line);
        }
        function_type = 0;
        paren_count = 0;
        function_call_completed = 0;
      }
    //condition to find preprocessor directive.
    if(ch=='#'){
       
        buf_index=0;
        buffer[buf_index++]=ch;
        state=preprocessor;
        return;
    }
    //condition to find string literal.
    if(ch=='"'){
        buf_index=0;
        buffer[buf_index++]=ch;
        state=string;
        construct_line = current_line;
        return;
    }
    //condition to find character.
    if(ch =='\''){
        buf_index=0;
        buffer[buf_index++]=ch;
        state=character;
        construct_line=current_line;
        return;
    }

   // condition to find numberical constants.
   if(isdigit((unsigned char)ch)){
        buf_index = 0;
        int dot_count = 0;
        buffer[buf_index++] = ch;
        while(1){
            int next = fgetc(fp);
            if(next != EOF && isdigit(next)){
               buffer[buf_index++] = next;
            }
            else if(next=='.'&& dot_count==0){
                dot_count++;
                buffer[buf_index++]=next;
            }
            else if((next=='f' || next=='F') && dot_count==1){
                buffer[buf_index++] = next;
                break;
            }
            else{
            if(next!=EOF){
                ungetc(next,fp);
            }
            break;
            }
        }

        buffer[buf_index] = '\0';
        if(strchr(buffer, 'f') != NULL || strchr(buffer, 'F') != NULL){
            printf("%s : Float constant\n", buffer);
        }
        else if(dot_count==1){
            printf("%s : Double constant\n", buffer);
        }
        else{
            printf("%s : Integer constant\n", buffer);
        }
          remember_token(buffer, 1);
        buf_index = 0;
        return;
    }


// CONDITION 2: IDENTIFIER COLLECTION
    else if(isalpha((unsigned char)ch) || ch == '_'){
        buf_index = 0;
         buffer[buf_index++] = ch;
         while(1){
            int next = fgetc(fp);
            if(next != EOF && isalnum(next) || next == '_'){
               buffer[buf_index++] = next;
            }
            else{
               if(next != EOF){
                    ungetc(next,fp);
               }
               break;
            }
        }
        buffer[buf_index] = '\0';
        check_keyword(buffer);
        buf_index = 0;
        return;
    }
    //condition to finish the prevoius word.
    if(buf_index>0){
        buffer[buf_index]='\0';
        check_keyword(buffer);
        buf_index=0;

    }

    if(ch == '\n'){
        check_missing_semicolon(current_line + 1);
        return;
    }
    //condition to skip space 
    if(isspace((unsigned char)ch)){
         return;
    }
    //condition to find single and multiple operator
    if(is_operator(ch)){
        char op[3];
        op[0]=ch;
        op[1]='\0';
        op[2]='\0';
        int next=fgetc(fp);
        if(next !=EOF && (next=='=' || next ==ch)){
            op[1]=next;
        }
        else if(next!=EOF){
            ungetc(next,fp);
        }
        printf("%s :operator\n",op);
         remember_token(op, 0);
         return;
    }
    else if(is_symbol(ch)){
            return;  
    }
    else{
       printf("%c : INVALID CHARACTER\n", ch);  
    }

    }
    

