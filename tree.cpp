#ifndef TREE_H
#define TREE_H

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "strhandler.cpp"

#define place __FILE__, __FUNCTION__, __LINE__ 
#define TREE_DUMP(tree) TreeDump(tree, place)

static size_t global_node_counter = 0;

const char *const ERROR_COL = "#ff0000";

const char *const OP_COL =  "#ffd000";
const char *const VAR_COL = "#ff00bb";
const char *const NUM_COL = "#00ff4c";

const char *const BG_COL = "#c0f3ff";
const char *const SEP_LINE = "____________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________________\n\n\n";

enum type_of_node{
    TYPE_ERROR = -1,
    NUM = 0,
    VAR = 1,
    OP = 2
};

enum operations_t{
    OP_ERROR = -1,
    ADD = 0,
    SUB,
    MUL,
    DIV,
    POW,
    SIN,
    COS,
    EXP,
    LN,
};

enum side_t{
    ROOT = -1,
    LEFT = 0,
    RIGHT = 1
};

union elem_t{
    int int_value;
    const char *str_value;
    operations_t op_value;
};

struct node_t{
    type_of_node type;
    elem_t value;
    node_t *left;
    node_t *right;
    node_t *parent;
};

struct tree_t{
    node_t *root;
};

enum tree_error_list{
    TREE_ERROR_NO_ERROR = 0,
    TREE_ERROR_F_TREE_NODE_CREATE = 1,
    TREE_ERROR_F_TREE_NODE_LINK = 2,
    TREE_ERROR_LINK_RIGHT_IS_TAKEN = 3,
    TREE_ERROR_LINK_LEFT_IS_TAKEN = 4,
    TREE_ERROR_INVALID_SIDE = 5,
    TREE_ERROR_OPEN_FILE = 6,
    TREE_ERROR_INVALID_ENTRY_IN_FILE = 7
};

node_t *TreeNewNode(type_of_node type, elem_t value, node_t *left, node_t *right);

node_t *TreeNodeCreate(type_of_node type, elem_t value);
tree_error_list TreeNodeLink(node_t *node, node_t *parent_node, side_t side);
void TreeDestructor(tree_t *tree);
void TreeNodeDestructor(node_t *node);

void TreeDump(const tree_t *tree, const char *call_file, const char *call_func, size_t call_line);
void GetTreePng(const tree_t *tree, char *png_tree_filename);
void CreateNodeDot(const node_t *node, FILE *dump_file);
void GetTreeHtml(const tree_t *tree, const char *png_tree_filename, const char *call_file, const char *call_func, size_t call_line);
void TreeHtmlCreateHeader(FILE *dump_file);

const char *GetSymOp(operations_t op);
node_t *TreeDeepCopy(node_t *node);
bool TreeFindVar(const node_t *node);
void TreeReplaceNodeWithChild(tree_t *tree, node_t *node, node_t *node_child);
void TreeReplaceNodeWithNum(tree_t *tree, node_t *node, int num);
bool TreeNodeComparison(node_t *node1, node_t *node2);

node_t *TreeNewNode(type_of_node type, elem_t value, node_t *left, node_t *right){

    node_t *node = NULL;
    switch(type){
        case NUM:
            node = TreeNodeCreate(NUM, value);
            break;
        case VAR:
            node = TreeNodeCreate(VAR, value);
            break;
        case OP:
            node = TreeNodeCreate(OP, value);
            break;
        default:
            assert(0);
    }

    node->left = left;
    if(left != NULL){
        node->left->parent = node;
    }    

    node->right = right;
    if(right != NULL){
        node->right->parent = node;
    }    

    return node;
}

node_t *TreeNodeCreate(type_of_node type, elem_t value){

    node_t *node = (node_t *)calloc(1, sizeof(node_t));
    if(node == NULL){
        fprintf(stderr, "Error in memory allocation for node\n");
        return NULL;
    }
    node->type = type;

    switch(type){
        case NUM:
            node->value.int_value = value.int_value;
            break;
        case VAR:
            node->value.str_value = value.str_value;
            break;
        case OP:
            node->value.op_value = value.op_value;
            break;
        default:
            assert(0);
    }

    node->left = NULL;
    node->right = NULL;
    node->parent = NULL;

    return node;
}

tree_error_list TreeNodeLink(node_t *node, node_t *parent_node, side_t side){
    assert(node != NULL);
    assert(parent_node != NULL);

    node->parent = parent_node;

    switch(side){
        case LEFT:
            parent_node->left = node;
            break;
        case RIGHT:
            parent_node->right = node;
            break;
        default:
            fprintf(stderr, "Invalid side\n");
            return TREE_ERROR_INVALID_SIDE;
    }
    return TREE_ERROR_NO_ERROR;
}

tree_error_list TreeNodeLinkBreak(node_t *node, side_t side){
    assert(node != NULL);
    if(side == LEFT){
        node->left->parent = NULL;
        node->left = NULL;
        return TREE_ERROR_NO_ERROR;
    }
    else if(side == RIGHT){
        node->right->parent = NULL;
        node->right = NULL;
        return TREE_ERROR_NO_ERROR;
    }
    else{
        return TREE_ERROR_INVALID_SIDE;
    }

}

side_t GetSide(node_t *node){
    assert(node != NULL);

    if(node->parent->left == node){
        return LEFT;
    }
    if(node->parent->right == node){
        return RIGHT;
    }
    else{
        return ROOT;
    }
}

void TreeDestructor(tree_t *tree){
    assert(tree != NULL);

    TreeNodeDestructor(tree->root);
    tree->root = NULL;
}

void TreeNodeDestructor(node_t *node){
    assert(node != NULL);

    if(node->left != NULL){
        TreeNodeDestructor(node->left);
    }
    if(node->right != NULL){
        TreeNodeDestructor(node->right);
    }
    switch(node->type){
        case NUM:
            node->value.int_value = 0;
            break;
        case VAR:
            node->value.str_value = 0;
            break;
        case OP:
            node->value.op_value = OP_ERROR;
            break;
        default:
            assert(0);
    }
    node->left = NULL;
    node->right = NULL;
    node->parent = NULL;
    free(node);
}

node_t *TreeDeepCopy(node_t *node){
    assert(node != NULL);

    node_t *new_node = TreeNodeCreate(node->type, node->value);

    if(node->left == NULL){
        new_node->left = NULL;
    }
    else{
        node_t *left_new_node = TreeDeepCopy(node->left);
        TreeNodeLink(left_new_node, new_node, LEFT);
    }

    if(node->right == NULL){
        new_node->right = NULL;
    }
    else{
        node_t *right_new_node = TreeDeepCopy(node->right);
        TreeNodeLink(right_new_node, new_node, RIGHT);
    }
    return new_node;
}

bool TreeFindVar(const node_t *node){
    if(node == NULL){
        return false;
    }
    if(node->type == VAR){
        return true;
    }

    return (TreeFindVar(node->left) || TreeFindVar(node->right));
}

void TreeReplaceNodeWithChild(tree_t *tree, node_t *node, node_t *node_child){
    assert(tree != NULL);
    assert(node != NULL);
    assert(node_child != NULL);
    assert(node_child->parent == node);
    
    node_t *node_parent = node->parent;
    node_t *node_old = node;
    side_t child_side = GetSide(node_child);
    if(child_side == LEFT){
        TreeNodeDestructor(node->right);
    }
    else{
        TreeNodeDestructor(node->left);
    }

    if(node_parent == NULL){
        node = node_child;
        tree->root = node;
        node->parent = NULL;
    }
    else{
        side_t side = GetSide(node);
        node = node_child;
        TreeNodeLink(node, node_parent, side);
    }

    node_old->left = NULL;
    node_old->right = NULL;
    TreeNodeDestructor(node_old);
}

void TreeReplaceNodeWithNum(tree_t *tree, node_t *node, int num){
    assert(tree != NULL);
    assert(node != NULL);
    
    node_t *new_node = TreeNewNode(NUM, (elem_t){.int_value = num}, NULL, NULL);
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
}

const char *GetSymOp(operations_t op){
    switch(op){
        case ADD: return "+"  ;
        case SUB: return "-"  ;
        case MUL: return "*"  ;
        case DIV: return "/"  ;
        case POW: return "^"  ;
        case LN:  return "ln" ;
        case SIN: return "sin";
        case COS: return "cos";
        case EXP: return "e"  ;
        default:  return "$"  ;
    }
}

bool TreeNodeComparison(node_t *node1, node_t *node2){
    
    if(node1 == NULL && node2 == NULL){
        return true;
    }
    if(node1 == NULL || node2 == NULL){
        return false;
    }
    if(node1->type != node2->type){
        return false;
    }
    switch(node1->type){
        case NUM:
            if(node1->value.int_value != node2->value.int_value) return false;
        case VAR:
            if(node1->value.str_value != node2->value.str_value) return false;
        case OP:
            if(node1->value.op_value  != node2->value.op_value)  return false;
    }
    return TreeNodeComparison(node1->left, node2->left) && TreeNodeComparison(node1->right, node2->right);
}

//===================================================================DUMP=========================================================================

void TreeDump(const tree_t *tree, const char *call_file, const char *call_func, size_t call_line){
    assert(tree != NULL);
    assert(call_file != NULL);
    assert(call_func != NULL);

    static char png_tree_filename[64] = {};

    GetTreePng(tree, png_tree_filename);

    GetTreeHtml(tree, png_tree_filename, call_file, call_func, call_line); 
}

void GetTreePng(const tree_t *tree, char *png_tree_filename){
    assert(tree != NULL);
    assert(png_tree_filename != NULL);

    static size_t dump_counter = 0;
    dump_counter++;

    static char dot_tree_filename[128] = {};
    static char cmd[128] = {};

    sprintf(dot_tree_filename, "dots\\dump_tree_%lld.dot", dump_counter);
    sprintf(png_tree_filename, "pngs\\dump_tree_%lld.png", dump_counter);

    FILE *dump_file = fopen(dot_tree_filename, "w");
    if(dump_file == NULL){
        fprintf(stderr, "Error in dot file opening\n");
        return;
    }    

    fprintf(dump_file, "digraph G{\n");
    fprintf(dump_file, "\trankdir = TB;\n");
    fprintf(dump_file, "\tbgcolor = \"%s\";\n", BG_COL);

    CreateNodeDot(tree->root, dump_file);

    fprintf(dump_file, "}");
    fclose(dump_file);

    sprintf(cmd, "dot -Tpng %s -o %s", dot_tree_filename, png_tree_filename);
    system(cmd);
}

void CreateNodeDot(const node_t *node, FILE *dump_file){
    assert(node != NULL);
    assert(dump_file != NULL);

    const char *node_color = NULL; 

    printf("type = %d\n", node->type);
    printf("parent = [%p]\n", node->parent);

    switch(node->type){
        case NUM:
            node_color = NUM_COL;
            fprintf(dump_file, "\tnode%p[shape = circle, style = filled, fillcolor = \"%s\", label = \"%d\"];\n",
                    node, node_color, node->value.int_value);
            break;
        case VAR:
            node_color = VAR_COL;
            fprintf(dump_file, "\tnode%p[shape = circle, style = filled, fillcolor = \"%s\", label = \"%s\"];\n",
                    node, node_color, node->value.str_value);
            break;
        case OP:
            node_color = OP_COL;
            fprintf(dump_file, "\tnode%p[shape = circle, style = filled, fillcolor = \"%s\", label = \"%s\"];\n",
                    node, node_color, GetSymOp(node->value.op_value));
            break;
        default:
            assert(0);
    }

    if(node->parent != NULL){
        fprintf(dump_file, "\tnode%p->node%p;\n", node->parent, node);
    }

    if(node->left != NULL){
        CreateNodeDot(node->left, dump_file);
    }
    if(node->right != NULL){
        CreateNodeDot(node->right, dump_file);
    }
}

void GetTreeHtml(const tree_t *tree, const char *png_tree_filename, const char *call_file, const char *call_func, size_t call_line){
    assert(tree != NULL);
    assert(png_tree_filename);
    assert(call_file != NULL);
    assert(call_func != NULL);

    static bool is_initialized = false;
    const char *html_filename = "dump.html";

    FILE *dump_file = fopen(html_filename, "a");
    if(dump_file == NULL){
        fprintf(stderr, "Error in html file opening\n");
        return;
    }
    if(is_initialized == false){
        TreeHtmlCreateHeader(dump_file);
        is_initialized = true;
    }

    fprintf(dump_file, "<h1>TreeDump is working...</h1>\n");
    fprintf(dump_file, "<h2>Function was called by %s at %s:%llu</h2>\n", call_file, call_func, call_line);
    
    fprintf(dump_file, "<h2>Tree:</h2>\n");
    fprintf(dump_file, "<img src=%s>\n", png_tree_filename);
    fprintf(dump_file, SEP_LINE);
    fclose(dump_file);
}

void TreeHtmlCreateHeader(FILE *dump_file){
    assert(dump_file != NULL);

    fprintf(dump_file, "<head>\n");
    fprintf(dump_file, "<title>TREE_DUMP</title>\n");
    fprintf(dump_file, "<link rel=\"icon\" href=\"favicon.ico\" sizes=\"32x32\">");
    fprintf(dump_file, "</head>\n\n");
    fprintf(dump_file, "<body style=\"background-color: %s;\">\n", BG_COL);
    fprintf(dump_file, "<pre>\n");
}

#endif