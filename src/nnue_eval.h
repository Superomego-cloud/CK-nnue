#ifndef NNUE_H
#define NNUE_H

#include <stdint.h>
#include <stddef.h>
#include "pieces.h"

#define INF   32000
#define MATED -30000
#define MATE_THR (MATED + 128)
#define NO_EVAL 31000

#define PEXT(x, m) (_pext_u64(x, m))
#define ctz(x) (__builtin_ctzll(x))

void    vector_add(int16_t *acc, int16_t *wv, size_t len);
void    vector_sub(int16_t *acc, int16_t *wv, size_t len);
int64_t vector_dot(int16_t *acc, int16_t *wv, size_t len);

void init_eval();
void inc_eval(Position *p, int sq, int pc);
void dec_eval(Position *p, int sq, int pc);

void refresh_eval(Position *p);
void refresh_acc(Position *p, int stm);

int16_t eval(Position *p);

#endif