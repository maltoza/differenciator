#include "diff.h"

DIFF_MES diff_rd_recurs(diff_t* const df, FILE* const file, node_t* node, size_t br_ind);
DIFF_MES diff_diff_recurs(diff_t* df, node_t* node);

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
    diff_copy(df);
    diff_diff_recurs(df, df->tr_diff->head);

    return DIFF_MES_OK;
}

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