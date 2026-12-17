#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <math.h>
#include <time.h>
#include "str_parser.cpp"
#include "stack.cpp"
#include "phrases.h"

//TODO - phrases array; //completed
//TODO - pow in func; //completed
//TODO - global var to diff; //completed
//TODO - const folding in cycle //completed

#define STRING(x) #x

const char *diff_var = "x";

FILE *tex_file = NULL;
const char *tex_file_name = "tex/dump.tex";

const size_t EXPR_SIZE = 512;
const char *input_file = "expression.txt";

const size_t diff_depth = 64;
stack_t *diff_stk = NULL;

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

bool GetExpression(const char *input_file, char *buffer);
diff_error_list DifDif(tree_t *eq_tree, tree_t *diff_tree);
node_t *Differentiate(const node_t *node);
node_t *DifferentiateOP(const node_t *node);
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
double MathError(const char *call_func);
int GetPriority(const node_t *node);

void TexDumpStart(FILE *tex_file);
void TexDumpMain(FILE *tex_file);
void TexDumpEnd(FILE *tex_file);
void TexDumpReference(tree_t *eq_tree, FILE *file);
void TexDumpDerivative(tree_t *diff_tree, FILE *file);
void TexDump(const tree_t *eq_tree, const tree_t *diff_tree);
void TreeTexDump(const tree_t *tree, FILE *file);
void TreeNodeTexDump(const node_t *node, FILE *file);
void TreeTexDumpStep(FILE *file);
void TexPrintDiffFormula(const node_t *node, FILE *file);

bool NeedDiffBrackets(const node_t *node);
void TexPrintWithPrime(const node_t *node, FILE *file);
void TexPrintWithMulParens(const node_t *node, FILE *file);

int main(){
    srand((unsigned int)time(NULL));

    diff_error_list err = DIFF_ERROR_NO_ERROR;

    tex_file = fopen(tex_file_name, "w");
    if(tex_file == NULL){
        err = DIFF_ERROR_FILE_TEX_OPEN;
        DiffErrorProcessing(err);
        return RETURN_ERROR;
    }

    TexDumpStart(tex_file);

    char expression[EXPR_SIZE] = {};
    if(GetExpression(input_file, expression) == false){
        err = DIFF_ERROR_FILE_EXPRESSION_OPEN;
        DiffErrorProcessing(err);
        return RETURN_ERROR;
    }

    tree_t eq_tree = {};
    tree_t diff_tree = {};
    tree_t eq_tree_copy = {};
    diff_stk = StackConstructor(diff_depth);

    eq_tree.root = StringParsing(expression);
    if(eq_tree.root == NULL){
        err = DIFF_ERROR_STRING_PARSING;
        DiffErrorProcessing(err);
        TreeDestructor(&eq_tree);
        TreeDestructor(&eq_tree_copy);
        TreeDestructor(&diff_tree);
        StackDestructor(diff_stk);
        return RETURN_ERROR;
    }
    TREE_DUMP(&eq_tree);

    TexDumpReference(&eq_tree, tex_file);
    
    eq_tree_copy.root = TreeDeepCopy(eq_tree.root);
    if(eq_tree_copy.root == NULL){
        err = DIFF_ERROR_TREE_COPY;
        DiffErrorProcessing(err);
        TreeDestructor(&eq_tree);
        TreeDestructor(&eq_tree_copy);
        TreeDestructor(&diff_tree);
        StackDestructor(diff_stk);
        return RETURN_ERROR;
    }


    err = DifDif(&eq_tree_copy, &diff_tree);
    if(err){
        DiffErrorProcessing(err);
        TreeDestructor(&eq_tree);
        TreeDestructor(&eq_tree_copy);
        TreeDestructor(&diff_tree);
        StackDestructor(diff_stk);
        return RETURN_ERROR;
    }
    TREE_DUMP(&diff_tree);

    TexDumpDerivative(&diff_tree, tex_file);
    TexDumpEnd(tex_file);

    fclose(tex_file);
    TreeDestructor(&eq_tree);
    TreeDestructor(&eq_tree_copy);
    TreeDestructor(&diff_tree);
    StackDestructor(diff_stk);

    return 0;
}

bool GetExpression(const char *input_file, char *buffer){
    assert(input_file != NULL);

    FILE *file = fopen(input_file, "r");
    if(file == NULL){
        return false;
    }

    fgets(buffer, EXPR_SIZE, file);
    fclose(file);

    return true;
}

diff_error_list DifDif(tree_t *eq_tree, tree_t *diff_tree){
    assert(eq_tree != NULL);
    assert(diff_tree != NULL);

    tree_t eq_tree_before = {};
    bool is_same = false;
    do{
        eq_tree_before.root = TreeDeepCopy(eq_tree->root);
        ConstFolding(eq_tree, eq_tree->root);
        Simplify(eq_tree, eq_tree->root);

        is_same = TreeNodeComparison(eq_tree_before.root, eq_tree->root);
        TreeDestructor(&eq_tree_before);
    } while(!(is_same));

    diff_tree->root = Differentiate(eq_tree->root);
    if(diff_tree->root == NULL){
        return DIFF_ERROR_DIFFERENTIATING;
    }

    TexDumpMain(tex_file);

    tree_t diff_tree_before = {};
    do{
        diff_tree_before.root = TreeDeepCopy(diff_tree->root);
        ConstFolding(diff_tree, diff_tree->root);
        Simplify(diff_tree, diff_tree->root);

        is_same = TreeNodeComparison(diff_tree_before.root, diff_tree->root);
        TreeDestructor(&diff_tree_before);
    } while(!is_same);

    return DIFF_ERROR_NO_ERROR;
}

node_t *Differentiate(const node_t *node){
    assert(node != NULL);

    node_t *node_result = NULL;

    switch(node->type){
        case NUM: node_result = _NUM(0); break;
        case VAR: 
            if(strcmp(node->value.str_value, diff_var) == 0){
                node_result = _NUM(1);
            }
            else{
                node_result = _NUM(0);
            }
            break;
        case OP:
            node_result = DifferentiateOP(node);
            break;
        default: node_result = NULL;
    }

    if(node_result != NULL){
        StackPush(diff_stk, node);
    }

    return node_result;    
}

node_t *DifferentiateOP(const node_t *node){
    assert(node != NULL);

    switch(node->value.op_value){
        case ADD: return _ADD(_DL, _DR);            
        case SUB: return _SUB(_DL, _DR); 
        case MUL: return _ADD(_MUL(_DL, _CR), _MUL(_CL, _DR)); 
        case DIV: return _DIV(_SUB(_MUL(_DL, _CR), _MUL(_CL, _DR)), _MUL(_CR, _CR)); 
        case POW:{
            bool base_is_var = TreeFindVar(node->left);
            bool power_is_var = TreeFindVar(node->right);
            if(base_is_var == false){
                if(power_is_var == false){
                    return _NUM(0);                    
                }
                else{
                    return _MUL(_MUL(_POW(_CL, _CR), _LN(_CL)), _DR);                    
                }
            }
            else{
                if(power_is_var == false){
                    return _MUL(_MUL(_CR, _POW(_CL, _SUB(_CR, _NUM(1)))), _DL);                    
                }
                else{
                    return _MUL(_EXP(_MUL(_LN(_CL), _CR)), _ADD(_MUL(_DL, _LN(_CR)), _MUL(_CR, _DIV(_DL, _CR))));
                }
            }
        }
        case SIN: return _MUL(_COS(_CL), _DL); 
        case COS: return _MUL(_NUM(-1), _MUL(_SIN(_CL), _DL)); 
        case EXP: return _MUL(_EXP(_CL), _DL); 
        case LN:  return _MUL(_DIV(_NUM(1), _CL), _DL); 
        default:  return NULL; 
    }
}

void DiffErrorProcessing(diff_error_list err){
    assert(err != DIFF_ERROR_NO_ERROR);

    printf("Error - %s\n", STRING(err));
}

//=============================================================SIMPLIFYING=======================================================

double Calculate(node_t *node){
    assert(node != NULL);

    double res = 0;

    switch(node->type){
        case NUM:
            return (double)node->value.int_value;
        case OP:
            switch(node->value.op_value){
                case ADD: res = Calculate(node->left) + Calculate(node->right); break;
                case SUB: res = Calculate(node->left) - Calculate(node->right); break;
                case MUL: res = Calculate(node->left) * Calculate(node->right); break;
                case DIV: res = Calculate(node->left) / Calculate(node->right); break;
                case POW: res = pow(Calculate(node->left), Calculate(node->right)); break;
                case SIN: res = sin(Calculate(node->left)); break;
                case COS: res = cos(Calculate(node->left)); break;
                case EXP: res = exp(Calculate(node->left)); break;
                case LN:  res = log(Calculate(node->left)); break;
                default:  return NAN;
            }
            break;
        default:
            return NAN;
    }
    if(isnan(res) == true){
        return NAN;
    }
    return res;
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
            case POW:
                SimplifyPOW(tree, node);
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
        case ADD:  return 1;
        case SUB:  return 1;
        case MUL:  return 2;
        case DIV:  return 2;
        case POW:  return 3;
        case SIN:  return 4;
        case COS:  return 4;
        case EXP:  return 4;
        case LN:   return 4;        
        default:
            printf("error in getting priority: op = [%d]\n", node->value.op_value); 
            return 0;
    }
}

double MathError(const char *call_func){
    fprintf(stderr, "There is a math error in func %s\n", call_func);
    return NAN;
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
    fprintf(file, "\\thispagestyle{empty}\n");
    fprintf(file, "\\newpage\n");
    fprintf(file, "\\RaggedRight\n");
}

void TexDumpMain(FILE *file){
    assert(file != NULL);
    while(diff_stk->size > 0){
        TreeTexDumpStep(file);
    }
}

void TexDumpEnd(FILE *file){
    assert(file != NULL);

    fprintf(file, "\\end{document}\n");
}

void TexDumpReference(tree_t *eq_tree, FILE *file){
    assert(eq_tree != NULL);
    assert(file != NULL);
    fprintf(file, "Исходное выражение:\n");
    TreeTexDump(eq_tree, file);
}

void TexDumpDerivative(tree_t *diff_tree, FILE *file){
    assert(diff_tree != NULL);
    assert(file != NULL);
    fprintf(file, "После упрощений получаем:\n");
    TreeTexDump(diff_tree, file);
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
                fprintf(file, "e^{");
                TreeNodeTexDump(node->left, file);
                fprintf(file, "}");
                return;
            }
            case LN:{
                fprintf(file, "\\ln(");
                TreeNodeTexDump(node->left, file);
                fprintf(file, ")");
                return;
            }            
            default:
                printf("error in tex node dump, invalid op = [%d]\n", node->value.op_value);
                return;
        }
    }
}

void TreeTexDumpStep(FILE *file){
    const node_t *node = NULL;
    StackPop(diff_stk, &node);

    fprintf(file, "%s\n", phrases[(size_t)rand() % PH_SIZE]);
    fprintf(file, "\\begin{equation}\n");
    TexPrintWithPrime(node, tex_file);
    fprintf(file, " = ");
    TexPrintDiffFormula(node, tex_file);
    fprintf(file, "\n");
    fprintf(file, "\\end{equation}\n\n");
}

bool NeedDiffBrackets(const node_t *node){
    assert(node != NULL);

    if(node->type != OP){
        return false;
    }

    switch(node->value.op_value){
        case DIV: return false;
        default:  return true ;
    }
}

void TexPrintWithPrime(const node_t *node, FILE *file){
    assert(node != NULL);
    assert(file != NULL);

    bool need_p = NeedDiffBrackets(node);
    if(need_p) fprintf(file, "(");
    TreeNodeTexDump(node, file);
    if(need_p) fprintf(file, ")");
    fprintf(file, "'");
}

void TexPrintWithMulParens(const node_t *node, FILE *file){
    assert(node != NULL);
    assert(file != NULL);

    bool need_p = (GetPriority(node) < 2);
    if(need_p) fprintf(file, "(");
    TreeNodeTexDump(node, file);
    if(need_p) fprintf(file, ")");
}

void TexPrintDiffFormula(const node_t *node, FILE *file){
    assert(node != NULL);
    assert(file != NULL);

    if(node->type == NUM){
        fprintf(file, "0");
        return;
    }
    if(node->type == VAR){
        fprintf(file, "1");
        return;
    }

    switch(node->value.op_value){
        case ADD:
            TexPrintWithPrime(node->left, file);
            fprintf(file, "+");
            TexPrintWithPrime(node->right, file);
            break;
        case SUB:{
            TexPrintWithPrime(node->left, file);
            fprintf(file, "-");
            bool right_need_p = (node->right->type == OP &&
                                (node->right->value.op_value == ADD || node->right->value.op_value == SUB));
            if(right_need_p) fprintf(file, "(");
            TexPrintWithPrime(node->right, file);
            if(right_need_p) fprintf(file, ")");
            break;
        }
        case MUL:
            TexPrintWithPrime(node->left, file);
            fprintf(file, "\\cdot ");
            TexPrintWithMulParens(node->right, file);
            fprintf(file, "+");
            TexPrintWithMulParens(node->left, file);
            fprintf(file, "\\cdot ");
            TexPrintWithPrime(node->right, file);
            break;
        case DIV:
            fprintf(file, "\\frac{");
            TexPrintWithPrime(node->left, file);
            fprintf(file, "\\cdot ");
            TexPrintWithMulParens(node->right, file);
            fprintf(file, "-");
            TexPrintWithMulParens(node->left, file);
            fprintf(file, "\\cdot ");
            TexPrintWithPrime(node->right, file);
            fprintf(file, "}{(");
            TreeNodeTexDump(node->right, file);
            fprintf(file, ")^{2}}");
            break;
        case POW:{
            bool base_is_var = TreeFindVar(node->left);
            bool power_is_var = TreeFindVar(node->right);
            if(!base_is_var && !power_is_var){
                fprintf(file, "0");
            }
            else if(!base_is_var && power_is_var){
                TreeNodeTexDump(node, file);
                fprintf(file, "\\cdot \\ln(");
                TreeNodeTexDump(node->left, file);
                fprintf(file, ")\\cdot ");
                TexPrintWithPrime(node->right, file);
            }
            else if(base_is_var && !power_is_var){
                TexPrintWithMulParens(node->right, file);
                fprintf(file, "\\cdot ");
                bool left_need_p = (GetPriority(node->left) <= 3);
                if(left_need_p) fprintf(file, "(");
                TreeNodeTexDump(node->left, file);
                if(left_need_p) fprintf(file, ")");
                fprintf(file, "^{");
                TreeNodeTexDump(node->right, file);
                fprintf(file, "-1}\\cdot ");
                TexPrintWithPrime(node->left, file);
            }
            else{
                fprintf(file, "e^{\\ln(");
                TreeNodeTexDump(node->left, file);
                fprintf(file, ")\\cdot ");
                TexPrintWithMulParens(node->right, file);
                fprintf(file, "}\\cdot (");
                TexPrintWithPrime(node->left, file);
                fprintf(file, "\\cdot \\ln(");
                TreeNodeTexDump(node->right, file);
                fprintf(file, ")+");
                TexPrintWithMulParens(node->right, file);
                fprintf(file, "\\cdot \\frac{");
                TexPrintWithPrime(node->left, file);
                fprintf(file, "}{");
                TreeNodeTexDump(node->right, file);
                fprintf(file, "})");
            }
            break;
        }
        case SIN:
            fprintf(file, "\\cos(");
            TreeNodeTexDump(node->left, file);
            fprintf(file, ")\\cdot ");
            TexPrintWithPrime(node->left, file);
            break;
        case COS:
            fprintf(file, "-\\sin(");
            TreeNodeTexDump(node->left, file);
            fprintf(file, ")\\cdot ");
            TexPrintWithPrime(node->left, file);
            break;
        case EXP:
            fprintf(file, "e^{");
            TreeNodeTexDump(node->left, file);
            fprintf(file, "}\\cdot ");
            TexPrintWithPrime(node->left, file);
            break;
        case LN:
            fprintf(file, "\\frac{1}{");
            TreeNodeTexDump(node->left, file);
            fprintf(file, "}\\cdot ");
            TexPrintWithPrime(node->left, file);
            break;
        default:
            printf("error in tex print diff formula, invalid op = [%d]\n", node->value.op_value);
            return;
    }
}