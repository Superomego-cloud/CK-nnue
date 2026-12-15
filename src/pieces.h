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
    int16_t eval;
    uint16_t move;
    uint8_t captured, castling, sq_enps, drule_cnt;
} Move_rec;

#define HISTORY_SIZE 2048

typedef struct p{
    uint64_t pieces[8][2];
    uint64_t occ[3];
    uint64_t hash;
    uint8_t piece_at[64];
    uint8_t col, cstl, sq_enps, drule_cnt;
    uint32_t ply;
    int16_t mg[2], eg[2];
    int16_t phase, padding[3];
    int16_t acc[2 * 512];
    uint64_t hash_hist[HISTORY_SIZE];
    Move_rec stack[HISTORY_SIZE];

} Position;

#endif