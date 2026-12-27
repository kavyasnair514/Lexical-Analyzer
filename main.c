#include <stdio.h>
#include "lexer.h"
#include <string.h>
int main(int argc,char *argv[]){
    FILE *fp=fopen(argv[1],"r");
    if(fp==NULL){
        printf("File opening failed\n");
        return 0;
    }
    int ch;
    while((ch=fgetc(fp))!=EOF){
        lexer_state_handler(ch,fp);
        if(ch == '\n'){
            current_line++;
        }
        
    }
    if(buf_index > 0 && state == normal){
        buffer[buf_index] = '\0';
        check_keyword(buffer);
        buf_index = 0;
   }
   check_eof_errors();
   fclose(fp);
    return 0;

}