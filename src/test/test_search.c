#include "../board.h"
#include "../search.h"
#include "../moves.h"
#include <stdio.h>
#include <stdlib.h>

Position *p;

int main(int argc, char* argv[]){

    if(argc < 2){
        fprintf(stderr, "Too few arguments.\n");
        return -1;
    }

    if(argc > 3){
        fprintf(stderr, "Too many arguments.\n");
        return -1;
    }

    init_search();

    p = parse_FEN(argv[1]);

    if(p == NULL){
        fprintf(stderr, "Invalid FEN position.\n");
        return -1;
    }

    int depth = 1;
    if(argc == 3) depth = atoi(argv[2]);

    unblock_search();

    Search_result s = search(p, depth, -INF, INF, 0, 0);
    char mv[8];

    move_to_str(s.move, mv);
    printf("The search eval of your position (depth %d) is: %d. The winning move is %s.\n", depth, s.score, mv);

    return 0;

}