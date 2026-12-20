#ifndef MOVES_H
#define MOVES_H

#include "mask_gen.h"
#include "board.h"
#include <stdint.h>

extern atEntry rook_tbl[64], bishop_tbl[64];

void init_masks();

#define MOVE(s,t,f) (s + (t << 6) + (f << 12))
#define FROM(x) (x & 0x3F)
#define TO(x) ((x & (0x3F << 6)) >> 6)
#define FLAG(x) ((x & (0xF << 12)) >> 12)

#define PEXT(x, m) (_pext_u64(x, m))
#define ctz(x) (__builtin_ctzll(x))

int in_check(Position *p);
void move_to_str(uint16_t move, char *buf);

enum cap_flags{
    GEN_ALL = 0,
    GEN_CAP
};

int generate_moves(uint16_t *moves, Position *p, int cap_flag, int *ncap);
void unmake_move(Position *p);
int make_move(uint16_t move, Position *p);
void unmake_move_null(Position *p);
void make_move_null(Position *p);

int play_move(Position *p, char *move);

int is_pseudolegal(Position *p, uint16_t move);
int is_legal(Position *p, uint16_t move);
int see_ge(Position *p, uint16_t m, int lmt);

#endif