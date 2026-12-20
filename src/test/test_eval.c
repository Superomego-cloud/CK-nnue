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

    char *tests[] = {

        "4k3/8/8/8/8/8/8/3K4 w - - 0 1",        "d1e1",
	    "4k3/8/8/8/8/8/8/4K3 w - - 0 1",        "e1f1", 
        "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1", "e1g1",	    
        "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1",	"e1c1",	
        "r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1",	"e8g8",	
        "r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1",	"e8c8",	
        "4k3/8/8/8/8/8/3p4/4K3 w - - 0 1",	    "e1d2",	
        "3k4/8/8/8/8/8/8/4K3 b - - 0 1",	    "d8e8",	
        "4k3/3P4/8/8/8/8/8/4K3 b - - 0 1",      "e8d7",	
        "4k3/8/8/8/4K3/8/8/8 w - - 0 1",	    "e4e5",	
        "4k3/8/8/8/8/8/4P3/4K3 w - - 0 1",	    "e2e4",	
        "4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 1",	"e5d6",	
        "r3k3/1P6/8/8/8/8/8/4K3 w - - 0 1",		"b7a8q"
    };

    for(int i = 0; i < 26; i += 2){

        free(p);
        p = parse_FEN(tests[i]);
        printf("Test %d, Eval is: %d\n", i, eval(p));

        play_move(p, tests[i + 1]);
        printf("Eval after %s is: %d\n", tests[i+1], eval(p));

        unmake_move(p);
        printf("Eval is: %d\n", eval(p));

    }

    return 0;
}