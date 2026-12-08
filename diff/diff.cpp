#include "diff.h"

#define DIF(df, node_expr) diff_diff_recurs(df, node_expr)
#define L(node_expr) node_expr->branch_ptr[0]
#define R(node_expr) node_expr->branch_ptr[1]
#define CL(node_expr) copy_node(node_expr->branch_ptr[0])
#define CR(node_expr) copy_node(node_expr->branch_ptr[1])
#define ADD(tr, left, right) new_node_op(tr, TREE_NODE_OP_ADD, left, right)
#define MUL(tr, left, right) new_node_op(tr, TREE_NODE_OP_MUL, left, right)
#define SUB(tr, left, right) new_node_op(tr, TREE_NODE_OP_SUB, left, right)
#define DIV(tr, left, right) new_node_op(tr, TREE_NODE_OP_DIV, left, right)
#define COS(tr, left) new_node_op(tr, TREE_NODE_OP_COS, left, NULL)
#define SIN(tr, left) new_node_op(tr, TREE_NODE_OP_SIN, left, NULL)
#define LN(tr, left) new_node_op(tr, TREE_NODE_OP_LN, left, NULL)
#define POW(tr, left, right) new_node_op(tr, TREE_NODE_OP_POW, left, right)
#define LOG(tr, left, right) new_node_op(tr, TREE_NODE_OP_LOG, left, right)


DIFF_MES diff_rd_recurs(diff_t* const df, FILE* const file, node_t* node, size_t br_ind);
node_t* diff_diff_recurs(diff_t* df, const node_t* const node_expr);
DIFF_MES diff_wr_recurs(diff_t* df, FILE* file, node_t* node);
node_t* new_node_op(tree_t* tr, tree_node_op op, node_t* left, node_t* right);
node_t* copy_node(node_t* node);
DIFF_MES diff_write_tree(FILE* file, tree_t* tr, node_t* node);

// ctor дифференциатора
DIFF_MES diff_ctor(diff_t** df) {
    *df = (diff_t*)calloc(1, sizeof(diff_t));
    tree_ctor(&((*df)->tr_expr));
    tree_ctor(&((*df)->tr_diff));

    return DIFF_MES_OK;
}

// dtor дифференциатора
DIFF_MES diff_dtor(diff_t** df) {
    tree_dtor(&((*df)->tr_diff));
    tree_dtor(&((*df)->tr_expr));
    free(*df);
    *df = NULL;

    return DIFF_MES_OK;
}

// считывание из файла
DIFF_MES diff_rd(diff_t* const df, const char* const filename) {
    FILE* file_rd;
    file_rd = fopen(filename, "r");
    if (file_rd == NULL) {
        fclose(file_rd);
        RETURN_ERROR(DIFF_MES_FILE_OPEN_ERR);
    }

    // рекурсивное чтение из файла *.pst
    diff_rd_recurs(df, file_rd, NULL, 0);

    fclose(file_rd);
    return DIFF_MES_OK; 
}


// рекурсивное считывание из файла
DIFF_MES diff_rd_recurs(diff_t* const df, FILE* const file, node_t* node, size_t br_ind) {
    char buf[WORD_LEN]; 
    node_t* node_new;
    node_elem_t val_new = {};
    size_t br_ind_temp = 0;
    int i = 0;
    while ((buf[i] = getc(file)) != EOF) {
        switch (buf[i]) {
            case ' ':
                i--;
                break;
            case '(':
                if (i > 0 && br_ind_temp == 0) {
                    // вставка узла операции
                    val_new.type = TREE_NODE_T_OP;
                    buf[i] = '\0';
                    if (!strcmp("+", buf)) val_new.val.val_op = TREE_NODE_OP_ADD;
                    else if (!strcmp("-", buf)) val_new.val.val_op = TREE_NODE_OP_SUB;
                    else if (!strcmp("*", buf)) val_new.val.val_op = TREE_NODE_OP_MUL;
                    else if (!strcmp(":", buf)) val_new.val.val_op = TREE_NODE_OP_DIV;
                    else if (!strcmp("^", buf)) val_new.val.val_op = TREE_NODE_OP_POW;
                    else if (!strcmp("cos", buf)) val_new.val.val_op = TREE_NODE_OP_COS;
                    else if (!strcmp("sin", buf)) val_new.val.val_op = TREE_NODE_OP_SIN;
                    else if (!strcmp("tg", buf)) val_new.val.val_op = TREE_NODE_OP_TAN;
                    else if (!strcmp("ctg", buf)) val_new.val.val_op = TREE_NODE_OP_CTAN;
                    else if (!strcmp("ln", buf)) val_new.val.val_op = TREE_NODE_OP_LN;
                    else if (!strcmp("log", buf)) val_new.val.val_op = TREE_NODE_OP_LOG;
                    else RETURN_ERROR(DIFF_MES_OP_INVAL);
                    tree_insert(df->tr_expr, &val_new, node, br_ind, 0, &node_new);
                }
                if (br_ind_temp > 2) RETURN_ERROR(DIFF_MES_BRANCH_IND_INVAL);
                diff_rd_recurs(df, file, node_new, br_ind_temp);
                br_ind_temp++;
                i--;
                break;
            case ')':
                buf[i] = '\0';
                if (val_new.type == TREE_NODE_T_NUM) {
                    // число
                    char* l;
                    val_new.val.val_num = strtod(buf, &l);
                    if (*l != '\0') {
                        // переменная
                        if (!strcmp(buf, "e")) {
                            // экспонента
                            val_new.val.val_num = M_E;
                        } else {
                            // переменные
                            val_new.type = TREE_NODE_T_VAR;
                            var_add_name(&(df->tr_expr->vrs), buf, &(val_new.val.val_var_id));
                        }
                    }
                    
                    tree_insert(df->tr_expr, &val_new, node, br_ind, 0, &node_new);
                } 
                return DIFF_MES_OK;
                break;
            default:
                val_new.type = TREE_NODE_T_NUM;
                break;
        }
        i++;
    }

    return DIFF_MES_OK;
}

// копирование дерева из expr в diff
DIFF_MES diff_copy(diff_t* df) {
    node_t* node_dst_head;
    tree_insert(df->tr_diff, &(df->tr_expr->head->elem), NULL, 0, 0, &node_dst_head);
    tree_copy_subtree(df->tr_diff, df->tr_diff->head, df->tr_expr, df->tr_expr->head);

    return DIFF_MES_OK;
}

// дифференцирование дерева diff
DIFF_MES diff_diff(diff_t* df) {
    //diff_copy(df);
    // копирование массива переменных
    memcpy(&(df->tr_diff->vrs), &(df->tr_expr->vrs), sizeof(vars_t));
    df->tr_diff->head = diff_diff_recurs(df, df->tr_expr->head);
    df->tr_diff->head->root_ptr = NULL;

    return DIFF_MES_OK;
}


node_t* diff_diff_recurs(diff_t* df, const node_t* const node_expr) {
    node_t* new_node;
    node_t* tmp = (node_t*)calloc(1, sizeof(node_t));
    if (node_expr->elem.type == TREE_NODE_T_OP) {
        switch (node_expr->elem.val.val_op) {
            case TREE_NODE_OP_ADD:
                new_node = ADD(df->tr_diff, DIF(df, L(node_expr)), DIF(df, R(node_expr)));
                break;
            case TREE_NODE_OP_MUL:
                new_node = ADD(df->tr_diff, MUL(df->tr_diff, DIF(df, L(node_expr)), CR(node_expr)), MUL(df->tr_diff, CL(node_expr), DIF(df, R(node_expr))));
                break;
            case TREE_NODE_OP_SUB:
                new_node = SUB(df->tr_diff, DIF(df, L(node_expr)), DIF(df, R(node_expr)));
                break;
            case TREE_NODE_OP_DIV:
                new_node = DIV(df->tr_diff, SUB(df->tr_diff, MUL(df->tr_diff, DIF(df, L(node_expr)), CR(node_expr)), MUL(df->tr_diff, CL(node_expr), DIF(df, R(node_expr)))), MUL(df->tr_diff, CR(node_expr), CR(node_expr)));
                break;
            case TREE_NODE_OP_COS:
                tmp->elem.type = TREE_NODE_T_NUM;
                tmp->elem.val.val_num = -1;
                tmp->branch_ptr[0] = NULL;
                tmp->branch_ptr[1] = NULL;
                new_node = MUL(df->tr_diff, MUL(df->tr_diff, tmp, SIN(df->tr_diff, CL(node_expr))), DIF(df, L(node_expr)));
                break;
            case TREE_NODE_OP_SIN:
                new_node = MUL(df->tr_diff, COS(df->tr_diff, CL(node_expr)), DIF(df, L(node_expr)));
                break;
            case TREE_NODE_OP_TAN:
                tmp->elem.type = TREE_NODE_T_NUM;
                tmp->elem.val.val_num = 1;
                tmp->branch_ptr[0] = NULL;
                tmp->branch_ptr[1] = NULL;
                new_node = MUL(df->tr_diff, DIV(df->tr_diff, tmp, MUL(df->tr_diff, COS(df->tr_diff, CL(node_expr)), COS(df->tr_diff, CL(node_expr)))), DIF(df, L(node_expr)));
                break;
            case TREE_NODE_OP_CTAN:
                tmp->elem.type = TREE_NODE_T_NUM;
                tmp->elem.val.val_num = 1;
                tmp->branch_ptr[0] = NULL;
                tmp->branch_ptr[1] = NULL;
                new_node = MUL(df->tr_diff, DIV(df->tr_diff, tmp, MUL(df->tr_diff, SIN(df->tr_diff, CL(node_expr)), SIN(df->tr_diff, CL(node_expr)))), DIF(df, L(node_expr)));
                break;
            case TREE_NODE_OP_LN:
                tmp->elem.type = TREE_NODE_T_NUM;
                tmp->elem.val.val_num = 1;
                tmp->branch_ptr[0] = NULL;
                tmp->branch_ptr[1] = NULL;
                new_node = MUL(df->tr_diff, DIV(df->tr_diff, tmp, CL(node_expr)), DIF(df, L(node_expr)));
                break;
            case TREE_NODE_OP_LOG:
                tmp->elem.type = TREE_NODE_T_NUM;
                tmp->elem.val.val_num = M_E;
                tmp->branch_ptr[0] = NULL;
                tmp->branch_ptr[1] = NULL;
                new_node = MUL(df->tr_diff, POW(df->tr_diff, tmp, MUL(df->tr_diff, CR(node_expr), LN(df->tr_diff, CL(node_expr)))),
                 ADD(df->tr_diff, MUL(df->tr_diff, DIF(df, R(node_expr)), LN(df->tr_diff, CL(node_expr))),
                MUL(df->tr_diff, CR(node_expr), DIV(df->tr_diff, DIF(df, L(node_expr)), CL(node_expr)))));
                break;
            default:
                break;
        }
    } else if (node_expr->elem.type == TREE_NODE_T_VAR && node_expr->elem.val.val_var_id == df->id_diff) {
        new_node = (node_t*)calloc(1, sizeof(node_t));
        if (new_node == NULL) printf("%s:%d error (%d) %s\n", __FILE__,  __LINE__, DIFF_MES_MEMALLOC_ERROR, __FUNCTION__);
        new_node->root_ptr = NULL;
        new_node->elem.type = TREE_NODE_T_NUM;
        new_node->elem.val.val_num = 1;
        new_node->branch_ptr[0] = NULL;
        new_node->branch_ptr[1] = NULL;
        df->tr_diff->num_elems += 1;
    } else {
        new_node = (node_t*)calloc(1, sizeof(node_t));
        if (new_node == NULL) printf("%s:%d error (%d) %s\n", __FILE__,  __LINE__, DIFF_MES_MEMALLOC_ERROR, __FUNCTION__);
        new_node->root_ptr = NULL;
        new_node->elem.type = TREE_NODE_T_NUM;
        new_node->elem.val.val_num = 0;
        new_node->branch_ptr[0] = NULL;
        new_node->branch_ptr[1] = NULL;
        df->tr_diff->num_elems += 1;
    }

    return new_node;
}


// запись дерева
DIFF_MES diff_wr(diff_t* df, char* filename) {
    FILE* file_wr;
    file_wr = fopen(filename, "w");
    if (df->tr_diff->head != NULL) diff_wr_recurs(df, file_wr, df->tr_diff->head);

    fclose(file_wr);
    return DIFF_MES_OK;
}

// рекурсивная запись
DIFF_MES diff_wr_recurs(diff_t* df, FILE* file, node_t* node) {
    // значение узла
    //fprintf(file, "(\"%s\" ", &(node->value));

    // рекурсивный вызов для 0 ветки
    if (node->branch_ptr[0] != NULL) diff_wr_recurs(df, file, node->branch_ptr[0]);
    else fprintf(file, "nil");
    //fprintf(file, " ");

    // рекурсивный вызов для 1 ветки
    if (node->branch_ptr[1] != NULL) diff_wr_recurs(df, file, node->branch_ptr[1]);
    else fprintf(file, "nil");
    //fprintf(file, ")");

    return DIFF_MES_OK;
}

// создание нового узла операции
node_t* new_node_op(tree_t* tr, tree_node_op op, node_t* left, node_t* right) {
    node_t* new_node = (node_t*)calloc(1, sizeof(node_t));
    if (new_node == NULL) printf("%s:%d error (%d) %s\n", __FILE__,  __LINE__, DIFF_MES_MEMALLOC_ERROR, __FUNCTION__);
    new_node->root_ptr = NULL;
    new_node->elem.type = TREE_NODE_T_OP;
    new_node->elem.val.val_op = op;
    new_node->branch_ptr[0] = left;
    if (right != NULL) left->root_ptr = new_node;
    new_node->branch_ptr[1] = right;
    if (right != NULL) right->root_ptr = new_node;
    tr->num_elems += 1;
    tr->head = new_node;

    return new_node;
}

node_t* copy_node(node_t* node) {
    if (node == NULL) return NULL;
    node_t* new_node = (node_t*)calloc(1, sizeof(node_t));
    new_node->elem.type = node->elem.type;
    new_node->elem.val = node->elem.val;
    new_node->root_ptr = NULL;
    new_node->branch_ptr[0] = copy_node(node->branch_ptr[0]);
    new_node->branch_ptr[1] = copy_node(node->branch_ptr[1]);
    if (node->branch_ptr[0] != NULL) {
        new_node->branch_ptr[0]->root_ptr = node;
    }
    if (node->branch_ptr[1] != NULL) {
        new_node->branch_ptr[1]->root_ptr = node;
    }

    return new_node;
}

// оптимизация дерева
DIFF_MES diff_optimize(node_t* node) {
    node_t* tmp;
    for (int i = 0; i < TREE_BRANCH_COUNT; i++) {
        if (node->branch_ptr[i] != NULL && node->branch_ptr[i]->elem.type == TREE_NODE_T_OP) {
            diff_optimize(node->branch_ptr[i]);
        }
    }

    if (node->branch_ptr[0]->elem.type == TREE_NODE_T_NUM 
        && node->branch_ptr[1]->elem.type == TREE_NODE_T_NUM) {
        switch (node->elem.val.val_op) {
            case TREE_NODE_OP_ADD:
                node->elem.val.val_num = node->branch_ptr[0]->elem.val.val_num + node->branch_ptr[1]->elem.val.val_num;
                break;
            case TREE_NODE_OP_SUB:
                node->elem.val.val_num = node->branch_ptr[0]->elem.val.val_num - node->branch_ptr[1]->elem.val.val_num;                
                break;
            case TREE_NODE_OP_MUL:
                node->elem.val.val_num = node->branch_ptr[0]->elem.val.val_num * node->branch_ptr[1]->elem.val.val_num;
                break;
            case TREE_NODE_OP_DIV:
                if (node->branch_ptr[1]->elem.val.val_num == 0) RETURN_ERROR(DIFF_MES_DIV_0);
                node->elem.val.val_num = node->branch_ptr[0]->elem.val.val_num / node->branch_ptr[1]->elem.val.val_num;              
                break;
            // TODO добавить все действия
            default:
                break;
        }
        node->elem.type = TREE_NODE_T_NUM;
        free(node->branch_ptr[0]);
        node->branch_ptr[0] = NULL;
        free(node->branch_ptr[1]);
        node->branch_ptr[1] = NULL;
        
    }
    if (node->elem.val.val_op == TREE_NODE_OP_MUL) {
        if ((node->branch_ptr[0] != NULL && node->branch_ptr[1] != NULL)
            &&((node->branch_ptr[0]->elem.type == TREE_NODE_T_NUM && node->branch_ptr[0]->elem.val.val_num == 0) 
            || (node->branch_ptr[1]->elem.type == TREE_NODE_T_NUM && node->branch_ptr[1]->elem.val.val_num == 0))) {
                node->elem.val.val_num = 0;
                node->elem.type = TREE_NODE_T_NUM;
                free(node->branch_ptr[0]);
                node->branch_ptr[0] = NULL;
                free(node->branch_ptr[1]);
                node->branch_ptr[1] = NULL;
        }
        if (node->branch_ptr[0] != NULL 
            && node->branch_ptr[0]->elem.type == TREE_NODE_T_NUM && node->branch_ptr[0]->elem.val.val_num == 1) {
            tmp = node->branch_ptr[1];
            node->elem.val = tmp->elem.val;
            node->elem.type = tmp->elem.type;
            free(node->branch_ptr[0]);
            node->branch_ptr[0] = tmp->branch_ptr[0];
            node->branch_ptr[1] = tmp->branch_ptr[1];
            free(tmp);
        }
        if (node->branch_ptr[1] != NULL 
            && node->branch_ptr[1]->elem.type == TREE_NODE_T_NUM && node->branch_ptr[1]->elem.val.val_num == 1) {
            tmp = node->branch_ptr[0];
            node->elem.val = tmp->elem.val;
            node->elem.type = tmp->elem.type;
            free(node->branch_ptr[1]);
            node->branch_ptr[0] = tmp->branch_ptr[0];
            node->branch_ptr[1] = tmp->branch_ptr[1];
            free(tmp);
        }
    }
    if (node->elem.val.val_op == TREE_NODE_OP_ADD || node->elem.val.val_op == TREE_NODE_OP_SUB) {
        if (node->branch_ptr[0] != NULL 
            && node->branch_ptr[0]->elem.type == TREE_NODE_T_NUM && node->branch_ptr[0]->elem.val.val_num == 0) {
            tmp = node->branch_ptr[1];
            node->elem.val = tmp->elem.val;
            node->elem.type = tmp->elem.type;
            free(node->branch_ptr[0]);
            node->branch_ptr[0] = tmp->branch_ptr[0];
            node->branch_ptr[1] = tmp->branch_ptr[1];
            free(tmp);
        }
        if (node->branch_ptr[1] != NULL 
            && node->branch_ptr[1]->elem.type == TREE_NODE_T_NUM && node->branch_ptr[1]->elem.val.val_num == 0) {
            tmp = node->branch_ptr[0];
            node->elem.val = tmp->elem.val;
            node->elem.type = tmp->elem.type;
            free(node->branch_ptr[1]);
            node->branch_ptr[0] = tmp->branch_ptr[0];
            node->branch_ptr[1] = tmp->branch_ptr[1];
            free(tmp);
        }
    }

    return DIFF_MES_OK;
}

// запись в .tex файл
DIFF_MES diff_write_tex(diff_t* df, char* filename) {
    char cmd[LINE_LEN];
    FILE* file_w = fopen(filename, "w");
    fprintf(file_w, "\\documentclass{article}\n"); 
    fprintf(file_w, "\\usepackage[T2A]{fontenc}\n");
    fprintf(file_w, "\\usepackage[utf8x]{inputenc}\n");
    fprintf(file_w, "\\usepackage[russian]{babel}\n"); 
    fprintf(file_w, "\\begin{document}\n");
    // запись дерева
    if (df->tr_expr->head != NULL) {
        fprintf(file_w, "\n");
        fprintf(file_w, "Оригинальная функция:\n");
        fprintf(file_w, "\n$$\n");
        diff_write_tree(file_w, df->tr_expr, df->tr_expr->head);
        fprintf(file_w, "\n$$\n");
    }

    if (df->tr_diff->head != NULL) {
        fprintf(file_w, "\n");
        fprintf(file_w, "Производная по %s:\n", df->tr_diff->vrs.vr[df->id_diff].name);
        fprintf(file_w, "\n$$\n");
        diff_write_tree(file_w, df->tr_diff, df->tr_diff->head);
        fprintf(file_w, "\n$$\n");
        fprintf(file_w, "\n");
    }
    
    fprintf(file_w, "\\end{document}");

    fclose(file_w);
    return DIFF_MES_OK;
}


// рекурсивная запись дерева
DIFF_MES diff_write_tree(FILE* file, tree_t* tr, node_t* node) {
    if (node->elem.type == TREE_NODE_T_NUM) {
        if (abs(M_E - node->elem.val.val_num) < 0.000001) {
            fprintf(file, "e");
        } else {
            if (node->elem.val.val_num < 0) fprintf(file, "(");
            fprintf(file, "%.6lg", node->elem.val.val_num);
            if (node->elem.val.val_num < 0) fprintf(file, ")");
        }
        return DIFF_MES_OK;
    }
    if (node->elem.type == TREE_NODE_T_VAR) {
        fprintf(file, "%s", tr->vrs.vr[node->elem.val.val_var_id]);
        return DIFF_MES_OK;
    }

    if (node->elem.type == TREE_NODE_T_OP) {
        switch(node->elem.val.val_op) {
            case TREE_NODE_OP_COS:
                fprintf(file, " \\cos");
                break;
            case TREE_NODE_OP_SIN:
                fprintf(file, " \\sin");
                break;
            case TREE_NODE_OP_TAN:
                fprintf(file, " \\tan");
                break;
            case TREE_NODE_OP_CTAN:
                fprintf(file, " \\cot");
                break;
            case TREE_NODE_OP_DIV:
                fprintf(file, " \\frac{");
                break;
            case TREE_NODE_OP_LN:
                fprintf(file, " \\ln{");
                break;
            case TREE_NODE_OP_LOG:
                fprintf(file, " \\log_{");
                break;
            default:
                break;
        }
    }

    if (node->branch_ptr[0] != NULL) {
        if (node->branch_ptr[0]->elem.type == TREE_NODE_T_OP 
            && (node->branch_ptr[0]->elem.val.val_op == TREE_NODE_OP_ADD 
            || node->branch_ptr[0]->elem.val.val_op == TREE_NODE_OP_SUB)) fprintf(file, "(");
        diff_write_tree(file, tr, node->branch_ptr[0]);
        if (node->branch_ptr[0]->elem.type == TREE_NODE_T_OP 
            && (node->branch_ptr[0]->elem.val.val_op == TREE_NODE_OP_ADD 
            || node->branch_ptr[0]->elem.val.val_op == TREE_NODE_OP_SUB)) fprintf(file, ")");
    }

    if (node->elem.type == TREE_NODE_T_OP) {
        switch(node->elem.val.val_op) {
            case TREE_NODE_OP_ADD:
                fprintf(file, "+");
                break;
            case TREE_NODE_OP_SUB:
                fprintf(file, "-");
                break;
            case TREE_NODE_OP_MUL:
                fprintf(file, " \\cdot ");
                break; 
            case TREE_NODE_OP_DIV: case TREE_NODE_OP_LOG:
                fprintf(file, "}{");
                break;
            default:
                break;
        }
    }

    if (node->branch_ptr[1] != NULL) {
        if (node->branch_ptr[1]->elem.type == TREE_NODE_T_OP 
            && (node->branch_ptr[1]->elem.val.val_op == TREE_NODE_OP_ADD 
            || node->branch_ptr[1]->elem.val.val_op == TREE_NODE_OP_SUB)) fprintf(file, "(");
        diff_write_tree(file, tr, node->branch_ptr[1]);
        if (node->branch_ptr[1]->elem.type == TREE_NODE_T_OP 
            && (node->branch_ptr[1]->elem.val.val_op == TREE_NODE_OP_ADD 
            || node->branch_ptr[1]->elem.val.val_op == TREE_NODE_OP_SUB)) fprintf(file, ")");
    }

    if (node->elem.type == TREE_NODE_T_OP) {
        switch(node->elem.val.val_op) {
            case TREE_NODE_OP_DIV: case TREE_NODE_OP_LN: case TREE_NODE_OP_LOG:
                fprintf(file, "}");
                break;
            default:
                break;
        }
    }

    return DIFF_MES_OK;
}


// рекурсивное вычисление
double diff_calc(tree_t* tr, node_t* node) {
    double val1;
    double val2;
    double res;
    if (node->branch_ptr[0] != NULL) val1 = diff_calc(tr, node->branch_ptr[0]);
    if (node->branch_ptr[1] != NULL) val2 = diff_calc(tr, node->branch_ptr[1]);

    if (node->elem.type == TREE_NODE_T_NUM) {
        return node->elem.val.val_num;
    } else if (node->elem.type == TREE_NODE_T_VAR) {
        return tr->vrs.vr[node->elem.val.val_var_id].value;
    } else {
        switch (node->elem.val.val_op) {
            case TREE_NODE_OP_ADD:
                res = val1 + val2;
                break;
            case TREE_NODE_OP_SUB:
                res = val1 - val2;
                break;
            case TREE_NODE_OP_MUL:
                res = val1 * val2;
                break;
            case TREE_NODE_OP_DIV:
                res = val1 / val2;
                break;
            case TREE_NODE_OP_COS:
                res = cos(val1);
                break;
            case TREE_NODE_OP_SIN:
                res = sin(val1);
                break;
            case TREE_NODE_OP_LN:
                res = log(val1);
                break;
            case TREE_NODE_OP_LOG:
                res = log(val1) / log(val2);
                break;    
            default:
                break;
        }
    }

    return res;
}


// TODO 
// свертка +-
// функции +
// define'ы +
 // light dump +
 // выбор переменной +
 // подставление значений в переменную +
 // вывод в файл +