#include "variables.h"


// поиск переменной по имени
VAR_MES var_find_name(vars_t* const vrs, const char* const vr_name, int* const vr_id) {
    for (int i = 0; i < VAR_MAX; i++) {
        if (!strcmp(vr_name, vrs->vr[i].name)) {
            if (vr_id != NULL) *vr_id = i;
            return VAR_MES_FIND;
        }
    }

    return VAR_MES_NOTFIND;
}

// добавление переменной
VAR_MES var_add_name(vars_t* const vrs, const char* const vr_name, int* const vr_id) {
    VAR_MES res = var_find_name(vrs, vr_name, vr_id);
    if (res != VAR_MES_FIND) {
        strcpy(vrs->vr[vrs->count].name, vr_name);
        *vr_id = vrs->count;
        vrs->count++;
    }

    return VAR_MES_OK;
}