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
    make_move(5900, p);
    printf("Eval is: %d\n", eval(p));
    unmake_move(p);
    printf("Eval is: %d\n", eval(p));

    return 0;
}