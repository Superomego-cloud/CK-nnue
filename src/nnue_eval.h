#ifndef NNUE_H
#define NNUE_H

#include <stdint.h>
#include "pieces.h"

#define INF   32000
#define MATED -30000
#define MATE_THR (MATED + 128)

void nnue_inc(int16_t *acc, int16_t *wvi, int16_t *wvif);
void nnue_dec(int16_t *acc, int16_t *wvi, int16_t *wvif);
int64_t nnue_eval(int16_t *wv, int16_t *stm_acc, int16_t *nstm_acc, int16_t bias);

void init_eval();
void inc_eval(Position *p, int sq, int pc);
void dec_eval(Position *p, int sq, int pc);
void refresh_eval(Position *p);
int16_t eval(Position *p);

#endif