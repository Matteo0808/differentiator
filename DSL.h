#ifndef DSL_H
#define DSL_H





#include "tree.cpp"

node_t EXP = (node_t){.type = NUM, .value = {.int_value = 3}}; //2.718281828459045


#define _NUM(val) TreeNewNode(NUM, (elem_t){.int_value = val}, NULL, NULL)
#define _VAR(var) TreeNewNode(VAR, (elem_t){.str_value = var}, NULL, NULL)
#define _OP(op)   TreeNewNode(OP , (elem_t){.op_value = op}  , NULL, NULL)

#define _ADD(node1, node2) TreeNewNode(OP, (elem_t){.op_value = ADD}, node1, node2)
#define _SUB(node1, node2) TreeNewNode(OP, (elem_t){.op_value = SUB}, node1, node2)
#define _MUL(node1, node2) TreeNewNode(OP, (elem_t){.op_value = MUL}, node1, node2)
#define _DIV(node1, node2) TreeNewNode(OP, (elem_t){.op_value = DIV}, node1, node2)
#define _POW(node1, node2) TreeNewNode(OP, (elem_t){.op_value = POW}, node1, node2)
#define _LOG(node1, node2) TreeNewNode(OP, (elem_t){.op_value = LOG}, node1, node2)
#define _LN(node) _LOG(&EXP, node)
 
#define _DL Differentiate(node->left)
#define _CL TreeDeepCopy(node->left)

#define _DR Differentiate(node->right)
#define _CR TreeDeepCopy(node->right)

#endif