#include "../nnue_eval.h"
#include "../board.h"
#include "../moves.h"
#include <stdio.h>

int main(int argc, char* argv[]){

    if(argc != 2){
        fprintf(stderr, "Invalid amount of arguments. Please only pass a FEN position.\n");
        return -1;
    }

    init_eval();
    init_masks();

    Position *p = parse_FEN(argv[1]);
    printf("Eval is: %d\n", eval(p));
    
    uint16_t moves[256];
    int mc = generate_moves(moves, p, GEN_ALL, NULL);
    
    for(int i = 0; i < mc; ++i){
        
        if(!make_move(moves[i], p)) continue;

        printf("Eval after first legal move is: %d\n", eval(p));
        printf("Position is: ");
        write_FEN(p, stdout);

        unmake_move(p);
    
        printf("Eval is: %d\n", eval(p));
        break;
    }



    return 0;
}