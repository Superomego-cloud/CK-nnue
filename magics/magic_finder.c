#include <stdlib.h>
#include <stdio.h>
#include "../mask_gen.h"

uint64_t gen_rook(int idx, uint64_t *blocker, uint64_t *attack){

    uint64_t mask = gen_rook_mask(idx), occ = 0;
    int i = 0;

    do{

        blocker[i] = occ;
        attack[i] = r_gen_att(idx, occ);
        occ = (occ - mask) & mask;
        ++i;

    }while(occ);

    uint64_t used[4096];

    while(1){

        uint64_t magic = random_u64() & random_u64() & random_u64();
        if(POPCOUNT((magic * mask) & 0xFF00000000000000) < 6) continue;

        memset(used, 0, sizeof(uint64_t)*4096);

        int inv = 0;

        for(int b = 0; b < i; ++b){

            int midx = (blocker[b] * magic) >> (64-12);
            if(!used[midx]) used[midx] = attack[b];
            else if(used[midx] != attack[b]){
                inv = 1;
                break;
            }

        }

        if(!inv) return magic;

    }

}

uint64_t gen_bishop(int idx, uint64_t *blocker, uint64_t *attack){

    uint64_t mask = gen_bishop_mask(idx), occ = 0;
    int i = 0;

    do{

        blocker[i] = occ;
        attack[i] = b_gen_att(idx, occ);
        occ = (occ - mask) & mask;
        ++i;

    }while(occ);

    uint64_t used[512];

    while(1){

        uint64_t magic = random_u64() & random_u64() & random_u64();
        if(POPCOUNT((magic * mask) & 0xFF00000000000000) < 5) continue;

        memset(used, 0, sizeof(uint64_t)*512);

        int inv = 0;

        for(int b = 0; b < i; ++b){

            int midx = (blocker[b] * magic) >> (64-9);
            if(!used[midx]) used[midx] = attack[b];
            else if(used[midx] != attack[b]){
                inv = 1;
                break;
            }

        }

        if(!inv) return magic;

    }

}

int main(){

    uint64_t rook_magics[64], bishop_magics[64];

    uint64_t rook_blocker[4096],
        bishop_blocker[512];
    uint64_t rook_attack[4096],
        bishop_attack[512];
    
    for(int i = 0; i < 64; ++i){
        rook_magics[i] = gen_rook(i, rook_blocker, rook_attack);
        bishop_magics[i] = gen_bishop(i, bishop_blocker, bishop_attack);
    }

    FILE *f = fopen("magics.h", "w");

    fprintf(f, "#include <stdint.h>\n#pragma once\n\n");
    fprintf(f, "const uint64_t rk_magics[] = {\n");
    for(int i = 0; i < 64; ++i){
        fprintf(f, "\t0x%016llx,\n", rook_magics[i]);
    }
    fprintf(f, "};\n\n");
    fprintf(f, "const uint64_t bs_magics[] = {\n");
    for(int i = 0; i < 64; ++i){
        fprintf(f, "\t0x%016llx,\n", bishop_magics[i]);
    }
    fprintf(f, "};\n\n");

    fclose(f);

    return 0;

}