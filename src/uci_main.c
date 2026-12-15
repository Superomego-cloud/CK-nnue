#include <stdio.h>
#include <string.h>
#include <time.h>

#include "search.h"
#include "moves.h"

#define WHITESPACE " \t\n\r"

void id_info(){
    printf("id name Check Kerr\n");
    printf("id author superomego aka listerine\n");
}

Position *p = NULL; 

void init_board(char **l){

    char *arg = strtok_r(NULL, WHITESPACE, l);
    if(!arg) return;

    if(!strcmp(arg, "startpos")){
        free(p);
        p = gen_pos();
        arg = strtok_r(NULL, WHITESPACE, l);
    }
    else if(!strcmp(arg, "fen")){

        char fen[128];
        size_t pos = 0;

        while((arg = strtok_r(NULL, WHITESPACE, l))){

            if(!strcmp(arg, "moves")) break;
            memcpy(fen+pos, arg, strlen(arg));
            pos += strlen(arg);
            fen[pos] = ' ';
            ++pos;
        }

        if(pos != 0) fen[pos-1] = '\0';
        else return;

        Position *np = parse_FEN(fen);
        if(!np){
            fprintf(stderr, "Invalid FEN!\n");
            return;   
        }
        free(p);
        p = np;
    }
    
    if(arg && !strcmp(arg, "moves")){
        while((arg = strtok_r(NULL, WHITESPACE, l))) play_move(p, arg);
    }
    
    return;

}

void new_game(){
    free(p);
    p = gen_pos();
    clear_search();
}

#define OVERHEAD_MS 20

void best_move(char **l){

    if(p == NULL){
        fprintf(stderr, "No position to search!");
        return;
    }

    char *arg;
    search_params params;

    int setmovetime = 0;
    int64_t wtm = -1, btm = -1, winc = 0, binc = 0, nodes = 0, dpt = -1;

    while((arg = strtok_r(NULL, WHITESPACE, l))){
        if(!strcmp(arg, "depth")){
            arg = strtok_r(NULL, WHITESPACE, l);
            if(arg) dpt = atoi(arg);
        }
        else if(!strcmp(arg, "movetime")){
            arg = strtok_r(NULL, WHITESPACE, l);
            if(arg){
                params.ms_hard = atoi(arg);
                setmovetime = 1;
                params.ms_hard -= OVERHEAD_MS;
                if(params.ms_hard < 0) params.ms_hard = 0;
            }
        }
        else if(!strcmp(arg, "wtime")){
            arg = strtok_r(NULL, WHITESPACE, l);
            if(arg) wtm = atoi(arg);
        }
        else if(!strcmp(arg, "btime")){
            arg = strtok_r(NULL, WHITESPACE, l);
            if(arg) btm = atoi(arg);
        }
        else if(!strcmp(arg, "winc")){
            arg = strtok_r(NULL, WHITESPACE, l);
            if(arg) winc = atoi(arg);
        }
        else if(!strcmp(arg, "binc")){
            arg = strtok_r(NULL, WHITESPACE, l);
            if(arg) binc = atoi(arg);
        }
        else if(!strcmp(arg, "nodes")){
            arg = strtok_r(NULL, WHITESPACE, l);
            if(arg) nodes = atoi(arg);
        }
    };

    if(!setmovetime){

        if(wtm == -1 && btm == -1){
            params.ms_hard = -1;
            params.ms_soft = -1;
        }
        else{
            if(p->col == WHITE) params.ms_hard = (wtm/20) + (winc/2);
            else params.ms_hard = (btm/20) + (binc/2);
            params.ms_hard -= OVERHEAD_MS;
            if(params.ms_hard < 0) params.ms_hard = 0;
        }
    }

    params.depth = dpt;
    params.nodes = nodes;
    params.ms_soft = (params.ms_hard*4)/10;

    start_search(p, &params);

}

int main(){

    char line[2048], *save;

    init_search();

    while(fgets(line, sizeof(line), stdin)){

        char *com = strtok_r(line, WHITESPACE, &save);
        if(!com) continue;

        if(!strcmp(com, "quit")) break;

        if(!strcmp(com, "uci")){
            id_info();
            printf("uciok\n");
        }
        if(!strcmp(com, "ucinewgame")) new_game();
        if(!strcmp(com, "isready")) printf("readyok\n");
        if(!strcmp(com, "position")) init_board(&save);
        if(!strcmp(com, "go")) best_move(&save);
        if(!strcmp(com, "stop")) stop_search();

        fflush(stdout);
    }

    return 0;
}