#include "moves.h"
#include "mask_gen.h"
#include "nnue_eval.h"
#include "zobrist.h"
#include <string.h>

uint64_t knight_masks[64], 
         king_masks[64], 
         rook_masks[64], 
         bishop_masks[64],
         pc_mask[2][64];


#define BISHOP_ATT(sq, occ) bishop_tbl[sq].table[PEXT(occ, bishop_tbl[sq].mask)]
#define ROOK_ATT(sq, occ) rook_tbl[sq].table[PEXT(occ, rook_tbl[sq].mask)]

const uint64_t cstl_king[2]  = {0x0000000000000060ULL, 0x6000000000000000ULL},
               cstl_queen[2] = {0x000000000000000EULL, 0x0E00000000000000ULL};

void init_masks(){

    uint64_t msk = 1ULL;

    for(int i = 0; i < 64; ++i){
        
        // rook and bishop
        rook_masks[i] = r_gen_att(i, 0);
        bishop_masks[i] = b_gen_att(i, 0);

        // knight
        uint64_t l1 = (msk >> 1) & 0x7f7f7f7f7f7f7f7fULL;
        uint64_t l2 = (msk >> 2) & 0x3f3f3f3f3f3f3f3fULL;
        uint64_t r1 = (msk << 1) & 0xfefefefefefefefeULL;
        uint64_t r2 = (msk << 2) & 0xfcfcfcfcfcfcfcfcULL;
        uint64_t h1 = l1 | r1;
        uint64_t h2 = l2 | r2;
        knight_masks[i] = (h1<<16) | (h1>>16) | (h2<<8) | (h2>>8);

        // king
        l1 = (msk << 1) & 0xfefefefefefefefeULL;
        l2 = (msk >> 1) & 0x7f7f7f7f7f7f7f7fULL;
        r1 = msk | l1 | l2;
        king_masks[i] = (r1 << 8) | (r1 >> 8) | l1 | l2;

        // pawn capture
        pc_mask[WHITE][i]  = ((msk << 9) & 0xfefefefefefefefeULL) | ((msk << 7) & 0x7f7f7f7f7f7f7f7fULL);
        pc_mask[BLACK][i]  = ((msk >> 7) & 0xfefefefefefefefeULL) | ((msk >> 9) & 0x7f7f7f7f7f7f7f7fULL);

        msk <<= 1;
    }

    b_gen_att_tables();
    r_gen_att_tables();
    
}

uint64_t attackers(int sq, int by, Position* p){

    return ((p->pieces[PAWN][by]) & pc_mask[OTHER(by)][sq])  |
           (((p->pieces[KNIGHT][by])) & knight_masks[sq]) |
           (((p->pieces[KING][by])) & king_masks[sq])     |
           (((p->pieces[BISHOP][by] | p->pieces[QUEEN][by])) & BISHOP_ATT(sq, p->occ[ALL])) |
           (((p->pieces[ROOK][by] |  p->pieces[QUEEN][by])) & ROOK_ATT(sq, p->occ[ALL]));
}    

static inline int is_attacked(int sq, int by, Position* p){
    return attackers(sq, by, p) && 1;
}

int in_check(Position* p){
    return attackers(ctz(p->pieces[KING][p->col]), OTHER(p->col), p) && 1;   
}

void move_to_str(uint16_t move, char *buf){

    buf[0] = (FROM(move) & 0x07) + 'a';
    buf[1] = (FROM(move) >> 3) + '1';
    buf[2] = (TO(move) & 0x07) + 'a';
    buf[3] = (TO(move) >> 3) + '1';
    buf[4] = '\0';

    if(PROMOTION & FLAG(move)){
        
        int tp = FLAG(move) & 0x03;
        if(tp == 0) buf[4] = 'n';
        else if(tp == 1) buf[4] = 'b';
        else if(tp == 2) buf[4] = 'r';
        else buf[4] = 'q';

        buf[5] = '\0';
    }
}

int generate_moves(uint16_t *moves, Position *p, int cap_flag, int *ncap){

    int t = p->col, sq, csq;
    uint16_t *cpt = moves;
    
    uint64_t att, b = p->pieces[ROOK][t], prom;
 
    for(;b;b &= b-1){

        sq = ctz(b);
        att = ROOK_ATT(sq, p->occ[ALL]);
        att &= p->occ[OTHER(t)];

        for(; att; att &= att-1){
            csq = ctz(att);
            *cpt = MOVE(sq, csq, CAP);
            ++cpt;
        }
    }

    // bishop moves
    b = p->pieces[BISHOP][t];

    for(;b;b &= b-1){

        sq = ctz(b);
        att = BISHOP_ATT(sq, p->occ[ALL]);
        att &= p->occ[OTHER(t)];

        for(; att; att &= att-1){
            csq = ctz(att);
            *cpt = MOVE(sq, csq, CAP);
            ++cpt;
        }
    }

    // queen moves
    b = p->pieces[QUEEN][t];

    for(;b;b &= b-1){

        sq = ctz(b);
        att = ROOK_ATT(sq, p->occ[ALL]) | BISHOP_ATT(sq, p->occ[ALL]);
        att &= p->occ[OTHER(t)];

        for(; att; att &= att-1){
            csq = ctz(att);
            *cpt = MOVE(sq, csq, CAP);
            ++cpt;
        }
    }

    // knight moves
    b = p->pieces[KNIGHT][t];

    for(;b;b &= b-1){

        sq = ctz(b);
        att = knight_masks[sq];
        att &= p->occ[OTHER(t)];

        for(; att; att &= att-1){
            csq = ctz(att);
            *cpt = MOVE(sq, csq, CAP);
            ++cpt;
        }
    }

    // king moves
    b = p->pieces[KING][t];

    for(;b;b &= b-1){

        sq = ctz(b);
        att = king_masks[sq];        
        att &= p->occ[OTHER(t)];

        for(; att; att &= att-1){
            csq = ctz(att);
            *cpt = MOVE(sq, csq, CAP);
            ++cpt;
        }
    }

    // capture left
    b = p->pieces[PAWN][t];    
    int offs = (t == BLACK ? 9 : -7);

    att = t == BLACK  ? (b >> 9) & 0x7f7f7f7f7f7f7f7fULL : (b << 7) & 0x7f7f7f7f7f7f7f7fULL;

    if(p->sq_enps != NO_SQUARE && (att & (1ULL << p->sq_enps))){
        *cpt = MOVE(p->sq_enps + offs, p->sq_enps, ENPS);
        ++cpt;
    }
    att &= p->occ[OTHER(t)];
    prom = t == BLACK ? att & 0x00000000000000FFULL : att & 0xFF00000000000000ULL;
    att = t == BLACK ? att & ~0x00000000000000FFULL : att & ~0xFF00000000000000ULL;

    for(; att; att &= att-1){
        csq = ctz(att);
        *cpt = MOVE(csq + offs, csq, CAP);
        ++cpt;
    }

    for(; prom; prom &= prom-1){

        csq = ctz(prom);
        *cpt = MOVE(csq + offs, csq, PROM_CK);
        ++cpt;
        *cpt = MOVE(csq + offs, csq, PROM_CB);
        ++cpt;
        *cpt = MOVE(csq + offs, csq, PROM_CR);
        ++cpt;
        *cpt = MOVE(csq + offs, csq, PROM_CQ);
        ++cpt;
    }

    prom = t == BLACK ? att & 0x00000000000000FFULL : att & 0xFF00000000000000ULL;

    for(; prom; prom &= prom-1){
        csq = ctz(prom);
        *cpt = MOVE(csq + offs, csq, PROM_Q);
        ++cpt;
    }

    // capture right
    att = t == BLACK ? (b >> 7) & 0xfefefefefefefefeULL : (b << 9) & 0xfefefefefefefefeULL;
    offs = (t == BLACK ? 7 : -9);

    if(p->sq_enps != NO_SQUARE && (att & (1ULL << p->sq_enps))){
        *cpt = MOVE(p->sq_enps + offs, p->sq_enps, ENPS);
        ++cpt;
    }

    att &= p->occ[OTHER(t)];
    prom = t == BLACK ? att & 0x00000000000000FFULL : att & 0xFF00000000000000ULL;
    att = t == BLACK ? att & ~0x00000000000000FFULL : att & ~0xFF00000000000000ULL;

    for(; att; att &= att-1){
        csq = ctz(att);
        *cpt = MOVE(csq + offs, csq, CAP);
        ++cpt;
    }

    for(; prom; prom &= prom-1){
        csq = ctz(prom);
        *cpt = MOVE(csq + offs, csq, PROM_CK);
        ++cpt;
        *cpt = MOVE(csq + offs, csq, PROM_CB);
        ++cpt;
        *cpt = MOVE(csq + offs, csq, PROM_CR);
        ++cpt;
        *cpt = MOVE(csq + offs, csq, PROM_CQ);
        ++cpt;
    }

    offs = (t == BLACK ? 8 : -8);
    att = t == BLACK ? (b >> 8): (b << 8);
    att &= ~p->occ[ALL];

    prom = t == BLACK ? att & 0x00000000000000FFULL : att & 0xFF00000000000000ULL;

    for(; prom; prom &= prom-1){
        csq = ctz(prom);
        *cpt = MOVE(csq + offs, csq, PROM_Q);
        ++cpt;
    }

    if(ncap) *ncap = cpt - moves;
    if(cap_flag) goto end;

    b = p->pieces[ROOK][t];

    for(;b;b &= b-1){

        sq = ctz(b);
        att = ROOK_ATT(sq, p->occ[ALL]);
        att &= ~p->occ[ALL];

        for(; att; att &= att-1){
            csq = ctz(att);
            *cpt = MOVE(sq, csq, QUIET);
            ++cpt;
        }
    }

    // bishop moves
    b = p->pieces[BISHOP][t];

    for(;b;b &= b-1){

        sq = ctz(b);
        att = bishop_tbl[sq].table[PEXT(p->occ[ALL], bishop_tbl[sq].mask)];
        att &= ~p->occ[ALL];

        for(; att; att &= att-1){
            csq = ctz(att);
            *cpt = MOVE(sq, csq, QUIET);
            ++cpt;
        }
    }

    // queen moves
    b = p->pieces[QUEEN][t];

    for(;b;b &= b-1){

        sq = ctz(b);
        att = ROOK_ATT(sq, p->occ[ALL]) | BISHOP_ATT(sq, p->occ[ALL]);
        att &= ~p->occ[ALL];

        for(; att; att &= att-1){
            csq = ctz(att);
            *cpt = MOVE(sq, csq, QUIET);
            ++cpt;
        }
    }

    // knight moves
    b = p->pieces[KNIGHT][t];

    for(;b;b &= b-1){

        sq = ctz(b);
        att = knight_masks[sq];
        att &= ~p->occ[ALL];

        for(; att; att &= att-1){
            csq = ctz(att);
            *cpt = MOVE(sq, csq, QUIET);
            ++cpt;
        }
    }

    // king moves
    b = p->pieces[KING][t];

    for(;b;b &= b-1){

        sq = ctz(b);
        att = king_masks[sq];
        att &= ~p->occ[ALL];

        for(; att; att &= att-1){
            csq = ctz(att);
            *cpt =  MOVE(sq, csq, QUIET);
            ++cpt;
        }
    }

    // pawn pushes
    b = p->pieces[PAWN][t];

    offs = (t == BLACK ? 8 : -8);
    att = t == BLACK ? (b >> 8): (b << 8);
    att &= ~p->occ[ALL];

    prom = t == BLACK ? att & 0x00000000000000FFULL : att & 0xFF00000000000000ULL;
    att = t == BLACK ? att & ~0x00000000000000FFULL : att & ~0xFF00000000000000ULL;

    for(; att; att &= att-1){
        csq = ctz(att);
        *cpt = MOVE(csq + offs, csq, QUIET);
        ++cpt;
    }

    for(; prom; prom &= prom-1){
        csq = ctz(prom);
        *cpt = MOVE(csq + offs, csq, PROM_K);
        ++cpt;
        *cpt = MOVE(csq + offs, csq, PROM_B);
        ++cpt;
        *cpt = MOVE(csq + offs, csq, PROM_R);
        ++cpt;
    }

    // double pawn pushes
    att = b & (t == BLACK ? 0x00ff000000000000ULL : 0x000000000000ff00ULL);
    att = att & (t == BLACK ? (((att >> 8) & ~p->occ[ALL]) << 8) : 
                              (((att << 8) & ~p->occ[ALL]) >> 8));                              
    att = t == BLACK ? (att >> 16) : (att << 16);
    att &= ~p->occ[ALL];

    for(; att; att &= att-1){
        csq = ctz(att);
        *cpt = MOVE(csq + (t == BLACK ? 16 : -16), csq, DPAWN);
        ++cpt;
    }


    // castling
    if(!p->cstl) goto end;
    if(in_check(p)) goto end;

    if(t == BLACK){

        if(p->cstl & KING_BLACK){

            att = p->occ[ALL] & cstl_king[BLACK];
            if(att == 0ULL){
                if(!is_attacked(61, WHITE, p) & !is_attacked(62, WHITE, p)){
                    *cpt = MOVE(60, 62, CS_KING);
                    ++cpt;
                }
            }
        }
        
        if(p->cstl & QUEEN_BLACK){
            att = p->occ[ALL] & cstl_queen[BLACK];
            if(att == 0ULL){
                if(!is_attacked(58, WHITE, p) & !is_attacked(59, WHITE, p)){
                    *cpt = MOVE(60, 58, CS_QUEEN);
                    ++cpt;
                }
            }
        }

    }
    else{
        if(p->cstl & KING_WHITE){

            att = p->occ[ALL] & cstl_king[WHITE];
            if(att == 0ULL){
                if(!is_attacked(5, BLACK, p) & !is_attacked(6, BLACK, p)){
                    *cpt = MOVE(4, 6, CS_KING);
                    ++cpt;
                }
            }
        }
        
        if(p->cstl & QUEEN_WHITE){
            att = p->occ[ALL] & cstl_queen[WHITE];
            if(att == 0ULL){
                if(!is_attacked(2, BLACK, p) & !is_attacked(3, BLACK, p)){
                    *cpt = MOVE(4, 2, CS_QUEEN);
                    ++cpt;
                }
            }
        }
    }

    end:
        return cpt - moves;

}

void unmake_move(Position *p){

    if(p->ply == 0) return;
    --p->ply;

    Move_rec umov = p->stack[p->ply];

    p->col ^= 1;
    p->cstl = umov.castling;
    p->drule_cnt = umov.drule_cnt;
    p->sq_enps = umov.sq_enps;
    p->bucb = umov.bucb;
    p->bucw = umov.bucw;

    uint16_t move = umov.move;
    int old_p = p->piece_at[TO(move)];

    if((FLAG(move) & 0xE) == CASTLING){
        if(p->col == BLACK){
            if(FLAG(move) == CS_KING){ 
                REMOVE_PIECE_OPP(p, 61);
                REMOVE_PIECE_OPP(p, 62);
                SET_PIECE_OPP(p, 63, ROOK | 8);
            }
            else{
                REMOVE_PIECE_OPP(p, 58);
                REMOVE_PIECE_OPP(p, 59);
                SET_PIECE_OPP(p, 56, ROOK | 8);
            }
            SET_PIECE_OPP(p, 60, KING | 8);
        }
        else{

            if(FLAG(move) == CS_KING){
                REMOVE_PIECE_OPP(p, 6);
                REMOVE_PIECE_OPP(p, 5);
                SET_PIECE_OPP(p, 7, ROOK);
            }
            else{
                REMOVE_PIECE_OPP(p, 2);
                REMOVE_PIECE_OPP(p, 3);
                SET_PIECE_OPP(p, 0, ROOK);
            }
            SET_PIECE_OPP(p, 4, KING);
        }
    }
    else{

        REMOVE_PIECE_OPP(p, TO(move));

        if(FLAG(move) & CAPTURE) SET_PIECE_OPP(p, TO(move), umov.captured);
        if(FLAG(move) == ENPS) SET_PIECE_OPP(p, TO(move) + (p->col == BLACK ? 8 : -8), PAWN | (OTHER(p->col) << 3));
        
        if(FLAG(move) & PROMOTION) SET_PIECE_OPP(p, FROM(move), PAWN | (p->col << 3));
        else SET_PIECE_OPP(p, FROM(move), old_p);

    }

    p->hash = p->hash_hist[p->ply];
    memcpy(p->acc, p->acc_stack[p->ply], sizeof(p->acc));
    return;

}

int make_move(uint16_t move, Position *p){

    int old_p, old_pc;
    old_p = old_pc = EMPTY;

    p->hash_hist[p->ply] = p->hash;
    memcpy(&p->acc_stack[p->ply], p->acc, sizeof(p->acc));

    if((FLAG(move) & 0xE) == CASTLING){
        if(p->col == BLACK){
            REMOVE_PIECE(p, 60);
            if(FLAG(move) == CS_KING){
                REMOVE_PIECE(p, 63);
                SET_PIECE(p, 62, KING | 8);
                SET_PIECE(p, 61, ROOK | 8);
            }
            else{
                REMOVE_PIECE(p, 56);
                SET_PIECE(p, 58, KING | 8);
                SET_PIECE(p, 59, ROOK | 8);
            }
        }
        else{
            REMOVE_PIECE(p, 4);
            if(FLAG(move) == CS_KING){
                REMOVE_PIECE(p, 7);
                SET_PIECE(p, 6, KING);
                SET_PIECE(p, 5, ROOK);
            }
            else{
                REMOVE_PIECE(p, 0);
                SET_PIECE(p, 2, KING);
                SET_PIECE(p, 3, ROOK);
            }
        }

    }else{

        old_p = p->piece_at[FROM(move)], old_pc = p->piece_at[TO(move)];
        REMOVE_PIECE(p, FROM(move));

        if(FLAG(move) & CAPTURE) REMOVE_PIECE(p, TO(move));
        if(FLAG(move) == ENPS) REMOVE_PIECE(p, TO(move) + (p->col == BLACK ? 8 : -8));
        if(FLAG(move) & PROMOTION) SET_PIECE(p, TO(move), ((FLAG(move) & 0x03) + KNIGHT) | (p->col << 3));
        else SET_PIECE(p, TO(move), old_p);  
                
    }

    p->stack[p->ply].bucw = p->bucw;
    p->stack[p->ply].bucb = p->bucb;
    p->stack[p->ply].captured = old_pc;
    p->stack[p->ply].castling = p->cstl;
    p->stack[p->ply].drule_cnt = p->drule_cnt;
    p->stack[p->ply].move = move;
    p->stack[p->ply].sq_enps = p->sq_enps;

    if(p->cstl){
        if(TYPE(old_p) == ROOK){
            if(p->col == BLACK){
                if(FROM(move) == 63) p->cstl &= ~KING_BLACK;
                else if(FROM(move) == 56) p->cstl &= ~QUEEN_BLACK;
            }
            else{
                if(FROM(move) == 7) p->cstl &= ~KING_WHITE;
                else if(FROM(move) == 0) p->cstl &= ~QUEEN_WHITE;
            }
        }
        else if(TYPE(old_p) == KING || ((FLAG(move) & 0xE) == CASTLING)) 
            p->cstl &= p->col == BLACK ? ~(KING_BLACK | QUEEN_BLACK) : ~(KING_WHITE | QUEEN_WHITE);
    }

    if(TYPE(old_p) == PAWN) p->drule_cnt = 0;
    else ++p->drule_cnt;
    
    if(FLAG(move) & CAPTURE){
        p->drule_cnt = 0;
        if(old_pc == ROOK){
            if(TO(move) == 7) p->cstl &= ~KING_WHITE;
            if(TO(move) == 0) p->cstl &= ~QUEEN_WHITE;
        } 
        else if(old_pc == (ROOK | 8)){
            if(TO(move) == 56) p->cstl &= ~QUEEN_BLACK;
            if(TO(move) == 63) p->cstl &= ~KING_BLACK;
        }
    }

    if(FLAG(move) == DPAWN) p->sq_enps = (TO(move) + FROM(move)) >> 1;
    else p->sq_enps = NO_SQUARE;

    p->hash ^= zobrist_nums[SPECIAL][p->cstl] ^ zobrist_nums[SPECIAL][p->stack[p->ply].castling];
    p->hash ^= (p->sq_enps == NO_SQUARE ? 0 : zobrist_nums[SPECIAL][(p->sq_enps & 0x07) + ENPS_NUM]) ^
               (p->stack[p->ply].sq_enps == NO_SQUARE ? 0 : zobrist_nums[SPECIAL][(p->stack[p->ply].sq_enps & 0x07) + ENPS_NUM]);
    p->hash ^= zobrist_nums[SPECIAL][COL_NUM];

    ++p->ply;

    if(in_check(p)){
        p->col ^= 1;
        unmake_move(p);
        return 0;
    }

    if((TYPE(old_p) == KING) || ((FLAG(move) & 0xE) == CASTLING)){
        int newbuc = KING_BUC[p->col == BLACK ? FLIP(TO(move)) : TO(move)];

        if(p->col == BLACK && newbuc != p->bucb){    
            p->bucb = newbuc;
            refresh_acc(p, BLACK);
        }
        else if(p->col == WHITE && newbuc != p->bucw){
            p->bucw = newbuc;
            refresh_acc(p, WHITE);
        }   
    }

    p->col ^= 1;
    return 1;
    
}

void unmake_move_null(Position *p){
    
    if(p->ply == 0) return;
    --p->ply;

    Move_rec umov = p->stack[p->ply];
    p->col ^= 1;
    p->cstl = umov.castling;
    p->drule_cnt = umov.drule_cnt;
    p->sq_enps = umov.sq_enps;
    p->hash = p->hash_hist[p->ply];

    return;
}

void make_move_null(Position *p){

    memcpy(&p->acc_stack[p->ply], p->acc, sizeof(p->acc));
    p->hash_hist[p->ply] = p->hash;    
    p->stack[p->ply].captured = EMPTY;
    p->stack[p->ply].castling = p->cstl;
    p->stack[p->ply].drule_cnt = p->drule_cnt;
    p->stack[p->ply].move = 0;
    p->stack[p->ply].sq_enps = p->sq_enps;

    if(p->sq_enps != NO_SQUARE) p->hash ^= zobrist_nums[SPECIAL][(p->sq_enps & 0x07) + ENPS_NUM];
    p->hash ^= zobrist_nums[SPECIAL][COL_NUM];
    p->sq_enps = NO_SQUARE;
    p->drule_cnt = 0;

    ++p->ply;
    p->col ^= 1;
    return;
}

int play_move(Position *p, char *move){

    uint16_t moves[256];
    int n = generate_moves(moves, p, GEN_ALL, NULL);

    for(int i = 0; i < n; ++i){
        char mv[8];
        move_to_str(moves[i], mv);
        if(!strcmp(move, mv)) return make_move(moves[i], p);
    }

    return 0;
}

int is_pseudolegal(Position *p, uint16_t move){ 

    if(FLAG(move) == CS_KING){

        if(is_attacked(ctz(p->pieces[KING][p->col]), OTHER(p->col), p)) return 0;

        if(p->col == WHITE && (p->cstl & KING_WHITE)){
            if(FROM(move) != 4 || FROM(move) != 6) return 0;       
            return ((p->occ[ALL] & cstl_king[WHITE]) == 0ULL) 
                && (!is_attacked(5, BLACK, p) & !is_attacked(6, BLACK, p));
        }

        else if (p->col == BLACK &&  p->cstl & KING_BLACK){
            if(FROM(move) != 60 || FROM(move) != 62) return 0;
            return ((p->occ[ALL] & cstl_king[BLACK]) == 0ULL) 
                && (!is_attacked(61, WHITE, p) & !is_attacked(62, WHITE, p));
        }
        return 0;   
    }
    else if(FLAG(move) == CS_QUEEN){

        if(is_attacked(ctz(p->pieces[KING][p->col]), OTHER(p->col), p)) return 0;

        if(p->col == WHITE && (p->cstl & QUEEN_WHITE)){
            if(FROM(move) != 60 || FROM(move) != 58) return 0;
            return ((p->occ[ALL] & cstl_queen[WHITE]) == 0ULL) 
                && (!is_attacked(2, BLACK, p) & !is_attacked(3, BLACK, p));
        }

        else if (p->col == BLACK && p->cstl & QUEEN_BLACK){
            if(FROM(move) != 60 || FROM(move) != 62) return 0;
            return ((p->occ[ALL] & cstl_queen[BLACK]) == 0ULL) 
                && (!is_attacked(58, WHITE, p) & !is_attacked(59, WHITE, p));
        }
        return 0;   
    }
    else{

        int pc = TYPE(p->piece_at[FROM(move)]);
        if(pc == EMPTY || p->col != COLOR(p->piece_at[FROM(move)])) return 0;
        
        uint64_t pcm = (1ULL << FROM(move)), pct = (1ULL << TO(move)), pcf = (1ULL << FROM(move));
        if(pct & p->occ[p->col]) return 0;

        if(FLAG(move) == DPAWN){
            if(pc != PAWN) return 0;
            if(!(pcf & (p->col == BLACK ? 0x00FF000000000000ULL : 0x000000000000FF00))) return 0;
            if((p->col == BLACK ? pcf >> 8 : pcf << 8) & p->occ[ALL]) return 0;
        } 

        if((FLAG(move) == ENPS)){
            
            if(pc != PAWN) return 0;
            if(p->sq_enps == NO_SQUARE) return 0;
            if(TO(move) != p->sq_enps) return 0;

            return ((1ULL << (p->sq_enps)) & pc_mask[p->col][FROM(move)]) && 1;
        }

        if((FLAG(move) & CAPTURE) && !(pct & p->occ[OTHER(p->col)])) return 0; 
        if((!(FLAG(move) & CAPTURE) && (pct & p->occ[OTHER(p->col)]))) return 0; 

        if((FLAG(move) & PROMOTION)){
            if(pc != PAWN) return 0;
            if(!(pct & (p->col == BLACK ? 0x00000000000000FFULL : 0xFF00000000000000ULL))) return 0;
        }
        else if((pc == PAWN) && (pct & (p->col == BLACK ? 0x00000000000000FFULL : 0xFF00000000000000ULL))) return 0;

        switch (pc){
            case PAWN:
                if(FLAG(move) == DPAWN) pcm = p->col == BLACK ? pcm >> 16 : pcm << 16;
                else if(FLAG(move) & CAPTURE) pcm = pc_mask[p->col][FROM(move)];
                else pcm = p->col == BLACK ? pcm >> 8 : pcm << 8;
                break;
            case KNIGHT:
                pcm = knight_masks[FROM(move)];
                break;
            case BISHOP:
                pcm = bishop_tbl[FROM(move)].table[PEXT(p->occ[ALL], bishop_tbl[FROM(move)].mask)];
                break;
            case ROOK:
                pcm = rook_tbl[FROM(move)].table[PEXT(p->occ[ALL], rook_tbl[FROM(move)].mask)];
                break;
            case QUEEN:
                pcm = rook_tbl[FROM(move)].table[PEXT(p->occ[ALL], rook_tbl[FROM(move)].mask)] | bishop_tbl[FROM(move)].table[PEXT(p->occ[ALL], bishop_tbl[FROM(move)].mask)];
                break;
            case KING:
                pcm = king_masks[FROM(move)];
                break;
            default:
                return 0;
        }

        return (pct & pcm) && 1;

    }

}

int is_legal(Position *p, uint16_t move){
    
    if(!is_pseudolegal(p, move)) return 0;
    int res = make_move(move, p);
    if(res) unmake_move(p);
    return res;

}

uint16_t see_val[] = {0, 100, 250, 300, 500, 900, 20000, 0};

#define ALL_PCS(p, t) (p->pieces[t][WHITE] | p->pieces[t][BLACK])

int see_ge(Position *p, uint16_t m, int lmt){

    int swap;
    
    if ((swap = see_val[TYPE(p->piece_at[TO(m)])] - lmt) < 0) return 0;
    if ((swap = see_val[TYPE(p->piece_at[FROM(m)])] - swap) <= 0) return 1;

    int t = p->col, res = 1;
    uint64_t occ = p->occ[ALL] ^ (1ULL << FROM(m)) ^ (1ULL << TO(m)),
             att = attackers(TO(m), WHITE, p) | attackers(TO(m), BLACK, p),
             stm_att, bb;

    while (1){
        t = OTHER(t);
        att &= occ;

        if(!(stm_att = att & p->occ[t])) break;
        res ^= 1;

        if((bb = stm_att & ALL_PCS(p, PAWN))){
            if ((swap = see_val[PAWN] - swap) < res) break;
            occ ^= bb & -bb;
            att |= (BISHOP_ATT(TO(m), occ) & (ALL_PCS(p, BISHOP) | ALL_PCS(p, QUEEN)))
                 | (ROOK_ATT(TO(m), occ)   & (ALL_PCS(p, ROOK)   | ALL_PCS(p, QUEEN)));
        }
        else if((bb = stm_att & ALL_PCS(p, KNIGHT))){
            if ((swap = see_val[KNIGHT] - swap) < res) break;
            occ ^= bb & -bb;
            att |= (BISHOP_ATT(TO(m), occ) & (ALL_PCS(p, BISHOP) | ALL_PCS(p, QUEEN)))
                | (ROOK_ATT(TO(m), occ)   & (ALL_PCS(p, ROOK)   | ALL_PCS(p, QUEEN)));
        }
        else if((bb = stm_att & ALL_PCS(p, BISHOP))){
            if ((swap = see_val[BISHOP] - swap) < res) break;
            occ ^= bb & -bb;
            att |= (BISHOP_ATT(TO(m), occ) & (ALL_PCS(p, BISHOP) | ALL_PCS(p, QUEEN)))
                | (ROOK_ATT(TO(m), occ)   & (ALL_PCS(p, ROOK)   | ALL_PCS(p, QUEEN)));
        }
        else if ((bb = stm_att & ALL_PCS(p, ROOK))){
            if ((swap = see_val[ROOK] - swap) < res) break;
            occ ^= bb & -bb;
            att |= (BISHOP_ATT(TO(m), occ) & (ALL_PCS(p, BISHOP) | ALL_PCS(p, QUEEN)))
                 | (ROOK_ATT(TO(m), occ)   & (ALL_PCS(p, ROOK)   | ALL_PCS(p, QUEEN)));
        }
        else if ((bb = stm_att & ALL_PCS(p, QUEEN))){
            swap = see_val[QUEEN] - swap;
            occ ^= bb & -bb;
            att |= (BISHOP_ATT(TO(m), occ) & (ALL_PCS(p, BISHOP) | ALL_PCS(p, QUEEN)))
                 | (ROOK_ATT(TO(m), occ)   & (ALL_PCS(p, ROOK)   | ALL_PCS(p, QUEEN)));
        }
        else return (att & ~p->occ[t]) ? res ^ 1 : res;
    }

    return res;
}
