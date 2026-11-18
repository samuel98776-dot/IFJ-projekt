// Project: Implementation of a compiler for the imperative language IFJ26
//
// File: scanner.c
//
// Authors:
//	Samuel Cagalinec (xcagals00)

#include "scanner.h"
#include "error.h"
#include "dstring.h"
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>


typedef enum{
  INTERP_NONE,
  INTERP_PART_NEXT,
  INTERP_ID_NEXT,
  INTERP_EXPR,
  INTERP_END_NEXT,
}InterpState;

//promt
struct scanner{
    FILE *file; 
    size_t line;
    size_t column;
    size_t previous_column;

    size_t *indent_stack;
    size_t indent_size;
    size_t indent_capacity;
    size_t pending_dedents;
    bool at_line_start;
    bool pending_dot;

    InterpState interp_state;
    bool interp_multiline;

    size_t bracket_depth;
};

typedef struct {
    const char *word;
    TokenType type;
} keyword_t;
//prompt od ai
static const keyword_t KEYWORDS[] = {
    /* základné zadanie (špecifikácia 1.1) */
    {"def",       TOK_DEF},
    {"do",        TOK_DO},
    {"Double",    TOK_DOUBLE},
    {"else",      TOK_ELSE},
    {"if",        TOK_IF},
    {"import",    TOK_IMPORT},
    {"Int",       TOK_INT},
    {"return",    TOK_RETURN},
    {"String",    TOK_STRING},
    {"then",      TOK_THEN},
    {"Unit",      TOK_UNIT},
    {"val",       TOK_VAL},
    {"var",       TOK_VAR},
    {"while",     TOK_WHILE},
    /* rozšírenia (špecifikácia 1.1) */
    {"Boolean",   TOK_BOOLEAN},
    {"case",      TOK_CASE},
    {"class",     TOK_CLASS},
    {"extension", TOK_EXTENSION},
    {"for",       TOK_FOR},
    {"List",      TOK_LIST},
    {"match",     TOK_MATCH},
    {"type",      TOK_TYPE},
    /* booleovské literály (BOOLTHEN, 5.2) */
    {"true",      TOK_TRUE},
    {"false",     TOK_FALSE},
};

scanner_t *scanner_create(FILE *input){
    scanner_t *s = malloc(sizeof(struct scanner));
    if(s==NULL) return NULL;
    s->file = input;
    s->line = 1;
    s->column = 1;
    s->previous_column = 1;

    s->indent_stack = malloc(8*sizeof(size_t));
    if(s->indent_stack == NULL){
        free(s);
        return NULL;
    }
    s->indent_stack[0] = 0;
    s->indent_size = 1;
    s->indent_capacity = 8;
    s->pending_dedents = 0;
    s->at_line_start = true;
    s->bracket_depth = 0;
    s->pending_dot = false;

    s->interp_state = INTERP_NONE;
    s->interp_multiline = false;
    return s;
}

void scanner_destroy(scanner_t *s){
    if(s == NULL) return;
    free(s->indent_stack);
    free(s);
}

void token_free(token_t *t){
    if(t == NULL) return;
    if(t->type == TOK_IDENTIFIER || t->type == TOK_STRING_LIT || t->type == TOK_INTERP_PART){
    free(t->value.string);
    t->value.string = NULL;
    }
}

static int read_char(scanner_t *s){
    int sign = fgetc(s->file);
    if(sign == EOF) return EOF;
    s->previous_column = s->column;
    if(sign == '\n'){
        s->line ++;
        s->column = 1;
    }
    else s->column++;
    return sign;
}

static void return_char(int sign, scanner_t *s){
    if(sign == EOF) return;
    ungetc(sign, s->file);
    if(sign == '\n'){
        s->line --;
        s->column = s->previous_column;
    }
    else s->column --;
}

static int read_digits(scanner_t *s, dstring_t *ds, int c, size_t line){
    while(isdigit(c) || c == '_'){
            if(c == '_'){
                c = read_char(s);
                if(!isdigit(c)){
                    dstring_free(ds);
                    error_exit(ERR_LEXICAL, line, "podtrzitko musi byt medzi dvoma cislicami");
                }
            }
            if(!dstring_append(ds,c))
                error_exit(ERR_INTERNAL, LINE_UNKNOWN, "nedostatok pamate");
            c = read_char(s);
        }
        return(c);
}

static bool skip_block_comment(scanner_t *s, size_t line){
    size_t depth = 1;
    bool had_newline = false;

    while(depth>0){
        int c = read_char(s);
        if(c==EOF){
            error_exit(ERR_LEXICAL, line, "neukonceny komentar");
        }
        else if(c=='\n'){
            had_newline =true;
        }
        else if(c == '/'){
            int n = read_char(s);
            if(n=='*') depth++;
            else return_char(n,s);
        }
        else if(c == '*'){
            int n = read_char(s);
            if(n=='/') depth--;
            else return_char(n,s);
        }
    }
    return had_newline;
}

static void read_escape(scanner_t *s, dstring_t *ds, size_t line){
    int c = read_char(s);
    switch(c){
        case '\\': dstring_append(ds,'\\'); break;
        case '"': dstring_append(ds,'"'); break;
        case 'r':  dstring_append(ds, '\r'); break;
        case 't':  dstring_append(ds, '\t'); break;
        case 'n': dstring_append(ds,'\n'); break;
        default:
            dstring_free(ds);
            error_exit(ERR_LEXICAL,line, "neznama escape sekvencia");
        }
}

static token_t read_interp_part(scanner_t *s){
    token_t tok = {0};
    dstring_t ds;
    tok.type = TOK_INTERP_PART;
    tok.line = s->line; tok.column = s->column;

    if(!dstring_init(&ds))
                error_exit(ERR_INTERNAL, LINE_UNKNOWN, "nedostatok pamate");
    
    while(1){
        int c = read_char(s);
        if(c == EOF){                                  
            dstring_free(&ds);
            error_exit(ERR_LEXICAL, tok.line, "neukonceny retazec");
        }
        else if(c == '\n' && !s->interp_multiline){    
            dstring_free(&ds);
            error_exit(ERR_LEXICAL, tok.line, "neukonceny retazec");
        }
        else if(c == '"'){                             
            if(!s->interp_multiline){
                s->interp_state = INTERP_END_NEXT;
                tok.value.string = dstring_take(&ds);
                return tok;
            }
            else{
                int n = read_char(s);
                if(n == '"'){
                    int m = read_char(s);
                    if(m == '"'){
                        s->interp_state = INTERP_END_NEXT;
                        tok.value.string = dstring_take(&ds);
                        return tok;
                    }
                    dstring_append(&ds,c);
                    dstring_append(&ds,n);
                    return_char(m,s);
                }
                else{
                    dstring_append(&ds,c);
                    return_char(n,s);

                }
            }    
        }
        else if(c == '$'){   
            int n = read_char(s);
            if(n == '$')
                dstring_append(&ds,n);
            else if(n == '{'){
                s->interp_state = INTERP_EXPR;
                tok.value.string = dstring_take(&ds);
                return tok;

            }
            else if(isalpha(n) || n == '_'){
                return_char(n,s);
                s->interp_state = INTERP_ID_NEXT;
                tok.value.string = dstring_take(&ds);
                return tok;
            }
            else{
                dstring_free(&ds);
                error_exit(ERR_LEXICAL, tok.line, "za $ musi nasledovat identifikator, { alebo $");

            }
        }
        else if(c == '\\' && !s->interp_multiline){    
            read_escape(s, &ds, tok.line);
        }
        else{                                          
            dstring_append(&ds, c);
        }
    }
}

token_t get_next_token(scanner_t *s){
    token_t tok = {0};
    dstring_t ds;
    int c;
    size_t space_counter = 0;
    size_t top = 0;
    bool saw_tab = false;
    bool is_double = false;
    
    switch(s->interp_state){
        case INTERP_PART_NEXT:
            return read_interp_part(s);

        case INTERP_ID_NEXT:{
            tok.line = s->line;
            tok.column = s->column;
            if(!dstring_init(&ds))
                error_exit(ERR_INTERNAL, LINE_UNKNOWN, "nedostatok pamate");
            c = read_char(s);

            do{
                if (!dstring_append(&ds, c))
                    error_exit(ERR_INTERNAL, LINE_UNKNOWN, "nedostatok pamate");
                c = read_char(s);
            }while(c == '_' || isalnum(c));
            return_char(c, s);

            s->interp_state = INTERP_PART_NEXT;
            tok.type = TOK_IDENTIFIER;
            tok.value.string = dstring_take(&ds);
            return tok;
        }

        case INTERP_END_NEXT:{
            s->interp_state = INTERP_NONE;
            tok.line = s->line; 
            tok.column = s->column;
            tok.type = TOK_INTERP_END;
            return tok;
        }
        default:
            break;
    }

    if(s->pending_dedents>0){
        s->pending_dedents--;
        tok.type = TOK_DEDENT;
        tok.line = s->line;
        return tok;
    }

    if(s->pending_dot){
        s->pending_dot = false;
        tok.type = TOK_DOT;
        tok.line = s->line;
        return tok;
    }


    if(s->at_line_start){
        c = read_char(s);
        while(c == ' ' || c == '\t' || c == '\n' || c == '/'){
            if(c == ' ') 
                space_counter++;
            else if(c == '\n'){
                space_counter = 0;
                saw_tab = false;
            }
            else if(c == '/'){
                int n = read_char(s);   
                if(n=='/'){
                    while(c!='\n' && c!=EOF)
                        c = read_char(s);
                    if(c=='\n'){
                        space_counter = 0;
                        saw_tab = false;
                    }
                }
                else if(n=='*'){
                    if(skip_block_comment(s, s->line)){
                        c = read_char(s);
                        while(c==' ' || c=='\t')
                            c = read_char(s);
                        if(c!='\n' && c!=EOF && c!='/')
                            error_exit(ERR_SYNTAX, s->line, "za viacriadkovym komentarom nesmu byt dalsie tokeny");
                        return_char(c,s);
                        space_counter = 0;
                        saw_tab = false;
                    }
                    else{
                        c = read_char(s);
                        while(c == ' ' || c=='\t')
                            c = read_char(s);
                        return_char(c, s);
                    }
                }
                else 
                    error_exit(ERR_SYNTAX, s->line, "riadok nesmie zacinat operatorom");
            }
            else saw_tab = true;
            c = read_char(s);
        }
        return_char(c,s);

        if(saw_tab == true && c !=EOF)
            error_exit(ERR_LEXICAL, s->line, "tabulator v odsadeni");


        if(c!=EOF){
            s->at_line_start = false;
            top = s->indent_stack[s->indent_size - 1];
            if(space_counter > top){
                if(s->indent_size == s->indent_capacity){
                    size_t *helper_stack = realloc(s->indent_stack, (s->indent_capacity * 2)*sizeof(size_t));
                    if(helper_stack == NULL)
                        error_exit(ERR_INTERNAL, LINE_UNKNOWN, "chyba prekladaca");

                    s->indent_stack = helper_stack;
                    s->indent_capacity =  s->indent_capacity * 2;
                }
                s->indent_stack[s->indent_size] = space_counter;
                s->indent_size++;
                tok.type = TOK_INDENT;
                tok.line = s->line;
                return tok;
            }

            else if(space_counter < top){
                while(s->indent_stack[s->indent_size-1] > space_counter){
                    s->indent_size--;
                    s->pending_dedents++;
                }
                if(s->indent_stack[s->indent_size-1] != space_counter){
                    error_exit(ERR_SYNTAX, s->line,"nespravna uroven odsadenia");
                }
                s->pending_dedents--;
                tok.type = TOK_DEDENT;
                tok.line = s->line;
                return tok;
            }
        }

        else{
            if(s->indent_size > 1){
                s->pending_dedents = s->indent_size -1;
                s->indent_size = 1;
                s->pending_dedents--;
                tok.type = TOK_DEDENT;
                tok.line = s->line;
                return tok;
            }
        }
    }
    do {
        tok.line = s->line;
        tok.column = s->column;
        c = read_char(s);
    }while (c == ' ' || c == '\t');

    /* identifikátor, _ alebo kľúčové slovo */
    if (isalpha(c) || c == '_') {
        if(c == 's'){
            int n = read_char(s);
            if(n == '"'){
                if(s->interp_state != INTERP_NONE)
                    error_exit(ERR_LEXICAL, tok.line,"vnorena interpolacia nie je podporovana");

                int m = read_char(s);
                if(m!='"'){
                    return_char(m,s);
                    s->interp_multiline = false;
                }
                else{
                    int o = read_char(s);
                    if(o=='"')
                        s->interp_multiline = true;
                    else{
                        return_char(o,s);
                        if (!dstring_init(&ds))
                            error_exit(ERR_INTERNAL, LINE_UNKNOWN, "nedostatok pamate");

                        tok.type = TOK_STRING_LIT;
                        tok.value.string = dstring_take(&ds);
                        return tok;
                    }
                }
                s->interp_state = INTERP_PART_NEXT;
                tok.type = TOK_INTERP_START;
                return tok;
            }
            else    
                return_char(n,s);
        }
        if (!dstring_init(&ds))
            error_exit(ERR_INTERNAL, LINE_UNKNOWN, "nedostatok pamate");

        do{
            if (!dstring_append(&ds, c))
                error_exit(ERR_INTERNAL, LINE_UNKNOWN, "nedostatok pamate");
            c = read_char(s);
        }while(c == '_' || isalnum(c));
        return_char(c, s);

        if(ds.length == 1 && ds.data[0] == '_'){
            dstring_free(&ds);
            tok.type = TOK_UNDERSCORE;
            return tok;
        }

        for (size_t i = 0; i < sizeof(KEYWORDS) / sizeof(KEYWORDS[0]); i++) {
            if (strcmp(ds.data, KEYWORDS[i].word) == 0) {
                dstring_free(&ds);
                tok.type = KEYWORDS[i].type;
                return tok;
            }
        }

        tok.type = TOK_IDENTIFIER;
        tok.value.string = dstring_take(&ds);
        return tok;
    }

    bool leading_dot = false;
    if(c == '.'){
        int n = read_char(s);
        return_char(n,s);
        if(isdigit(n))
            leading_dot = true;
    }

    if (isdigit(c) || leading_dot){
        is_double = false;
        if(!dstring_init(&ds))
            error_exit(ERR_INTERNAL, LINE_UNKNOWN, "nedostatok pamate");

        if(c=='0'){
            int n = read_char(s);

            if(isdigit(n) || n == '_'){
                dstring_free(&ds);
                error_exit(ERR_LEXICAL, tok.line, "nenulove cislo nemoze zacinat nulou");
            }
            return_char(n,s);
        }

        c = read_digits(s, &ds, c, tok.line);

        if(c=='.'){
            int n = read_char(s);
            if(isdigit(n)){
                is_double = true;
                dstring_append(&ds,c);
                c = n;
                c = read_digits(s,&ds,c,tok.line);
            }
            else{
                return_char(n,s);
                s->pending_dot = true;
                tok.type = TOK_WHOLE_NUM;
                tok.value.whole_num = (int32_t)strtol(ds.data, NULL, 10);
                dstring_free(&ds);
                return tok;
            }
        }

        if(c=='e' || c=='E'){
            is_double = true;
            dstring_append(&ds,c);
            c = read_char(s);
            if(c=='+' || c=='-'){
                dstring_append(&ds,c);
                c = read_char(s);
            }
            if(!isdigit(c)){
                dstring_free(&ds);
                error_exit(ERR_LEXICAL, tok.line, "exponent bez cislic");
            }
            else c = read_digits(s, &ds, c, tok.line);
        }

        if(c=='d' || c=='D'){
            is_double = true;
            c = read_char(s);
        }

        return_char(c,s);

        if(is_double){
            tok.type = TOK_DECIMAL_NUM;
            tok.value.decimal_num = strtod(ds.data, NULL);
            dstring_free(&ds);
            return tok;
        }

        tok.type = TOK_WHOLE_NUM;
        tok.value.whole_num = (int32_t)strtol(ds.data, NULL, 10);
        dstring_free(&ds);
        return tok;

    }

    //generovalo ai doplnit prompt
    switch (c) {
        case EOF:{  
            if(s->interp_state == INTERP_EXPR)
                error_exit(ERR_LEXICAL, tok.line, "neukonceny retazec");

            if(!s->at_line_start){
                s->at_line_start = true;
                tok.type = TOK_EOL;
                return tok;
            }
            tok.type = TOK_EOF;        
            return tok;
        }

        case '\n':{
            if(s->interp_state == INTERP_EXPR)
                error_exit(ERR_LEXICAL, tok.line, "neukonceny retazec");

            if(s->bracket_depth > 0){
                c = read_char(s);
                while(c == ' ' || c == '\t' || c == '\n' || c == '/'){
                    if(c == ' ') 
                        space_counter++;
                    else if(c == '\n'){
                        space_counter = 0;
                        saw_tab = false;
                    }
                    else if(c == '/'){
                        int n = read_char(s);
                        if(n == '*'){
                            if(skip_block_comment(s, s->line)){
                                c = read_char(s);
                                while(c == ' ' || c=='\t')
                                    c = read_char(s);
                                if(c!='\n' && c!=EOF && c!='/')
                                    error_exit(ERR_SYNTAX, s->line, "za viacriadkovym komentarom nesmu byt dalsie tokeny");
                                return_char(c, s);
                                space_counter = 0;
                                saw_tab = false;
                            }
                            else{
                                c = read_char(s);
                                while(c == ' ' || c=='\t')
                                    c = read_char(s);
                                return_char(c, s);
                            }
                        }

                        else if(n != '/'){
                            return_char(n, s);
                            break;
                        }
                        
                        else{
                            while(c!='\n' && c!=EOF)
                                c = read_char(s);
                            if(c=='\n'){
                                space_counter = 0;
                                saw_tab = false;
                            }
                        }
                    }
                    else saw_tab = true;
                    c = read_char(s);
                }
                if(c != '/')
                    return_char(c,s);
            
            if(saw_tab == true && c != EOF)
                error_exit(ERR_LEXICAL, s->line, "tabulator v odsadeni");

            if(space_counter <= s->indent_stack[s->indent_size - 1])
                error_exit(ERR_SYNTAX, s->line, "pokracovaci riadok musi byt odsadeny viac");

            if(c == '/'){
                tok.type = TOK_DIVIDE;
                return tok;
            }
            return get_next_token(s);
            }
            tok.type = TOK_EOL;        
            s->at_line_start = true; 
            return tok;
        }

        case '(':  tok.type = TOK_L_PTHESIS;  s->bracket_depth++; return tok;
        case ')':  tok.type = TOK_R_PTHESIS;  if (s->bracket_depth > 0) s->bracket_depth--; return tok;
        case '[':  tok.type = TOK_LBRACKET;   s->bracket_depth++; return tok;
        case ']':  tok.type = TOK_RBRACKET;   if (s->bracket_depth > 0) s->bracket_depth--; return tok;
        case ',':  tok.type = TOK_COMMA;      return tok;
        case ';':  tok.type = TOK_SEMICOLON;  return tok;
        case ':':  tok.type = TOK_COLON;      return tok;
        case '*':  tok.type = TOK_MULTIPLY;   return tok;
        case '.':  tok.type = TOK_DOT;        return tok;

        case '/':{
            int n = read_char(s);
            if(n == '/'){
                while(c!='\n' && c!=EOF){
                    c = read_char(s);
                }
                return_char(c, s);
                return get_next_token(s);
            }

            else if(n=='*'){
                 bool had_newline = skip_block_comment(s,tok.line);
                 if(!had_newline){
                    return get_next_token(s);
                 }
                 else{
                    c = read_char(s);
                    while(c==' ' || c=='\t')
                        c = read_char(s);
                    if(c=='\n' || c==EOF || c=='/'){
                            return_char(c,s);
                            return get_next_token(s); 
                    }
                    else
                        error_exit(ERR_SYNTAX, s->line, "za viacriadkovym komentarom nesmu byt dalsie tokeny");
                 }
            }

            else{
                return_char(n,s);
                tok.type = TOK_DIVIDE;
                return tok;
            }
        }

        case '"':{
            if (!dstring_init(&ds))
                error_exit(ERR_INTERNAL, LINE_UNKNOWN, "nedostatok pamate");

            c = read_char(s);
            if(c=='"'){
                int n = read_char(s);
                if(n=='"'){ 
                    while(1){
                        c = read_char(s);
                        if(c==EOF){
                            dstring_free(&ds);
                            error_exit(ERR_LEXICAL, tok.line,"neukonceny retazec");
                        }
                        else if(c=='"'){
                            n = read_char(s);
                            if(n=='"'){
                                int m = read_char(s);
                                if(m=='"')
                                    break;
                                dstring_append(&ds,c);
                                dstring_append(&ds,n);
                                return_char(m,s);
                            }
                            else{
                                dstring_append(&ds,c);
                                return_char(n,s);
                            }
                        }
                        else
                            dstring_append(&ds,c);
                    }
                    tok.type = TOK_STRING_LIT;
                    tok.value.string = dstring_take(&ds);
                    return tok;
                }
                else{
                    return_char(n,s);
                    tok.type = TOK_STRING_LIT;
                    tok.value.string = dstring_take(&ds);
                    return tok;   
                }
            }
            else
                return_char(c,s);
            

            while(1){
                c = read_char(s);
                if(c=='"') break;
                if(c=='\n' || c==EOF){
                    dstring_free(&ds);
                    error_exit(ERR_LEXICAL, tok.line, "neukonceny retazec");
                }
                if(c == '\\'){
                    read_escape(s,&ds,tok.line);
                }
                else
                    dstring_append(&ds,c);
            }
            tok.type = TOK_STRING_LIT;
            tok.value.string = dstring_take(&ds);
            return tok;
        }

        case '<':{
            int n = read_char(s);
            if(n == '=') tok.type = TOK_LESSQ;
            else if (n == '-') tok.type = TOK_LARROW;
            else{ return_char(n,s); tok.type = TOK_LESS;}
            return tok;
        }
        
        case '>':{
            int n = read_char(s);
            if(n == '=') tok.type = TOK_MOREQ;
            else{ return_char(n,s); tok.type = TOK_MORE;}
            return tok;
        }

        case '=':{
            int n = read_char(s);
            if(n == '=') tok.type = TOK_EQUAL;
            else if(n == '>') tok.type = TOK_RARROW;
            else{ return_char(n,s); tok.type = TOK_ASSIGN;}
            return tok;
        }

        case '!': {
            int n = read_char(s);
            if (n == '=') tok.type = TOK_UNEQUAL;
            else { return_char(n, s); tok.type = TOK_EMARK; }
            return tok;
        }

        case '+': {
            int n = read_char(s);
            if (n == '+') tok.type = TOK_CONCAT;
            else { return_char(n, s); tok.type = TOK_PLUS; }
            return tok;
        }

        case '|': {
            int n = read_char(s);
            if (n == '|') tok.type = TOK_OR;
            else { return_char(n, s); tok.type = TOK_PIPE; }
            return tok;
        }

        case '&': {
            int n = read_char(s);
            if (n == '&') { tok.type = TOK_AND; return tok; }
            error_exit(ERR_LEXICAL, tok.line, "samotny znak '&' nie je operator");
        }

        case '-': {
            tok.type = TOK_MINUS;
            return tok;
        }

        case '@': {
            if (!dstring_init(&ds))
                error_exit(ERR_INTERNAL, LINE_UNKNOWN, "nedostatok pamate");

            c = read_char(s);
            while(c == '_' || isalnum(c)){
                if (!dstring_append(&ds, c))
                    error_exit(ERR_INTERNAL, LINE_UNKNOWN, "nedostatok pamate");
                c = read_char(s);
            }
            return_char(c, s);

            if(strcmp(ds.data,"main")!=0) 
                error_exit(ERR_LEXICAL, tok.line, "za '@' musi nasledovat main");

            dstring_free(&ds);
            tok.type = TOK_MAIN_ANNOTATION;
            return tok;
        }
    
        case '}':{
            if(s->interp_state == INTERP_EXPR){
                s->interp_state = INTERP_PART_NEXT;
                return get_next_token(s);
            }
            break;
        }
    default: break;
    }
    error_exit(ERR_LEXICAL, tok.line, "neznamy znak '%c'", c);
}