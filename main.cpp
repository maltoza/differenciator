#include <ctype.h>
#include "./diff/diff.h"

int main() { 
    char filename_pst[LINE_LEN] = "func.pst";
    char filename_tex[LINE_LEN] = "func.tex";
    char var[LINE_LEN];
    char ans;
    double res;
    diff_t* df;
    printf("Start...\n");
    // ctor дерева
    diff_ctor(&df);

    // чтение дерева из файла
    diff_rd(df, filename_pst);
    
    if (df->tr_expr->vrs.count > 1) {
        while(1) {
            printf("Enter the variable of differentiation [");
            for (int i = 0; i < df->tr_expr->vrs.count; i++) {
                printf("%s", df->tr_expr->vrs.vr[i]);
                if (i + 1 == df->tr_expr->vrs.count) printf("]: ");
                else printf("/");
            }
            scanf("%s", var);
            VAR_MES res = var_find_name(&(df->tr_expr->vrs), var, &(df->id_diff));
            if (res == VAR_MES_NOTFIND) {
                printf("Incorrect name of variable.\n");
            } else {
                break;
            }
        }
    }
    
    
    // оптимизация дерева выражения
    if (df->tr_expr->head->elem.type != TREE_NODE_T_NUM) diff_optimize(df->tr_expr->head);

    // дифференцирование
    diff_diff(df);
    
    // оптимизация дерева производной
    if (df->tr_diff->head->elem.type != TREE_NODE_T_NUM) diff_optimize(df->tr_diff->head);
    
    if (df->tr_expr->vrs.count > 1) {
        while(1) {
            while(getchar() != '\n');
            printf("Do you want to count derivative with values? [Y/N]\n");
            ans = getchar();
            if (toupper(ans) != 'Y' && toupper(ans) != 'N') {
                printf("Incorrect answer.\n");
            } else {
                break;
            }
        }
        
    }
    
    if (toupper(ans) == 'Y') {
        for (int i = 0; i < df->tr_diff->vrs.count; i++) {
            printf("Enter the value of %s: ", df->tr_diff->vrs.vr[i].name);
            scanf("%lg", &(df->tr_diff->vrs.vr[i].value));
        }
        res = diff_calc(df->tr_diff, df->tr_diff->head);
        printf("Result: %.6lg\n\n", res);
        while(getchar() != '\n');
        printf("Press Enter to exit\n");
        getchar();
    }


    // создание .tex файла
    diff_write_tex(df, filename_tex);

    // dtor дерева
    diff_dtor(&df);

    printf("...End\n");

    return 0;
}