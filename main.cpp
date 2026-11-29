#include "./diff/diff.h"

int main() { 
    char filename[LINE_LEN] = "./diff/func.pst";
    diff_t* df;
    printf("Start...\n");
    // ctor дерева
    diff_ctor(&df);

    // чтение дерева из файла
    diff_rd(df, filename);

    // дифференцирование
    diff_diff(df);

    // dtor дерева
    diff_dtor(&df);

    printf("...End\n");

    return 0;
}