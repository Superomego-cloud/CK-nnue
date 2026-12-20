#include "nnue_eval.h"
#include "../nnue/nnue_data.h"
#include <stdio.h>
#include <string.h>
#include <stdalign.h>

#define BUCKETS 8
#define FEATURES 768
#define WIDTH 512

typedef struct{
    alignas(32) int16_t fw[BUCKETS][FEATURES][WIDTH];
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

    int idx  = (p->bucw & 1 ? sq ^ 7 : sq)             + (((TYPE(pc)-1) + COLOR(pc)*6) << 6), 
        iidx = (p->bucb & 1 ? FLIP(sq) ^ 7 : FLIP(sq)) + (((TYPE(pc)-1) + (1^COLOR(pc))*6) << 6);

    vector_add(&p->acc[WIDTH*WHITE], nw.fw[p->bucw >> 1][idx], sizeof(uint16_t)*WIDTH);
    vector_add(&p->acc[WIDTH*BLACK], nw.fw[p->bucb >> 1][iidx], sizeof(uint16_t)*WIDTH);
}

void dec_eval(Position *p, int sq, int pc){

    int idx  = (p->bucw & 1 ? sq ^ 7 : sq)             + (((TYPE(pc)-1) + COLOR(pc)*6) << 6), 
        iidx = (p->bucb & 1 ? FLIP(sq) ^ 7 : FLIP(sq)) + (((TYPE(pc)-1) + (1^COLOR(pc))*6) << 6);
    
    vector_sub(&p->acc[WIDTH*WHITE], nw.fw[p->bucw >> 1][idx], sizeof(uint16_t)*WIDTH);
    vector_sub(&p->acc[WIDTH*BLACK], nw.fw[p->bucb >> 1][iidx], sizeof(uint16_t)*WIDTH);
}

void refresh_eval(Position *p){

    memcpy(&p->acc[WIDTH*WHITE], nw.fb, sizeof(nw.fb));
    memcpy(&p->acc[WIDTH*BLACK], nw.fb, sizeof(nw.fb));

    uint64_t msks[] = {0, p->pieces[PAWN][WHITE], 
                       p->pieces[KNIGHT][WHITE], p->pieces[BISHOP][WHITE], 
                       p->pieces[ROOK][WHITE], p->pieces[QUEEN][WHITE], 
                       p->pieces[KING][WHITE], 0,
                       0, p->pieces[PAWN][BLACK], p->pieces[KNIGHT][BLACK], 
                       p->pieces[BISHOP][BLACK], p->pieces[ROOK][BLACK], 
                       p->pieces[QUEEN][BLACK], p->pieces[KING][BLACK]};

    for(int i = 0; i < 15; ++i){
        for(uint64_t msk = msks[i]; msk; msk &= msk-1) inc_eval(p, ctz(msk), i);
    }
        
    
}

void refresh_acc(Position *p, int stm){

    memcpy(&p->acc[WIDTH*stm], nw.fb, sizeof(nw.fb));
    uint64_t msks[] = {0, p->pieces[PAWN][WHITE], 
                    p->pieces[KNIGHT][WHITE], p->pieces[BISHOP][WHITE], 
                    p->pieces[ROOK][WHITE], p->pieces[QUEEN][WHITE], 
                    p->pieces[KING][WHITE], 0,
                    0, p->pieces[PAWN][BLACK], p->pieces[KNIGHT][BLACK], 
                    p->pieces[BISHOP][BLACK], p->pieces[ROOK][BLACK], 
                    p->pieces[QUEEN][BLACK], p->pieces[KING][BLACK]};
    
    int buc = (stm == BLACK ? p->bucb : p->bucw), flp = (buc & 1);
    buc = buc >> 1;

    for(int i = 0; i < 15; ++i){
        for(uint64_t msk = msks[i]; msk; msk &= msk-1){
            
            int csq = ctz(msk);
            if(flp) csq = csq ^ 7;
            
            int idx = stm ? FLIP(csq) + (((TYPE(i)-1) + (1^COLOR(i))*6) << 6) 
                  : csq + (((TYPE(i)-1) + COLOR(i)*6) << 6);
            
            vector_add(&p->acc[WIDTH*stm], nw.fw[buc][idx], sizeof(uint16_t)*WIDTH);
        }
    }

}

#define QA 255
#define QB 64

int16_t eval(Position *p){

    int64_t res = nw.ob + 
            (p->col == BLACK 
                ? vector_dot(&p->acc[WIDTH*BLACK], &nw.ow[0], sizeof(uint16_t)*WIDTH) + vector_dot(&p->acc[WIDTH*WHITE], &nw.ow[WIDTH], sizeof(uint16_t)*WIDTH)
                : vector_dot(&p->acc[WIDTH*WHITE], &nw.ow[0], sizeof(uint16_t)*WIDTH) + vector_dot(&p->acc[WIDTH*BLACK], &nw.ow[WIDTH], sizeof(uint16_t)*WIDTH));

    res *= SCALE;
    res /= QA*QB;
    res = (res*(200-p->drule_cnt))/200;

    return CReLU((int16_t) res, MATE_THR+1, -MATE_THR-1);
}