#include "../board.h"
#include "../moves.h"
#include <stdio.h>
#include <stdlib.h>

Position *p;

int main(int argc, char* argv[]){

    if(argc < 4){
        fprintf(stderr, "Too few arguments.\n");
        return -1;
    }

    if(argc > 5){
        fprintf(stderr, "Too many arguments.\n");
        return -1;
    }

    init_masks();

    p = parse_FEN(argv[1]);

    if(p == NULL){
        fprintf(stderr, "Invalid FEN position.\n");
        return -1;
    }

    uint16_t mv = MOVE(atoi(argv[2]), atoi(argv[3]), CAPTURE);
    int see = 0;
    if(argc == 5) see = atoi(argv[4]);

    printf("For threshold %d, this move is %s.", see, (see_ge(p, mv, see) ? "winning" : "losing"));

    return 0;

}