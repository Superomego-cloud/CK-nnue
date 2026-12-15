#ifndef ZOBRIST_H
#define ZOBRIST_H

#include <stdint.h>
#include <stddef.h>

enum bounds{
    NONE = 0,
    EXACT,
    LOWER_BOUND,
    UPPER_BOUND   
};

typedef struct ret{
    uint16_t move, depth, flag;
    int16_t score;
}Search_result;

typedef struct ze{
    uint64_t key;
    Search_result res;
}Zobrist_entry;

typedef struct z Zobrist;

uint64_t random_u64();

#define SPECIAL 15 // index of position flags
#define ENPS_NUM 16 // index of en passant
#define COL_NUM 24 // index of color switcher
extern uint64_t zobrist_nums[16][64];

void init_zobrist();

Zobrist *create_ttable(size_t size_MB);
void destroy_ttable(Zobrist *table);
uint64_t hash_pos(const uint8_t *pieces, uint8_t enps, uint8_t cstl, uint8_t col);
void set_result(Zobrist *ttable, uint64_t key, Search_result s);
void overwrite_result(Zobrist *ttable, uint64_t key, Search_result s);
Zobrist_entry *get_result(Zobrist *ttable, uint64_t key);

#endif