#include "./tree_expr/tree.h"

int main() { 
    char filename[LINE_LEN];
    tree_t* tr;
    printf("Start...\n");
    // ctor дерева
    tree_ctor(&tr);

    // dtor дерева
    tree_dtor(&tr);

    printf("...End\n");

    return 0;
}