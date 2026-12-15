#include "../board.h"
#include "../search.h"
#include <stdio.h>

int main(int argc, char* argv[]){

    if(argc != 2){
        fprintf(stderr, "Invalid amount of arguments.\n");
        return -1;
    }

    Position *p = parse_FEN(argv[1]);

    if(p == NULL){
        fprintf(stderr, "Invalid FEN position.\n");
        return -1;
    }

    init_search();
    printf("The quiescence search eval of your position is: %d.", qsearch(p, -INF, INF, 0));

}