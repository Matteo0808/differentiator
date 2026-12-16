#ifndef STR_PARSER_H
#define STR_PARSER_H

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include "DSL.h"

node_t *StringParsing(const char *str);

node_t *GetG5   (const char *str);
node_t *GetE    (const char *str, int *ptr);
node_t *GetT    (const char *str, int *ptr);
node_t *GetPow  (const char *str, int *ptr);
node_t *GetP    (const char *str, int *ptr);
node_t *GetUF   (const char *str, int *ptr);
node_t *GetN    (const char *str, int *ptr);
node_t *GetV    (const char *str, int *ptr);
void SyntaxError(const char *str, int ptr);
void PrintSpaces(int number);


node_t *StringParsing(const char *str){
    assert(str != NULL);

    return GetG5(str);
}

node_t *GetG5(const char *str){
    assert(str != NULL);

    int ptr = 0;
    node_t *node_val = GetE(str, &ptr);
    if(node_val == NULL){
        SyntaxError(str, ptr);
        return NULL;
    }
    if(str[ptr] != '$'){
        SyntaxError(str, ptr);
        return NULL;
    }
    ptr++;
    
    return node_val;
}

node_t *GetE(const char *str, int *ptr){
    assert(str != NULL);
    assert(ptr != NULL);
    assert(*ptr >= 0);

    node_t *node_val1 = GetT(str, ptr);
    if(node_val1 == NULL){
        return NULL;
    }
    while(str[*ptr] == '+' || str[*ptr] == '-'){
        int op = str[*ptr];
        (*ptr)++;
        node_t *node_val2 = GetT(str, ptr);
        if(node_val2 == NULL){
            TreeNodeDestructor(node_val1);
            return NULL;
        }
        node_t *node_op = NULL;
        if(op == '+'){
            node_op = _OP(ADD);                       
        }
        else{
            node_op = _OP(SUB);
        }
        TreeNodeLink(node_val1, node_op, LEFT);
        TreeNodeLink(node_val2, node_op, RIGHT);
        node_val1 = node_op;
    } 
    return node_val1;
}

node_t *GetT(const char *str, int *ptr){
    assert(str != NULL);
    assert(ptr != NULL);
    assert(*ptr >= 0);

    node_t *node_val1 = GetPow(str, ptr);
    if(node_val1 == NULL){
        return NULL;
    }
    while(str[*ptr] == '*' || str[*ptr] == '/'){
        int op = str[*ptr];
        (*ptr)++;
        node_t *node_val2 = GetPow(str, ptr);
        if(node_val2 == NULL){
            TreeNodeDestructor(node_val1);
            return NULL;
        }
        node_t *node_op = NULL;
        if(op == '*'){
            node_op = _OP(MUL); 
        }
        else{
            node_op = _OP(DIV);
        }
        TreeNodeLink(node_val1, node_op, LEFT);
        TreeNodeLink(node_val2, node_op, RIGHT);
        node_val1 = node_op;
    } 
    return node_val1;
}

node_t *GetPow(const char *str, int *ptr){
    assert(str != NULL);
    assert(ptr != NULL);
    assert(*ptr >= 0);

    node_t *node_val1 = GetP(str, ptr);
    if(node_val1 == NULL){
        return NULL;
    }
    if(str[*ptr] == '^'){
        (*ptr)++;
        node_t *node_val2 = GetPow(str, ptr);
        if(node_val2 == NULL){
            TreeNodeDestructor(node_val1);
            return NULL;
        }
        node_t *node_op = _OP(POW);
        TreeNodeLink(node_val1, node_op, LEFT);
        TreeNodeLink(node_val2, node_op, RIGHT);
        node_val1 = node_op;
    }
    return node_val1;
}

node_t *GetP(const char *str, int *ptr){
    assert(str != NULL);
    assert(ptr != NULL);
    assert(*ptr >= 0);

    if(str[*ptr] == '('){
        (*ptr)++;
        node_t *node_val = GetE(str, ptr);
        if(str[*ptr] != ')'){
            return NULL;
        }
        (*ptr)++;
        return node_val;
    }
    if(('A' <= str[*ptr] && str[*ptr] <= 'Z') || ('a' <= str[*ptr] && str[*ptr] <= 'z') || str[*ptr] == '_'){
        node_t *node_func = GetUF(str, ptr);
        if(node_func != NULL){
            return node_func;
        }
        else{
            return GetV(str, ptr);
        }
    }
    else if('0' <= str[*ptr] && str[*ptr] <= '9'){
        return GetN(str, ptr);
    }
    else{
        return NULL;
    }
}

node_t *GetUF(const char *str, int *ptr){
    assert(str != NULL);
    assert(ptr != NULL);
    assert(*ptr >= 0);

    int start_ptr = *ptr;
    char func_name[16] = {};
    int len = 0;

    while((('a' <= str[*ptr] && str[*ptr] <= 'z') || ('A' <= str[*ptr] && str[*ptr] <= 'Z')) && len < 15){
        func_name[len] = str[(*ptr)];
        len++;
        (*ptr)++;
    }
    func_name[len] = '\0';

    if(str[*ptr] != '('){
        *ptr = start_ptr;
        return NULL;
    }

    operations_t operation = OP_ERROR;
    if(strcmp(func_name, "sin") == 0){
        operation = SIN;
    }
    else if(strcmp(func_name, "cos") == 0){
        operation = COS;
    }
    else if(strcmp(func_name, "exp") == 0){
        operation = EXP;
    }
    else if(strcmp(func_name, "ln") == 0){
        operation = LN;
    }
    else{
        return NULL;
    }
    node_t *node_func = _OP(operation);
    node_t *node_expr = GetP(str, ptr);
    if(node_expr == NULL){
        return NULL;
    }
    TreeNodeLink(node_expr, node_func, LEFT);
    
    return node_func;
}

node_t *GetN(const char *str, int *ptr){
    assert(str != NULL);
    assert(ptr != NULL);
    assert(*ptr >= 0);

    int val = 0;
    while('0' <= str[*ptr] && str[*ptr] <= '9'){
        val = val * 10 + (str[*ptr] - '0');
        (*ptr)++;
    }
    return _NUM(val);
}

node_t *GetV(const char *str, int *ptr){
    assert(str != NULL);
    assert(ptr != NULL);
    assert(*ptr >= 0);

    char *var = NULL;
    int offset = 0;

    sscanf(str + *ptr, "%m[A-Za-z0-9_]%n", &var, &offset);

    *ptr += offset;

    return _VAR(var);
}

node_t *ErrorNode(){
    return TreeNewNode(TYPE_ERROR, (elem_t){.op_value = OP_ERROR}, NULL, NULL);
}

void SyntaxError(const char *str, int ptr){
    assert(str != NULL);
    assert(ptr != NULL);

    printf("SyntaxError:\n\n");
    printf("%s\n", str);
    PrintSpaces(ptr);
    printf("^\n");
    PrintSpaces(ptr);
    printf("|\n");    
}

void PrintSpaces(int number){
    assert(number >= 0);

    for(int i = 0; i < number; i++){
        printf(" ");
    }
}

#endif