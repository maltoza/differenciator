#ifndef DIFF_H
#define DIFF_H

#include <math.h>
#include "../error.h"
#include "../tree_expr/tree.h"

// сообщения дифференциатора
enum DIFF_MES {
    DIFF_MES_OK,
    DIFF_MES_FILE_OPEN_ERR,
    DIFF_MES_BRANCH_IND_INVAL,
    DIFF_MES_STR_INVAL,
    DIFF_MES_OP_INVAL,
    DIFF_MES_MEMALLOC_ERROR,
};

struct diff_t {
    tree_t* tr_expr;
    tree_t* tr_diff;
    int id_diff;
};

DIFF_MES diff_ctor(diff_t** df);
DIFF_MES diff_dtor(diff_t** df);
DIFF_MES diff_rd(diff_t* const df, const char* const filename);
DIFF_MES diff_copy(diff_t* df);
DIFF_MES diff_diff(diff_t* df);

#endif // DIFF_H