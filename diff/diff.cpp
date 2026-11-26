#include "diff.h"

// ctor дифференциатора
DIFF_MES diff_ctor(diff_t** df) {
    *df = (diff_t*)calloc(1, sizeof(diff_t));
    tree_ctor(&((*df)->tr));

    return DIFF_MES_OK;
}

// dtor дифференциатора
DIFF_MES dif_dtor(diff_t** df) {
    tree_dtor(&((*df)->tr));
    free(*df);
    *df = NULL;

    return DIFF_MES_OK;
}