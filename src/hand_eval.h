#ifndef HANDEVAL_H
#define HANDEVAL_H

#include "pieces.h"
extern 

void init_eval();
int16_t refresh_eval(Position *p);
int16_t eval(Position *p);

extern int16_t mg_table[16][64];
extern int16_t eg_table[16][64];
extern int16_t gamephaseInc[8];

#define INF   32000
#define MATED -30000
#define MATE_THR (MATED + MAX_PLY)

static inline void inc_eval(Position *p, int sq, int pc){
    p->mg[COLOR(pc)] += mg_table[pc][sq];
    p->eg[COLOR(pc)] += eg_table[pc][sq];
    p->phase += gamephaseInc[TYPE(pc)];
}

static inline void dec_eval(Position *p, int sq, int pc){
    p->mg[COLOR(pc)] -= mg_table[pc][sq];
    p->eg[COLOR(pc)] -= eg_table[pc][sq];
    p->phase -= gamephaseInc[TYPE(pc)];
}

#endif