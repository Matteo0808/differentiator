#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <math.h>
#include "str_parser.cpp"

node_t *Differentiate(const node_t *node);

void ConstFolding(tree_t *tree, node_t *node);
void Simplify(tree_t *tree, node_t *node);
void SimplifyADD(tree_t *tree, node_t *node);
void SimplifySUB(tree_t *tree, node_t *node);
void SimplifyMUL(tree_t *tree, node_t *node);
void SimplifyDIV(tree_t *tree, node_t *node);
double Calculate(node_t *node);

int main(){

    const char *expression = "(0*(x+(3-3)))*(2*x+2-3*7+x)+(6-8/4)$";

    tree_t tree = {};
    tree.root = StringParsing(expression);

    TREE_DUMP(&tree);

    ConstFolding(&tree, tree.root);
    Simplify(&tree, tree.root);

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
                case POW:
                    bool base_is_var = TreeFindVar(node->left);
                    bool power_is_var = TreeFindVar(node->right);
                    if(base_is_var == false){
                        if(power_is_var == false){
                            printf("case 2^2\n");
                            return _NUM(0);
                        }
                        else{
                            printf("case 2^x\n");
                            return _MUL(_MUL(_POW(_CL, _CR), _LN(_CL)), _DR);
                        }
                    }
                    else{
                        if(power_is_var == false){
                            printf("case x^2\n");
                            return _MUL(_MUL(_CR, _POW(_CL, _SUB(_CR, _NUM(1)))), _DL);
                        }
                        else{
                            printf("case x^x\n");
                            return _MUL(_POW(_E(), _MUL(_LN(_CL), _CR)), _ADD(_MUL(_DL, _LN(_CR)), _MUL(_CR, _DIV(_DL, _CR))));
                        }
                    }
            }
        default:
            assert(0);
    }
}

double Calculate(node_t *node){
    assert(node != NULL);

    switch(node->type){
        case NUM:
            return (double)node->value.int_value;
        case OP:
            switch(node->value.op_value){
                case ADD: return Calculate(node->left) + Calculate(node->right);
                case SUB: return Calculate(node->left) - Calculate(node->right);
                case MUL: return Calculate(node->left) * Calculate(node->right);
                case DIV: return Calculate(node->left) / Calculate(node->right);
                case POW: return pow(Calculate(node->left), Calculate(node->right));
                case LOG: return log(Calculate(node->left)) / log(Calculate(node->right));
                default:  assert(0);
            }
        default:
            assert(0);        
    }
}

void ConstFolding(tree_t *tree, node_t *node){
    assert(tree != NULL);
    assert(node != NULL);

    if(node->type == NUM){
        return;
    }

    if(TreeFindVar(node) == false){
        node_t *new_node = _NUM((int)Calculate(node));
        if(node->parent == NULL){
            tree->root = new_node;
            new_node->parent = NULL;
        }
        else{
            side_t side = GetSide(node);
            TreeNodeLink(new_node, node->parent, side);
        }

        TreeNodeDestructor(node);
    }
    else{
        if(node->left != NULL){
            ConstFolding(tree, node->left);
        }
        if(node->right != NULL){
            ConstFolding(tree, node->right);
        }
    }
}

void Simplify(tree_t *tree, node_t *node){
    assert(tree != NULL);
    assert(node != NULL);

    if(node->type == NUM || node->type == VAR){
        return;
    }

    if(node->left != NULL){
        Simplify(tree, node->left);
    }
    if(node->right != NULL){
        Simplify(tree, node->right);
    }

    if(node->type == OP){
        switch(node->value.op_value){
            case ADD:
                SimplifyADD(tree, node);
                break;
            case SUB:
                SimplifySUB(tree, node);
                break;
            case MUL:
                SimplifyMUL(tree, node);
                break;
            case DIV:
                SimplifyDIV(tree, node);
                break;
        }
    }
}

void SimplifyADD(tree_t *tree, node_t *node){
    assert(tree != NULL);
    assert(node != NULL);

    if(node->left->type == NUM && node->left->value.int_value == 0){
        TreeReplaceNodeWithChild(tree, node, node->right);
        return;
    } 
    else if(node->right->type == NUM && node->right->value.int_value == 0){
        TreeReplaceNodeWithChild(tree, node, node->left);
        return;
    }
}

void SimplifySUB(tree_t *tree, node_t *node){
    assert(tree != NULL);
    assert(node != NULL);

    if(node->right->type == NUM && node->right->value.int_value == 0){
        TreeReplaceNodeWithChild(tree, node, node->left);
    }
}

void SimplifyMUL(tree_t *tree, node_t *node){
    assert(tree != NULL);
    assert(node != NULL);

    if(node->left->type == NUM && node->left->value.int_value == 1){
        TreeReplaceNodeWithChild(tree, node, node->right);
        return;
    } 
    else if(node->right->type == NUM && node->right->value.int_value == 1){
        TreeReplaceNodeWithChild(tree, node, node->left);
        return;
    }
    else if((node->left->type == NUM && node->left->value.int_value == 0) ||
            (node->right->type == NUM && node->right->value.int_value == 0)){
        node_t *new_node = _NUM(0);
        node_t *parent_node = node->parent;
        if(parent_node == NULL){
            tree->root = new_node;
            new_node->parent = NULL;
        }
        else{
            side_t side = GetSide(node);
            TreeNodeLink(new_node, parent_node, side);
        }
        TreeNodeDestructor(node);
        return;
    }
}

void SimplifyDIV(tree_t *tree, node_t *node){
    assert(tree != NULL);
    assert(node != NULL);

    if(node->right->type == NUM && node->right->value.int_value == 1){
        TreeReplaceNodeWithChild(tree, node, node->left);
    }

    if(node->left->type == NUM && node->left->value.int_value == 0){
        node_t *new_node = _NUM(0);
        node_t *parent_node = node->parent;
        if(parent_node == NULL){
            tree->root = new_node;
            new_node->parent = NULL;
        }
        else{
            side_t side = GetSide(node);
            TreeNodeLink(new_node, parent_node, side);
        }
        TreeNodeDestructor(node);
        return;
    }
}