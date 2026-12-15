#include "../board.h"
#include "../search.h"
#include "../moves.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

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

    uint16_t moves[256];
    int mc = generate_moves(moves, p, GEN_ALL, NULL);
    
    for(int i = 0; i < mc; ++i){
        
        if(!make_move(moves[i], p)) continue;
        Search_result r = search(p, depth - 1, -INF, INF, 1, 0);
        unmake_move(p);

        char mv[8]; 
        move_to_str(moves[i], mv);

        printf("Eval for %s is %d.\n", mv, -r.score);
    }
    
    return 0;

}