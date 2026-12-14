#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <math.h>
#include "str_parser.cpp"

void DifDif(tree_t *eq_tree, tree_t *diff_tree);
node_t *Differentiate(const node_t *node);

void ConstFolding(tree_t *tree, node_t *node);
void Simplify(tree_t *tree, node_t *node);
void SimplifyADD(tree_t *tree, node_t *node);
void SimplifySUB(tree_t *tree, node_t *node);
void SimplifyMUL(tree_t *tree, node_t *node);
void SimplifyDIV(tree_t *tree, node_t *node);
double Calculate(node_t *node);
int GetPriority(const node_t *node);

void TexDump(const tree_t *eq_tree, const tree_t *diff_tree);
void TexDumpHeader(FILE *file);
void TreeTexDump(const tree_t *tree, FILE *file);
void TreeNodeTexDump(const node_t *node, FILE *file);

int main(){

    const char *expression = "ыы$";

    tree_t eq_tree = {};
    tree_t diff_tree = {};
    tree_t eq_tree_copy = {};
    
    eq_tree.root = StringParsing(expression);
    TREE_DUMP(&eq_tree);

    eq_tree_copy.root = TreeDeepCopy(eq_tree.root);

    DifDif(&eq_tree_copy, &diff_tree);
    TREE_DUMP(&diff_tree);

    TexDump(&eq_tree, &diff_tree);

    TreeDestructor(&eq_tree);
    TreeDestructor(&eq_tree_copy);
    TreeDestructor(&diff_tree);

    return 0;
}

void DifDif(tree_t *eq_tree, tree_t *diff_tree){
    assert(eq_tree != NULL);
    assert(diff_tree != NULL);

    ConstFolding(eq_tree, eq_tree->root);
    Simplify(eq_tree, eq_tree->root);
    ConstFolding(eq_tree, eq_tree->root);
    Simplify(eq_tree, eq_tree->root);

    diff_tree->root = Differentiate(eq_tree->root);

    ConstFolding(diff_tree, diff_tree->root);
    Simplify(diff_tree, diff_tree->root);
    ConstFolding(eq_tree, eq_tree->root);
    Simplify(eq_tree, eq_tree->root);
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

//=============================================================SIMPLIFYING=======================================================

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

int GetPriority(const node_t *node){
    assert(node != NULL);

    if(node->type == NUM || node->type == VAR){
        return 100;
    }

    switch(node->value.op_value){
        case ADD: return 1;
        case SUB: return 1;
        case MUL: return 2;
        case DIV: return 2;
        case POW: return 3;
        case LOG: return 4;
        case LN:  return 4;
        case SIN: return 4;
        case COS: return 4;
        default:
            assert(0);
    }
}

//================================================================TeX==========================================================

void TexDump(const tree_t *eq_tree, const tree_t *diff_tree){
    assert(eq_tree != NULL);
    assert(diff_tree != NULL);

    //static bool is_initialized = false;
    const char *tex_filename = "tex/dump.tex";

    FILE *tex_file = fopen(tex_filename, "w");
    if(tex_file == NULL){
        fprintf(stderr, "Error in tex file opening\n");
        return;
    }

    TexDumpHeader(tex_file);
    
    fprintf(tex_file, "\\begin{document}\n");
    fprintf(tex_file, "\\maketitle\n");
    fprintf(tex_file, "\\RaggedRight\n");

    fprintf(tex_file, "Найдем производную выражения:\n");
    TreeTexDump(eq_tree, tex_file);

    fprintf(tex_file, "Несложными математическими преобразованиями, которые по силам любому семикласснику, получаем производную:\n");
    TreeTexDump(diff_tree, tex_file);

    fprintf(tex_file, "\\end{document}\n");
}

void TexDumpHeader(FILE *file){
    assert(file != NULL);

    fprintf(file, "\\documentclass[a4paper, 12pt]{article}\n\n");
    fprintf(file, "\\usepackage[utf8]{inputenc}\n");
    fprintf(file, "\\usepackage[T2A]{fontenc}\n");
    fprintf(file, "\\usepackage[russian]{babel}\n");
     fprintf(file, "\\usepackage{ragged2e}\n\n");
    fprintf(file, "\\title{Дифференциатор}\n");
    fprintf(file, "\\author{Matteo0808\\thanks{Выражаю благодарность Gemini, Claude, DeepSeek и ChatGPT}}\n");
    fprintf(file, "\\date{\\today}\n");
}

void TreeTexDump(const tree_t *tree, FILE *file){
    assert(tree != NULL);
    assert(file != NULL);

    fprintf(file, "\\begin{equation}\n");

    TreeNodeTexDump(tree->root, file);

    fprintf(file, "\n\\end{equation}\n");
}

void TreeNodeTexDump(const node_t *node, FILE *file){
    assert(node != NULL);
    assert(file != NULL);

    int node_priority = GetPriority(node);

    if(node->type == NUM){
        if(node->value.int_value < 0){
            fprintf(file, "(%d)", node->value.int_value);
        }
        else{
            fprintf(file, "%d", node->value.int_value);
        }
        return;
    }
    else if(node->type == VAR){
        fprintf(file, "%s", node->value.str_value);
        return;
    }    
    else{
        switch(node->value.op_value){
            case ADD:{
                bool left_need_p  = (GetPriority(node->left) < node_priority);
                bool right_need_p = (GetPriority(node->right) < node_priority);

                if(left_need_p) fprintf(file, "(");
                TreeNodeTexDump(node->left, file);
                if(left_need_p) fprintf(file, ")");

                fprintf(file, "+");

                if(right_need_p) fprintf(file, "(");
                TreeNodeTexDump(node->right, file);
                if(right_need_p) fprintf(file, ")");
                return;
            }
            case SUB:{
                bool left_need_p  = (GetPriority(node->left) < node_priority);
                bool right_need_p = (GetPriority(node->right) <= node_priority);

                if(left_need_p) fprintf(file, "(");
                TreeNodeTexDump(node->left, file);
                if(left_need_p) fprintf(file, ")");

                fprintf(file, "-");

                if(right_need_p) fprintf(file, "(");
                TreeNodeTexDump(node->right, file);
                if(right_need_p) fprintf(file, ")");
                return;
            }
            case MUL:{
                bool left_need_p  = (GetPriority(node->left) < node_priority);
                bool right_need_p = (GetPriority(node->right) < node_priority);

                if(left_need_p) fprintf(file, "(");
                TreeNodeTexDump(node->left, file);
                if(left_need_p) fprintf(file, ")");

                fprintf(file, "\\cdot ");
                
                if(right_need_p) fprintf(file, "(");
                TreeNodeTexDump(node->right, file);
                if(right_need_p) fprintf(file, ")");
                return;
            }
            case DIV:{
                fprintf(file, "\\frac{");
                TreeNodeTexDump(node->left, file);
                fprintf(file, "}{");
                TreeNodeTexDump(node->right, file);
                fprintf(file, "}");
                return;
            }
            case POW:{
                bool left_need_p  = (GetPriority(node->left) <= node_priority);

                if(left_need_p) fprintf(file, "(");
                TreeNodeTexDump(node->left, file);
                if(left_need_p) fprintf(file, ")");

                fprintf(file, "^{");
                TreeNodeTexDump(node->right, file);
                fprintf(file, "}");
                return;
            }
            case LOG:{
                fprintf(file, "\\log_{");
                TreeNodeTexDump(node->left, file);
                fprintf(file, "}(");
                TreeNodeTexDump(node->right, file);
                fprintf(file, ")");
                return;
            }
            case LN:{
                fprintf(file, "\\ln(");
                TreeNodeTexDump(node->left, file);
                fprintf(file, ")");
                return;
            }
            case SIN:{
                fprintf(file, "\\sin(");
                TreeNodeTexDump(node->left, file);
                fprintf(file, ")");
                return;
            }
            case COS:{
                fprintf(file, "\\cos(");
                TreeNodeTexDump(node->left, file);
                fprintf(file, ")");
                return;
            }
            default:
                assert(0);
        }
    }
}