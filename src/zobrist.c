#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>

#include "pieces.h"
#include "zobrist.h"

typedef struct z{
    Zobrist_entry *table;
    size_t size;
}Zobrist;

static uint64_t rng_state = 1804289383ULL;

uint64_t random_u64() {
    uint64_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    rng_state = x;
    return x * 2685821657736338717ULL;
}

uint64_t zobrist_nums[16][64];
int initialized = 0;

void init_zobrist(void){

    if(initialized) return;
    initialized = 1;

    uint64_t k;
    int inv;

    for(int i = 0; i < 16; ++i){

        if(i == EMPTY || i == 7 || i == 8) continue;

        for(int j = 0; j < 64; ++j){
            
            do{

                k = random_u64();
                inv = 0;

                if(k == 0) continue;
                for(int ii = 0; ii <= i; ++ii){

                    for(int ij = 0; ij < 64; ++ij){
                        
                        if(ii == i) if(ij == j) break;

                        if(k == zobrist_nums[ii][ij]){
                            inv = 1;
                            break;
                        }
                    }
                }

                if(inv) continue;
                break;

            }while(1);
            
            zobrist_nums[i][j] = k;
        }

    }

    zobrist_nums[SPECIAL][0] = 0;

    for(int i = 1; i < 16; ++i){

        if((i & (i-1)) == 0) continue;
        int bs = 1;

        zobrist_nums[SPECIAL][i] = 0;

        while(bs < (1 << 4)){
            if(i & bs) zobrist_nums[SPECIAL][i] ^= zobrist_nums[SPECIAL][bs];
            bs = bs << 1;
        }

    }

}

#define MAX_SIZE 512

Zobrist *create_ttable(size_t size_MB){
    
    if(size_MB > MAX_SIZE) return NULL; 
    if(size_MB == 0) return NULL;

    size_t count = (size_MB * 1024 * 1024) / sizeof(Zobrist_entry);
    Zobrist_entry *tbl = (Zobrist_entry *) calloc(count, sizeof(Zobrist_entry));

    if(tbl == NULL){
       fprintf(stderr, "Could not allocate a transposition table of %zu MB.", size_MB);
       return NULL;
    }

    Zobrist *ret = (Zobrist *) malloc(sizeof(Zobrist));
    if(ret == NULL){
        free(tbl);
        return NULL;
    }

    ret->table = tbl;
    ret->size = count;

    return ret;

}

void destroy_ttable(Zobrist *table){
    free(table->table);
    free(table);
}

uint64_t hash_pos(const uint8_t *pieces, uint8_t enps, uint8_t cstl, uint8_t col){

    uint64_t hash = 0;

    for(int i = 0; i < 64; ++i){
        if(pieces[i] == EMPTY) continue;
        hash ^= zobrist_nums[pieces[i]][i];
    }

    if(enps != NO_SQUARE) hash ^= zobrist_nums[SPECIAL][(enps & 0x07) + ENPS_NUM];
    if(col == BLACK) hash ^= zobrist_nums[SPECIAL][COL_NUM];

    return hash ^ zobrist_nums[SPECIAL][cstl];
}

void set_result(Zobrist *ttable, uint64_t key, Search_result s){
    int idx = key & (ttable->size - 1);
    ttable->table[idx].key = key;
    ttable->table[idx].res = s;
}

void overwrite_result(Zobrist *ttable, uint64_t key, Search_result s){
    
    size_t idx = key & (ttable->size - 1);
    Zobrist_entry *v = &ttable->table[idx];

    if(v->res.flag == NONE){
        set_result(ttable, key, s);
        return;
    } 

    if(key == v->key){
        if((s.flag == EXACT && v->res.flag != EXACT) ||
           (s.depth > v->res.depth) ||
           (s.depth == v->res.depth && !(v->res.flag == EXACT && s.flag != EXACT))){
            
            if(s.move == 0) s.move = v->res.move;
            set_result(ttable, key, s);
        
        }
        
    }
    else if(v->res.depth <= s.depth) set_result(ttable, key, s);

}

Zobrist_entry *get_result(Zobrist *ttable, uint64_t key){
    if(ttable->table[key & (ttable->size - 1)].res.flag == NONE) return NULL;
    if(ttable->table[key & (ttable->size - 1)].key != key) return NULL;
    return (ttable->table + (key & (ttable->size - 1)));
}