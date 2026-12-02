#include "diff.h"

#define DIF(df, node_expr) diff_diff_recurs(df, node_expr)
#define L(node_expr) node_expr->branch_ptr[0]
#define R(node_expr) node_expr->branch_ptr[1]
#define CL(node_expr) copy_node(node_expr->branch_ptr[0])
#define CR(node_expr) copy_node(node_expr->branch_ptr[1])
#define ADD(left, right) new_node_op(TREE_NODE_OP_ADD, left, right)
#define MUL(left, right) new_node_op(TREE_NODE_OP_MUL, left, right)


DIFF_MES diff_rd_recurs(diff_t* const df, FILE* const file, node_t* node, size_t br_ind);
node_t* diff_diff_recurs(diff_t* df, const node_t* const node_expr);
DIFF_MES diff_wr_recurs(diff_t* df, FILE* file, node_t* node);
node_t* new_node_op(tree_node_op op, node_t* left, node_t* right);
node_t* copy_node(node_t* node);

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
                    else if (!strcmp("sin", buf)) val_new.val.val_op = TREE_NODE_OP_COS;
                    else if (!strcmp("tan", buf)) val_new.val.val_op = TREE_NODE_OP_COS;
                    else if (!strcmp("ctan", buf)) val_new.val.val_op = TREE_NODE_OP_COS;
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
    if (node_expr->elem.type == TREE_NODE_T_OP) {
        switch (node_expr->elem.val.val_op) {
            case TREE_NODE_OP_ADD:
                new_node = ADD(DIF(df, L(node_expr)), DIF(df, R(node_expr)));
                df->tr_diff->num_elems += 1;
                break;
            case TREE_NODE_OP_MUL:
                new_node = ADD(MUL(DIF(df, L(node_expr)), CR(node_expr)), MUL(CL(node_expr), DIF(df, R(node_expr))));
                df->tr_diff->num_elems += 3;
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

/*
// рекурсивный обход дерева expr и создание дерева diff
DIFF_MES diff_diff_recurs(diff_t* const df, const node_t* const node_expr, node_t* const node_diff, const int br_ind) {
    node_t* new_root;
    node_t* new_root_left;
    node_t* new_root_right;
    node_elem_t tmp;
    if (node_expr->elem.type == TREE_NODE_T_OP) {
        switch (node_expr->elem.val.val_op) {
            case TREE_NODE_OP_ADD: case TREE_NODE_OP_SUB:

                
                tree_insert(df->tr_diff, &(node_expr->elem), node_diff, br_ind, 0, &new_root);
                diff_diff_recurs(df, node_expr->branch_ptr[0], new_root, 0);
                diff_diff_recurs(df, node_expr->branch_ptr[1], new_root, 1);
                break;
                
            case TREE_NODE_OP_MUL:

            
                tmp.type = TREE_NODE_T_OP;
                tmp.val.val_op = TREE_NODE_OP_ADD;
                tree_insert(df->tr_diff, &tmp, node_diff, br_ind, 0, &new_root);
                tmp.val.val_op = TREE_NODE_OP_MUL;
                tree_insert(df->tr_diff, &tmp, new_root, 0, 0, &new_root_left);

                diff_diff_recurs(df, node_expr->branch_ptr[0], new_root_left, 0);
                tree_insert(df->tr_diff, &(node_expr->branch_ptr[1]->elem), new_root_left, 1, 0, NULL);
                tree_copy_subtree(df->tr_diff, new_root_left->branch_ptr[1], df->tr_expr, node_expr->branch_ptr[1]);
                
                tree_insert(df->tr_diff, &tmp, new_root, 1, 0, &new_root_right);
                tree_insert(df->tr_diff, &(node_expr->branch_ptr[0]->elem), new_root_right, 0, 0, NULL);
                tree_copy_subtree(df->tr_diff, new_root_right->branch_ptr[0], df->tr_expr, node_expr->branch_ptr[0]);
                diff_diff_recurs(df, node_expr->branch_ptr[1], new_root_right, 1);
                break;
            
            case TREE_NODE_OP_COS:
                tmp.type = TREE_NODE_T_OP;
                tmp.val.val_op = TREE_NODE_OP_MUL;
                tree_insert(df->tr_diff, &tmp, node_diff, br_ind, 0, &new_root);
                
                tmp.type = TREE_NODE_T_NUM;
                tmp.val.val_num = -1;
                tree_insert(df->tr_diff, &tmp, new_root, 0, 0, &new_root_left);
                
                tmp.type = TREE_NODE_T_OP;
                tmp.val.val_op = TREE_NODE_OP_MUL;
                tree_insert(df->tr_diff, &tmp, new_root, 1, 0, &new_root);

                tmp.type = TREE_NODE_T_OP;
                tmp.val.val_op = TREE_NODE_OP_SIN;
                tree_insert(df->tr_diff, &tmp, new_root, 0, 0, &new_root_left);
                tree_insert(df->tr_diff, &(node_expr->branch_ptr[0]->elem), new_root_left, 0, 0, &new_root_right);
                tree_copy_subtree(df->tr_diff, new_root_left->branch_ptr[0], df->tr_expr, node_expr->branch_ptr[0]);
                diff_diff_recurs(df, node_expr->branch_ptr[0], new_root, 1);

            default:
                break;
        }
    } else if (node_expr->elem.type == TREE_NODE_T_VAR && node_expr->elem.val.val_var_id == df->id_diff) {
        tmp.type = TREE_NODE_T_NUM;
        tmp.val.val_num = 1;
        tree_insert(df->tr_diff, &tmp, node_diff, br_ind, 0, &new_root);
    } else {
        node_elem_t tmp;
        tmp.type = TREE_NODE_T_NUM;
        tmp.val.val_num = 0;
        tree_insert(df->tr_diff, &tmp, node_diff, br_ind, 0, &new_root);
    }
    // обработка производной, 3 случая

    return DIFF_MES_OK;
}

*/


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
node_t* new_node_op(tree_node_op op, node_t* left, node_t* right) {
    node_t* new_node = (node_t*)calloc(1, sizeof(node_t));
    if (new_node == NULL) printf("%s:%d error (%d) %s\n", __FILE__,  __LINE__, DIFF_MES_MEMALLOC_ERROR, __FUNCTION__);
    new_node->root_ptr = NULL;
    new_node->elem.type = TREE_NODE_T_OP;
    new_node->elem.val.val_op = op;
    new_node->branch_ptr[0] = left;
    left->root_ptr = new_node;
    new_node->branch_ptr[1] = right;
    right->root_ptr = new_node;

    return new_node;
}

node_t* copy_node(node_t* node) {
    if (node == NULL) return NULL;
    node_t* new_node = (node_t*)calloc(1, sizeof(node));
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


/*

// вывод дерева diff
DIFF_MES diff_tree_write(diff_t* df, ) 

DIFF_MES diff_tree_write_recurs(diff_t* df, node_t* node) {
    int count = 0;
    for (int i = 0; i < TREE_BRANCH_COUNT; i++) {
        if (node->branch_ptr[i] != NULL) {
            diff_diff_recurs(df, node->branch_ptr[i]);
            if (node->branch_ptr[i]->elem.type == TREE_NODE_T_NUM 
                || node->branch_ptr[i]->elem.type == TREE_NODE_T_VAR) count += 1;
        }
    }

    if (count == TREE_BRANCH_COUNT) {
        if (node->branch_ptr[0]->elem.type == TREE_NODE_T_NUM 
            && node->branch_ptr[1]->elem.type == TREE_NODE_T_NUM) {
                switch (node->elem.val.val_op) {
                    case '+': 
                        node->elem.val.val_num = 
                            node->branch_ptr[0]->elem.val.val_num + node->branch_ptr[1]->elem.val.val_num;
                        node->elem.type = TREE_NODE_T_NUM;
                        tree_delete(df->tr_diff, node->branch_ptr[0]);
                        tree_delete(df->tr_diff, node->branch_ptr[1]);
                        break;
                }
            }
    }
    

    return DIFF_MES_OK;
}
 */
// свертка
// функции
// define'ы
 // TODO light dump 
 // выбор переменной
 // подставление значений в переменную
 // 