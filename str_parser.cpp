#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include "DSL.h"

node_t *StringParsing(const char *str);

node_t *GetG5 (const char *str);
node_t *GetE  (const char *str, int *ptr);
node_t *GetT  (const char *str, int *ptr);
node_t *GetPow(const char *str, int *ptr);
node_t *GetP  (const char *str, int *ptr);
node_t *GetN  (const char *str, int *ptr);
node_t *GetV  (const char *str, int *ptr);
void SyntaxError();

node_t *StringParsing(const char *str){
    assert(str != NULL);

    return GetG5(str);
}

node_t *GetG5(const char *str){
    assert(str != NULL);

    int ptr = 0;
    node_t *node_val = GetE(str, &ptr);
    if(str[ptr] != '$'){
        printf("%c\n", str[ptr]);
        SyntaxError();
    }
    ptr++;
    
    return node_val;
}

node_t *GetE(const char *str, int *ptr){
    assert(str != NULL);
    assert(ptr != NULL);
    assert(*ptr >= 0);

    node_t *node_val1 = GetT(str, ptr);
    while(str[*ptr] == '+' || str[*ptr] == '-'){
        int op = str[*ptr];
        (*ptr)++;
        node_t *node_val2 = GetT(str, ptr);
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
    while(str[*ptr] == '*' || str[*ptr] == '/'){
        int op = str[*ptr];
        (*ptr)++;
        node_t *node_val2 = GetPow(str, ptr);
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
    if(str[*ptr] == '^'){
        (*ptr)++;
        node_t *node_val2 = GetP(str, ptr);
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
            SyntaxError();
        }
        (*ptr)++;
        return node_val;
    }
    if(('A' <= str[*ptr] && str[*ptr] <= 'Z') || ('a' <= str[*ptr] && str[*ptr] <= 'z') || str[*ptr] == '_'){
        return GetV(str, ptr);
    }
    else if('0' <= str[*ptr] && str[*ptr] <= '9'){
        return GetN(str, ptr);
    }
    else{
        SyntaxError();
        return NULL;
    }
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
    node_t *node_var = _VAR(var);

    return node_var;
}

void SyntaxError(){
    fprintf(stderr, "SyntaxError\n");
    abort();
}