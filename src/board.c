#include "board.h"
#include <stdlib.h>
#include <string.h>

int16_t gamephaseInc[8] = {0, 0, 1, 1, 2, 4, 0, 0};

Position* gen_pos(){

    Position* p = (Position*) calloc(1, sizeof(Position));
    if(p == NULL) return p;

    for(int i = 0; i < 8; ++i){
        SET_PIECE(p, 8+i, PAWN);
        SET_PIECE(p, 48+i, PAWN | 8);
    }

    SET_PIECE(p, 0, ROOK);
    SET_PIECE(p, 7, ROOK);
    SET_PIECE(p, 56, ROOK | 8);
    SET_PIECE(p, 63, ROOK | 8);

    SET_PIECE(p, 1, KNIGHT);
    SET_PIECE(p, 6, KNIGHT);
    SET_PIECE(p, 57, KNIGHT | 8);
    SET_PIECE(p, 62, KNIGHT | 8);

    SET_PIECE(p, 2, BISHOP);
    SET_PIECE(p, 5, BISHOP);
    SET_PIECE(p, 58, BISHOP | 8);
    SET_PIECE(p, 61, BISHOP | 8);

    SET_PIECE(p, 3, QUEEN);
    SET_PIECE(p, 59, QUEEN | 8);

    SET_PIECE(p, 4, KING);
    SET_PIECE(p, 60, KING | 8);

    p->col = WHITE;
    p->cstl = KING_WHITE | QUEEN_WHITE | KING_BLACK | QUEEN_BLACK;
    p->drule_cnt = p->ply = 0;
    p->sq_enps = NO_SQUARE;
    p->hash = hash_pos(p->piece_at, p->sq_enps, p->cstl, p->col);
    
    p->bucw = KING_BUC[4];
    p->bucb = KING_BUC[FLIP(60)];
    refresh_eval(p);

    return p;
}

void clear_pos(Position *p){
    if(p == NULL) return;
    memset(p, 0, sizeof(Position));
    p->sq_enps = NO_SQUARE;
    p->hash = 0;
    p->ply = 0;
}

Position *parse_FEN(char *s){

    if(s == NULL) return NULL;

    Position *pos = gen_pos();
    if(pos == NULL) return NULL;

    clear_pos(pos);

    int r = 7, f = 0;
    char *c = s;

    for(;*c && *c != ' '; ++c){

        if(f > 8 || r < 0) goto fail;
        else f = f%8;

        char cc = *c, p = (r << 3) + f;

        if(cc == '/') --r;
        else if(cc >= '1' && cc <= '8') f += cc - '0';
        else{
            switch (cc){
                case 'p':
                    SET_PIECE(pos, p, PAWN | 8);
                    break;
                case 'P':
                    SET_PIECE(pos, p, PAWN);
                    break;
                case 'n':
                    SET_PIECE(pos, p, KNIGHT | 8);
                    break;
                case 'N':
                    SET_PIECE(pos, p, KNIGHT);
                    break;
                case 'b':
                    SET_PIECE(pos, p, BISHOP | 8);
                    break;
                case 'B':
                    SET_PIECE(pos, p, BISHOP);
                    break;
                case 'r':
                    SET_PIECE(pos, p, ROOK | 8);
                    break;
                case 'R':
                    SET_PIECE(pos, p, ROOK);
                    break;
                case 'q':
                    SET_PIECE(pos, p, QUEEN | 8);
                    break;
                case 'Q':
                    SET_PIECE(pos, p, QUEEN);
                    break;
                case 'k':
                    SET_PIECE(pos, p, KING | 8);
                    break;
                case 'K':
                    SET_PIECE(pos, p, KING);
                    break;
                default: goto fail;
            }

            ++f;

        }

    }

    size_t wc = 0;

    while(*c){
        if(*c != ' ') break;
        c++;
        wc++;
    }
    if(!*c || !wc) goto fail;
    wc = 0;


    if(*c == 'w') pos->col = WHITE;
    else if(*c == 'b') pos->col = BLACK;
    else goto fail;
    c++;

    while(*c){
        if(*c != ' ') break;
        c++;
        wc++;
    }
    if(!*c || !wc) goto fail;
    wc = 0;
    
    for(;*c && *c != ' '; ++c){
        
        switch(*c){
            case 'k':
                pos->cstl |= KING_BLACK;
                break;
            case 'K':
                pos->cstl |= KING_WHITE;
                break;
            case 'q': 
                pos->cstl |= QUEEN_BLACK;
                break;
            case 'Q':
                pos->cstl |= QUEEN_WHITE;
                break;
            case '-':
                break;
            default: goto fail;
        }
    }
    
    while(*c){
        if(*c != ' ') break;
        c++;
        wc++;
    }
    if(!*c || !wc) goto fail;
    wc = 0;

    pos->sq_enps = 0;

    for(;*c && *c != ' '; ++c){
        if(*c >= 'a' && *c <= 'h'){
            pos->sq_enps += *c - 'a';
        }
        else if(*c >= '1' && *c <= '8'){
            pos->sq_enps += (*c - '1')*8;
        }
        else if(*c == '-'){
            pos->sq_enps = NO_SQUARE;
            continue;
        }
        else goto fail;
    }

    while(*c){
        if(*c != ' ') break;
        c++;
        wc++;
    }
    if(!*c || !wc) goto fail;
    wc = 0;

    for(;*c && *c != ' '; ++c){
        if(*c >= '0' && *c <= '8'){
            pos->drule_cnt = 10*pos->drule_cnt + (*c - '0');
        }
        else goto fail;
    }

    pos->hash = hash_pos(pos->piece_at, pos->sq_enps, pos->cstl, pos->col);
    pos->bucw = KING_BUC[ctz(pos->pieces[KING][WHITE])];
    pos->bucb = KING_BUC[FLIP(ctz(pos->pieces[KING][BLACK]))];
    refresh_eval(pos);
    
    return pos;

    fail:
        free(pos);
        return NULL;

}

const char pc_char[] = {0, 'P', 'N', 'B', 'R', 'Q', 'K', 0, 
                0, 'p', 'n', 'b', 'r', 'q', 'k', 0};

void write_FEN(Position *p, FILE *out){

    for(int r = 7; r > -1; --r){
        
        int acc = 0, pc;
        for(int f = 0; f < 8; ++f){
            pc = p->piece_at[(r << 3) + f];
            
            if(pc == EMPTY) ++acc;
            else{
                if(acc){
                    fprintf(out, "%c", '0' + acc);
                    acc = 0;
                }
                fprintf(out, "%c", pc_char[pc]);
            }
        }

        if(acc) fprintf(out, "%c", '0' + acc);
        if(r) fprintf(out, "/");
    }

    fprintf(out, (p->col == BLACK ? " b " : " w "));
    if(p->cstl){
        if(p->cstl & KING_WHITE) fprintf(out, "K");
        if(p->cstl & QUEEN_WHITE) fprintf(out, "Q");
        if(p->cstl & KING_BLACK) fprintf(out, "k");
        if(p->cstl & QUEEN_BLACK) fprintf(out, "q");
    }
    else fprintf(out, "-");
    
    fprintf(out, " ");

    if(p->sq_enps != NO_SQUARE){
        char sq[2] = {(p->sq_enps & 0x7) + 'a', (p->sq_enps >> 3) + '1'};
        fprintf(out, "%s ", sq);
    }
    else fprintf(out, "- ");

    fprintf(out, "%d ", p->drule_cnt);
    fprintf(out, "%d\n", (p->ply >> 1) + 1);

}