#include "mask_gen.h"
#include <stdio.h>

#define POPCOUNT(x) __builtin_popcountll(x)

// rook parts
uint64_t gen_rook_mask(int idx){
    int rank = idx/8, file = idx % 8;
    return ((0x0000000000007EULL << (8*rank)) | (0x0001010101010100ULL << file)) & ~(1ULL << idx);

}

uint64_t r_gen_att(int sq, uint64_t mask){

    uint64_t ret = 0;

    for(int i = sq+8; i < 64; i += 8){
        ret |= (1ULL << i);
        if((1ULL << i) & mask) break;
    }

    for(int i = sq-8; i > -1; i -= 8){
        ret |= (1ULL << i);
        if((1ULL << i) & mask) break;
    }

    for(int i = sq+1; i < (sq - sq%8 + 8); ++i){
        ret |= (1ULL << i);
        if((1ULL << i) & mask) break;
    }

    for(int i = sq-1; i > (sq - sq%8 - 1); --i){
        ret |= (1ULL << i);
        if((1ULL << i) & mask) break;
    }

    return ret;
}

uint64_t gen_bishop_mask(int idx){
    int rank = idx/8, file = idx % 8;
    uint64_t mask = 0;

    for(int r = rank+1, f = file+1; r < 7 && f < 7; r++, f++) mask |= 1ULL << ((r << 3) + f);
    for(int r = rank-1, f = file+1; r > 0 && f < 7; r--, f++) mask |= 1ULL << ((r << 3) + f);
    for(int r = rank+1, f = file-1; r < 7 && f > 0; r++, f--) mask |= 1ULL << ((r << 3) + f);
    for(int r = rank-1, f = file-1; r > 0 && f > 0; r--, f--) mask |= 1ULL << ((r << 3) + f);

    return mask;
}

// bishop parts
uint64_t b_gen_att(int sq, uint64_t mask){

    uint64_t ret = 0;
    int sr = sq/8, sf = sq%8;

    for(int r = sr+1, f = sf+1; r < 8 && f < 8; r++, f++){
        ret |= (1ULL << ((r << 3) + f));
        if((1ULL << ((r << 3) + f)) & mask) break;
    }

    for(int r = sr-1, f = sf+1; r > -1 && f < 8; r--, f++){
        ret |= (1ULL << ((r << 3) + f));
        if((1ULL << ((r << 3) + f)) & mask) break;
    }

    for(int r = sr+1, f = sf-1; r < 8 && f > -1; r++, f--){
        ret |= (1ULL << ((r << 3) + f));
        if((1ULL << ((r << 3) + f)) & mask) break;
    }

    for(int r = sr-1, f = sf-1; r > -1 && f > -1; r--, f--){
        ret |= (1ULL << ((r << 3) + f));
        if((1ULL << ((r << 3) + f)) & mask) break;
    }

    return ret;
}


atEntry rook_tbl[64], bishop_tbl[64];
uint64_t rook_pool[102400], bishop_pool[5248];

void r_gen_att_tables(){

    atEntry *arr = rook_tbl;
    uint64_t *tb = rook_pool;
    uint64_t *carr = tb;

    for(int i = 0; i < 64; ++i){
        
        uint64_t msk = gen_rook_mask(i), occ = 0;
        arr[i].mask = msk;
        size_t m_count = (1 << POPCOUNT(msk));
        arr[i].table = carr;

        do{
            arr[i].table[_pext_u64(occ, msk)] = r_gen_att(i, occ);
            occ = (occ - msk) & msk;
        }while(occ);

        carr += m_count;
    }

    return;

}

void b_gen_att_tables(){

    atEntry *arr = bishop_tbl;
    uint64_t *tb = bishop_pool;
    uint64_t *carr = tb;

    for(int i = 0; i < 64; ++i){
        
        uint64_t msk = gen_bishop_mask(i), occ = 0;
        arr[i].mask = msk;
        size_t m_count = (1 << POPCOUNT(msk));
        arr[i].table = carr;

        do{
            arr[i].table[_pext_u64(occ, msk)] = b_gen_att(i, occ);
            occ = (occ - msk) & msk;
        }while(occ);

        carr += m_count;
    }

    return;

}