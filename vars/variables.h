#ifndef VARIABLES_H
#define VARIABLES_H

#include <stdio.h>
#include <string.h>

#define WORD_LEN 30
#define VAR_MAX 5

enum VAR_MES {
    VAR_MES_OK = 0,
    VAR_MES_FIND,
    VAR_MES_NOTFIND
};

struct var_t {
    char name[WORD_LEN];
    double value;
};

struct vars_t {
    var_t vr[VAR_MAX];
    size_t count = 0;
};

VAR_MES var_find_name(vars_t* const vrs, const char* const vr_name, int* const vr_id);
VAR_MES var_add_name(vars_t* const vrs, const char* const vr_name, int* const vr_id);

#endif // VARIABLES_H
