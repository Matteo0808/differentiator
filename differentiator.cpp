#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <math.h>
#include "str_parser.cpp"

#define STRING(x) #x

FILE *tex_file = NULL;
const char *tex_file_name = "tex/dump.tex";

const size_t EXPR_SIZE = 512;
const char *input_file = "expression.txt";

enum return_t{
    RETURN_SUCCESS = 0,
    RETURN_ERROR = 1
};

enum diff_error_list{
    DIFF_ERROR_NO_ERROR = 0,
    DIFF_ERROR_FILE_TEX_OPEN,
    DIFF_ERROR_FILE_EXPRESSION_OPEN,
    DIFF_ERROR_STRING_PARSING,
    DIFF_ERROR_TREE_COPY,
    DIFF_ERROR_DIFFERENTIATING,
};

const char *GetExpression(const char *input_file, char *buffer);
diff_error_list DifDif(tree_t *eq_tree, tree_t *diff_tree);
node_t *Differentiate(const node_t *node);
void DiffErrorProcessing(diff_error_list err);

void ConstFolding(tree_t *tree, node_t *node);
void Simplify(tree_t *tree, node_t *node);
void SimplifyADD(tree_t *tree, node_t *node);
void SimplifySUB(tree_t *tree, node_t *node);
void SimplifyMUL(tree_t *tree, node_t *node);
void SimplifyDIV(tree_t *tree, node_t *node);
void SimplifyPOW(tree_t *tree, node_t *node);
void SimplifySIN(tree_t *tree, node_t *node);
void SimplifyCOS(tree_t *tree, node_t *node);
void SimplifyEXP(tree_t *tree, node_t *node);
void SimplifyLN(tree_t *tree, node_t *node);

double Calculate(node_t *node);
int GetPriority(const node_t *node);
void MathError(const char *call_func);

void TexDumpStart(FILE *tex_file);
void TexDumpEnd(FILE *tex_file);
void TexDump(const tree_t *eq_tree, const tree_t *diff_tree);
void TreeTexDump(const tree_t *tree, FILE *file);
void TreeNodeTexDump(const node_t *node, FILE *file);

int main(){

    diff_error_list err = DIFF_ERROR_NO_ERROR;

    tex_file = fopen(tex_file_name, "a");
    if(tex_file == NULL){
        err = DIFF_ERROR_FILE_TEX_OPEN;
        DiffErrorProcessing(err);
        return RETURN_ERROR;
    }

    TexDumpStart(tex_file);

    char buffer[EXPR_SIZE] = {};
    const char *expression = GetExpression(input_file, buffer);
    if(expression == NULL){
        err = DIFF_ERROR_FILE_EXPRESSION_OPEN;
        DiffErrorProcessing(err);
        return RETURN_ERROR;
    }

    tree_t eq_tree = {};
    tree_t diff_tree = {};
    tree_t eq_tree_copy = {};
    
    eq_tree.root = StringParsing(expression);
    if(eq_tree.root == NULL){
        err = DIFF_ERROR_STRING_PARSING;
        DiffErrorProcessing(err);
        TreeDestructor(&eq_tree);
        TreeDestructor(&eq_tree_copy);
        TreeDestructor(&diff_tree);
        return RETURN_ERROR;
    }
    TREE_DUMP(&eq_tree);

    TexDumpReference(&eq_tree, tex_file);
    
    eq_tree_copy.root = TreeDeepCopy(eq_tree.root);
    if(eq_tree.root == NULL){
        err = DIFF_ERROR_TREE_COPY;
        DiffErrorProcessing(err);
        TreeDestructor(&eq_tree);
        TreeDestructor(&eq_tree_copy);
        TreeDestructor(&diff_tree);
        return RETURN_ERROR;
    }


    err = DifDif(&eq_tree_copy, &diff_tree);
    if(err){
        DiffErrorProcessing(err);
        TreeDestructor(&eq_tree);
        TreeDestructor(&eq_tree_copy);
        TreeDestructor(&diff_tree);
        return RETURN_ERROR;
    }
    TREE_DUMP(&diff_tree);

    TexDumpEnd(tex_file);

    TreeDestructor(&eq_tree);
    TreeDestructor(&eq_tree_copy);
    TreeDestructor(&diff_tree);

    return 0;
}

const char *GetExpression(const char *input_file, char *buffer){
    assert(input_file != NULL);

    FILE *file = fopen(input_file, "r");
    if(file == NULL){
        return NULL;
    }

    fgets(buffer, EXPR_SIZE, file);
    fclose(file);
}

diff_error_list DifDif(tree_t *eq_tree, tree_t *diff_tree){
    assert(eq_tree != NULL);
    assert(diff_tree != NULL);

    ConstFolding(eq_tree, eq_tree->root);
    Simplify(eq_tree, eq_tree->root);

    diff_tree->root = Differentiate(eq_tree->root);
    if(diff_tree->root == NULL){
        return DIFF_ERROR_DIFFERENTIATING;
    }

    ConstFolding(diff_tree, diff_tree->root);
    Simplify(diff_tree, diff_tree->root);

    return DIFF_ERROR_NO_ERROR;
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
                            return _MUL(_EXP(_MUL(_LN(_CL), _CR)), _ADD(_MUL(_DL, _LN(_CR)), _MUL(_CR, _DIV(_DL, _CR))));
                        }
                    }
                case SIN: return _MUL(_COS(_CL), _DL);
                case COS: return _MUL(_NUM(-1), _MUL(_COS(_CL), _DL));
                case EXP: return _MUL(_EXP(_CL), _DL);
                case LN:  return _MUL(_DIV(_NUM(1), _CL), _DL);
            }
        default:
            return NULL;
    }
}

void DiffErrorProcessing(diff_error_list err){
    assert(err != DIFF_ERROR_NO_ERROR);

    printf("Error - %s\n", STRING(err));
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
                case SIN: return sin(Calculate(node->left));
                case COS: return cos(Calculate(node->left));
                case EXP: return exp(Calculate(node->left));
                case LN:  return log(Calculate(node->left));
                default:  assert(0);
            }
        default:
            return 0;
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
            case SIN:
                SimplifySIN(tree, node);
                break;
            case COS:
                SimplifyCOS(tree, node);
                break;
            case EXP:
                SimplifyEXP(tree, node);
                break;
            case LN:
                SimplifyLN(tree, node);
                break;
            default:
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
        TreeReplaceNodeWithNum(tree, node, 0);
        return;
    }
}

void SimplifyDIV(tree_t *tree, node_t *node){
    assert(tree != NULL);
    assert(node != NULL);

    if(node->right->type == NUM && node->right->value.int_value == 0){
        MathError(__FUNCTION__);
    }
    if(node->left->type == NUM && node->left->value.int_value == 0){
        TreeReplaceNodeWithNum(tree, node, 0);
        return;
    }
    else if(node->right->type == NUM && node->right->value.int_value == 1){
        TreeReplaceNodeWithChild(tree, node, node->left);
        return;
    }
}

void SimplifyPOW(tree_t *tree, node_t *node){
    assert(tree != NULL);
    assert(node != NULL);

    if((node->left->type == NUM && node->left->value.int_value == 0) &&
        node->right->type == NUM && node->right->value.int_value == 0){
        MathError(__FUNCTION__);
        return;
    }
    if(node->left->type == NUM && node->left->value.int_value == 0){
        TreeReplaceNodeWithNum(tree, node, 0);
        return;
    }
    else if(node->right->type == NUM && node->right->value.int_value == 1){
        TreeReplaceNodeWithChild(tree, node, node->left);
        return;
    }
}

void SimplifySIN(tree_t *tree, node_t *node){
    assert(tree != NULL);
    assert(node != NULL);

    if(node->left->type == NUM && node->left->value.int_value == 0){
        TreeReplaceNodeWithNum(tree, node, 0);
        return;
    } 
}

void SimplifyCOS(tree_t *tree, node_t *node){
    assert(tree != NULL);
    assert(node != NULL);

    if(node->left->type == NUM && node->left->value.int_value == 0){
        TreeReplaceNodeWithNum(tree, node, 1);
        return;
    } 
}

void SimplifyEXP(tree_t *tree, node_t *node){
    assert(tree != NULL);
    assert(node != NULL);

    if(node->left->type == NUM && node->left->value.int_value == 0){
        TreeReplaceNodeWithNum(tree, node, 1);
        return;
    } 
}

void SimplifyLN(tree_t *tree, node_t *node){
    assert(tree != NULL);
    assert(node != NULL);

    if(node->left->type == NUM && node->left->value.int_value <= 0){
        MathError(__FUNCTION__);
    }

    if(node->left->type == NUM && node->left->value.int_value == 1){
        TreeReplaceNodeWithNum(tree, node, 0);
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
        case SIN: return 4;
        case COS: return 4;
        case EXP: return 4;
        case LN:  return 4;        
        default:  assert(0);
    }
}

void MathError(const char *call_func){
    fprintf(stderr, "Emergency program termination. There is a math error in func %s\n", call_func);
    abort();
}

//================================================================TeX==========================================================

void TexDump(const tree_t *eq_tree, const tree_t *diff_tree){
    assert(eq_tree != NULL);
    assert(diff_tree != NULL);

    const char *tex_filename = "tex/dump.tex";

    FILE *tex_file = fopen(tex_filename, "w");
    if(tex_file == NULL){
        fprintf(stderr, "Error in tex file opening\n");
        return;
    }
    

    fprintf(tex_file, "Найдем производную выражения:\n");
    TreeTexDump(eq_tree, tex_file);

    fprintf(tex_file, "Несложными математическими преобразованиями, которые по силам любому семикласснику, получаем производную:\n");
    TreeTexDump(diff_tree, tex_file);

    
}

void TexDumpStart(FILE *file){
    assert(file != NULL);

    fprintf(file, "\\documentclass[a4paper, 12pt]{article}\n\n");

    fprintf(file, "\\usepackage[utf8]{inputenc}\n");
    fprintf(file, "\\usepackage[T2A]{fontenc}\n");
    fprintf(file, "\\usepackage[russian]{babel}\n");
    fprintf(file, "\\usepackage{ragged2e}\n\n");

    fprintf(file, "\\title{Дифференциатор}\n");
    fprintf(file, "\\author{Matteo0808\\thanks{Выражаю благодарность Gemini, Claude, DeepSeek и ChatGPT}}\n");
    fprintf(file, "\\date{\\today}\n\n");

    fprintf(file, "\\begin{document}\n");
    fprintf(file, "\\maketitle\n");
    fprintf(file, "\\RaggedRight\n");
}

void TexDumpEnd(FILE *file){
    assert(file != NULL);

    fprintf(file, "\\end{document}\n");
}

void TexDumpReference(tree_t *eq_tree, FILE *file){
    assert(eq_tree != NULL);
    assert(file != NULL);

    TreeTexDump(eq_tree, file);
}

void TreeTexDump(const tree_t *tree, FILE *file){
    assert(tree != NULL);
    assert(file != NULL);

    fprintf(file, "\\begin{equation}\n");

    TreeNodeTexDump(tree->root, file);

    fprintf(file, "\n\\end{equation}\n\n");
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
            case EXP:{
                fprintf(file, "\\e^(");
                TreeNodeTexDump(node->left, file);
                fprintf(file, ")");
                return;
            }
            case LN:{
                fprintf(file, "\\ln(");
                TreeNodeTexDump(node->left, file);
                fprintf(file, ")");
                return;
            }            
            default:
                assert(0);
        }
    }
}