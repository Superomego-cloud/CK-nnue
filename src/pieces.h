#ifndef PIECES_H
#define PIECES_H

#include <stdint.h>

#define OTHER(x) (x ^ 1)
enum color{
    WHITE=0,
    BLACK,
    ALL
};

#define TYPE(x) (x & 0x07)
#define COLOR(x) (x >> 3)

static const int KING_BUC[] = {
    12, 12, 14, 14, 15, 15, 13, 13,
    12, 12, 14, 14, 15, 15, 13, 13,
     8,  8, 10, 10, 11, 11,  9,  9,
     8,  8, 10, 10, 11, 11,  9,  9,
     4,  4,  6,  6,  7,  7,  5,  5,
     4,  4,  6,  6,  7,  7,  5,  5,
     0,  0,  2,  2,  3,  3,  1,  1,
     0,  0,  2,  2,  3,  3,  1,  1
};

enum type{
    EMPTY=0,
    PAWN,
    KNIGHT,
    BISHOP,
    ROOK,
    QUEEN,
    KING
};

enum CASTLING{
    KING_WHITE = 8,
    QUEEN_WHITE = 4,
    KING_BLACK = 2,
    QUEEN_BLACK = 1
};

enum FLAG_BITS{
    PROMOTION = 8,
    CAPTURE = 4,
    CASTLING = 2,
    QT = 1
};

#define IS_QUIET(m) !(FLAG(m) & (CAPTURE | PROMOTION))

enum FLAGS{
    
    QUIET = 0,
    DPAWN,

    // castling
    CS_KING,
    CS_QUEEN,
    
    // captures
    CAP,
    ENPS,
    X1,
    X2,
    
    // promotion without capture
    PROM_K,
    PROM_B,
    PROM_R,
    PROM_Q,
    
    // promotion WITH capture
    PROM_CK,
    PROM_CB,
    PROM_CR,
    PROM_CQ
};

#define NO_SQUARE 64
#define FLIP(x) (x ^ 56)

typedef struct ud{
    uint16_t move;
    uint8_t bucw, bucb, captured, castling, sq_enps, drule_cnt;
} Move_rec;

#define HISTORY_SIZE 2048

typedef struct p{
    uint64_t pieces[8][2];
    uint64_t occ[3];
    uint64_t hash;
    uint8_t piece_at[64];
    uint8_t col, cstl, sq_enps, drule_cnt;
    uint32_t ply;
    int16_t phase, bucw, bucb, padding;
    int16_t acc[2 * 512];
    uint64_t hash_hist[HISTORY_SIZE];
    int16_t acc_stack[HISTORY_SIZE][2*512];
    Move_rec stack[HISTORY_SIZE];

} Position;

#endif