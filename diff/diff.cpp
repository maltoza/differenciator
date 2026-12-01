#include "diff.h"

DIFF_MES diff_rd_recurs(diff_t* const df, FILE* const file, node_t* node, size_t br_ind);
DIFF_MES diff_diff_recurs(diff_t* const df, const node_t* const node_expr, node_t* const node_diff, const int br_ind);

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
                        val_new.type = TREE_NODE_T_VAR;
                        var_add_name(&(df->tr_expr->vrs), buf, &(val_new.val.val_var_id));
                    }
                    tree_insert(df->tr_expr, &val_new, node, br_ind, 0, &node_new);
                } 
                return DIFF_MES_OK;
                break;
            case '+':
                val_new.type = TREE_NODE_T_OP;
                val_new.val.val_op = '+';
                tree_insert(df->tr_expr, &val_new, node, br_ind, 0, &node_new);
                break;
            case '-':
                val_new.type = TREE_NODE_T_OP;
                val_new.val.val_op = '-';
                tree_insert(df->tr_expr, &val_new, node, br_ind, 0, &node_new);
                break;
            case '*':
                val_new.type = TREE_NODE_T_OP;
                val_new.val.val_op = '*';
                tree_insert(df->tr_expr, &val_new, node, br_ind, 0, &node_new);
                break;
            case ':':
                val_new.type = TREE_NODE_T_OP;
                val_new.val.val_op = ':';
                tree_insert(df->tr_expr, &val_new, node, br_ind, 0, &node_new);
                break;
            case '^':
                val_new.type = TREE_NODE_T_OP;
                val_new.val.val_op = '^';
                tree_insert(df->tr_expr, &val_new, node, br_ind, 0, &node_new);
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
    diff_diff_recurs(df, df->tr_expr->head, df->tr_diff->head, 0);

    return DIFF_MES_OK;
}

// рекурсивный обход дерева expr и создание дерева diff
DIFF_MES diff_diff_recurs(diff_t* const df, const node_t* const node_expr, node_t* const node_diff, const int br_ind) {
    node_t* new_root;
    node_t* new_root_left;
    node_t* new_root_right;
    node_elem_t tmp;
    if (node_expr->elem.type == TREE_NODE_T_OP) {
        switch (node_expr->elem.val.val_op) {
            case '+': case '-':
                tree_insert(df->tr_diff, &(node_expr->elem), node_diff, br_ind, 0, &new_root);
                diff_diff_recurs(df, node_expr->branch_ptr[0], new_root, 0);
                diff_diff_recurs(df, node_expr->branch_ptr[1], new_root, 1);
                break;
            case '*':
                tmp.type = TREE_NODE_T_OP;
                tmp.val.val_op = '+';
                tree_insert(df->tr_diff, &tmp, node_diff, br_ind, 0, &new_root);
                tmp.val.val_op = '*';
                tree_insert(df->tr_diff, &tmp, new_root, 0, 0, &new_root_left);

                diff_diff_recurs(df, node_expr->branch_ptr[0], new_root_left, 0);
                tree_insert(df->tr_diff, &(node_expr->branch_ptr[1]->elem), new_root_left, 1, 0, NULL);
                tree_copy_subtree(df->tr_diff, new_root_left->branch_ptr[1], df->tr_expr, node_expr->branch_ptr[1]);
                
                tree_insert(df->tr_diff, &tmp, new_root, 1, 0, &new_root_right);
                tree_insert(df->tr_diff, &(node_expr->branch_ptr[0]->elem), new_root_right, 0, 0, NULL);
                tree_copy_subtree(df->tr_diff, new_root_right->branch_ptr[0], df->tr_expr, node_expr->branch_ptr[0]);
                diff_diff_recurs(df, node_expr->branch_ptr[1], new_root_right, 1);
                break;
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



/*
// рекурсивный обход дерева diff
DIFF_MES diff_diff_recurs(diff_t* df, node_t* node) {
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