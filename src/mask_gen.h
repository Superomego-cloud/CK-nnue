#ifndef MOVE_GEN_H
#define MOVE_GEN_H

#include <stdint.h>
#include <immintrin.h>

uint64_t gen_rook_mask(int idx);
uint64_t r_gen_att(int sq, uint64_t mask);

uint64_t gen_bishop_mask(int idx);
uint64_t b_gen_att(int sq, uint64_t mask);

typedef struct at_e{
    uint64_t mask;
    uint64_t* table;
}atEntry;

extern atEntry rook_tbl[64], bishop_tbl[64];
extern uint64_t rook_pool[102400], bishop_pool[5248];

void r_gen_att_tables();
void b_gen_att_tables();

#endif