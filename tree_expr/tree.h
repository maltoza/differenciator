#ifndef TREE_H
#define TREE_H

#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <time.h>
#include <dir.h>

#include "../error.h"
#include "../vars/variables.h"

#define TREE_BRANCH_COUNT 2
#define LINE_LEN 100


enum TREE_MES {
    TREE_MES_OK = 0,
    TREE_MES_MEM_ALLOCATE,
    TREE_MES_GET_TIME,
    TREE_MES_IND_INVAL,
    TREE_MES_PTR_INVAL,
    TREE_MES_EXPR_INVAL,
    TREE_MES_NODE_T_INVAL,
};

typedef enum {
    TREE_NODE_T_OP = 0,
    TREE_NODE_T_VAR,
    TREE_NODE_T_NUM
} tree_node_type_t;

typedef enum {
    TREE_NODE_OP_ADD,
    TREE_NODE_OP_SUB,
    TREE_NODE_OP_DIV,
    TREE_NODE_OP_MUL,
    TREE_NODE_OP_POW,
    TREE_NODE_OP_COS,
    TREE_NODE_OP_SIN,
    TREE_NODE_OP_TAN,
    TREE_NODE_OP_CTAN,
    TREE_NODE_OP_LOG,
    TREE_NODE_OP_LN,
} tree_node_op;

typedef union {
    tree_node_op val_op;
    double val_num;
    int val_var_id;
} tree_node_val_t;

typedef struct {
    tree_node_type_t type;
    tree_node_val_t val;
} node_elem_t;

struct tree_err_t {
    const char* file;   // имя файла
    const char* func;   // имя функции
    int line;           // номер линии
};

// один элемент
struct node_t {
    node_t* root_ptr;                         // корень
    node_t* branch_ptr[TREE_BRANCH_COUNT];    // левая и правая ветка
    node_elem_t elem;                         // значение текущего элемента
};

struct tree_t {
    size_t num_elems;        // количество элементов в списке 
    node_t* head;            // указатель на голову дерева
    tree_err_t error;        // ошибки
    vars_t vrs;              // массив переменных
};

TREE_MES tree_ctor(tree_t** tr);
TREE_MES tree_dtor(tree_t** tr);
TREE_MES tree_insert(tree_t* const tr, const node_elem_t* const val, node_t* const nd, size_t br_ind, size_t to_br_ind, node_t** const new_node);
TREE_MES tree_delete(tree_t* tr, node_t** node);
TREE_MES tree_get_graph(tree_t* tr, char* filename_png);
TREE_MES tree_find_node(tree_t* tr, node_elem_t* val, node_t* nd, node_t** res);
TREE_MES tree_copy_subtree(tree_t* tr_dst, node_t* node_dst, tree_t* tr_src, node_t* node_src);

#endif // TREE_H