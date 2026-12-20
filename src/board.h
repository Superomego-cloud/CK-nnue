#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>
#include <stdio.h>
#include "nnue_eval.h"
#include "pieces.h"
#include "zobrist.h"

#define ctz(x) (__builtin_ctzll(x))

Position* gen_pos();
void clear_pos(Position *p);
Position *parse_FEN(char *s);
void write_FEN(Position *p, FILE *out);

extern int16_t gamephaseInc[8];

static inline void REMOVE_PIECE(Position *p, int SQUARE){
    
    int pc = p->piece_at[SQUARE];
    if(pc == EMPTY) return;
    
    p->hash ^= zobrist_nums[pc][SQUARE];

    int kp = TYPE(pc), kpc = COLOR(pc);
    p->occ[kpc] &= ~(1ULL << SQUARE);
    p->occ[ALL] = p->occ[kpc] | p->occ[OTHER(kpc)];
    p->pieces[kp][kpc] &= ~(1ULL << SQUARE);
    p->piece_at[SQUARE] = EMPTY;
    p->phase -= gamephaseInc[TYPE(pc)];
    dec_eval(p, SQUARE, pc);
    
}

static inline void SET_PIECE(Position *p, int SQUARE, int PIECE){

    if(PIECE == EMPTY) return;

    int col = COLOR(PIECE), type = TYPE(PIECE);
    if(p->piece_at[SQUARE] != EMPTY) REMOVE_PIECE(p, SQUARE);
    p->hash ^= zobrist_nums[PIECE][SQUARE];

    p->pieces[type][col] |= (1ULL << SQUARE);
    p->occ[col] |= (1ULL << SQUARE);
    p->occ[ALL] = p->occ[col] | p->occ[OTHER(col)];
    p->piece_at[SQUARE] = PIECE;
    p->phase += gamephaseInc[TYPE(PIECE)];
    inc_eval(p, SQUARE, PIECE);
}

static inline void REMOVE_PIECE_OPP(Position *p, int SQUARE){
    
    int pc = p->piece_at[SQUARE];
    if(pc == EMPTY) return;
    
    int kp = TYPE(pc), kpc = COLOR(pc);
    p->occ[kpc] &= ~(1ULL << SQUARE);
    p->occ[ALL] = p->occ[kpc] | p->occ[OTHER(kpc)];
    p->pieces[kp][kpc] &= ~(1ULL << SQUARE);
    p->piece_at[SQUARE] = EMPTY;
    p->phase -= gamephaseInc[TYPE(pc)];
    
}

static inline void SET_PIECE_OPP(Position *p, int SQUARE, int PIECE){

    if(PIECE == EMPTY) return;

    int col = COLOR(PIECE), type = TYPE(PIECE);
    if(p->piece_at[SQUARE] != EMPTY) REMOVE_PIECE_OPP(p, SQUARE);

    p->pieces[type][col] |= (1ULL << SQUARE);
    p->occ[col] |= (1ULL << SQUARE);
    p->occ[ALL] = p->occ[col] | p->occ[OTHER(col)];
    p->piece_at[SQUARE] = PIECE;
    p->phase += gamephaseInc[TYPE(PIECE)];
}

#endif