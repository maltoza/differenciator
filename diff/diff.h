#ifndef DIFF_H
#define DIFF_H

#include "../tree_expr/tree.h"

// сообщения дифференциатора
enum DIFF_MES {
    DIFF_MES_OK,
};

struct diff_t {
    tree_t* tr;
};

#endif // DIFF_H