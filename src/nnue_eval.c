#include "nnue_eval.h"
#include "../nnue/nnue_data.h"
#include <stdio.h>
#include <string.h>
#include <stdalign.h>

#define FEATURES 768
#define WIDTH 512

typedef struct{
    alignas(32) int16_t fw[FEATURES][WIDTH];
    int16_t fb[WIDTH];
    int16_t ow[2*WIDTH];
    int16_t ob;
} nnue;

static nnue nw;

void init_eval(){
    memcpy(&nw, nnue_bin, sizeof(nnue));
}

static inline int16_t CReLU(int16_t x,  int16_t a,  int16_t b){
    return (x < a ? a : (x > b ? b : x));
}

void inc_eval(Position *p, int sq, int pc){
    int idx = sq + (((TYPE(pc)-1) + COLOR(pc)*6) << 6), 
        iidx = FLIP(sq) + (((TYPE(pc)-1) + (1^COLOR(pc))*6) << 6);

    nnue_inc(p->acc, nw.fw[idx], nw.fw[iidx]);
}

void dec_eval(Position *p, int sq, int pc){
    int idx = sq + (((TYPE(pc)-1) + COLOR(pc)*6) << 6), 
        iidx = FLIP(sq) + (((TYPE(pc)-1) + (1^COLOR(pc))*6) << 6);
    
    nnue_dec(p->acc, nw.fw[idx], nw.fw[iidx]);
}

void refresh_eval(Position *p){
    for(int i = 0; i < WIDTH; ++i) p->acc[i] = nw.fb[i];
    for(int i = 0; i < WIDTH; ++i) p->acc[i + WIDTH] = nw.fb[i];
    for(int i = 0; i < 64; ++i) if(p->piece_at[i] != EMPTY) inc_eval(p, i, p->piece_at[i]);
}

int16_t eval(Position *p){

    int64_t res = p->col == BLACK ? 
            nnue_eval(nw.ow, (p->acc + WIDTH), (p->acc), nw.ob) :
            nnue_eval(nw.ow, (p->acc), (p->acc + WIDTH), nw.ob);

    return (int16_t) CReLU(res, MATE_THR+1, -MATE_THR-1);
}