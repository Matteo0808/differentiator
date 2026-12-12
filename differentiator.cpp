#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include "str_parser.cpp"

node_t *Differentiate(const node_t *node);

int main(){

    const char *expression = "6/3$";

    tree_t tree = {};
    tree.root = StringParsing(expression);

    TREE_DUMP(&tree);

    tree_t diff_tree = {};
    diff_tree.root = Differentiate(tree.root);

    TREE_DUMP(&diff_tree);

    return 0;
}

node_t *Differentiate(const node_t *node){
    assert(node != NULL);

    switch(node->type){
        case NUM:
            return _NUM(0);
        case VAR:
            return _NUM(1);
        case OP:
            switch(node->value.op_value){
                case ADD: return _ADD(_DL, _DR);
                case SUB: return _SUB(_DL, _DR);
                case MUL: return _ADD(_MUL(_DL, _CR), _MUL(_CL, _DR));
                case DIV: return _DIV(_SUB(_MUL(_DL, _CR), _MUL(_CL, _DR)), _MUL(_CR, _CR));
            }
        default:
            assert(0);
    }
}
