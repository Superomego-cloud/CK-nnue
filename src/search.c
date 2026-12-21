#include "moves.h"
#include "nnue_eval.h"
#include "search.h"

#include <time.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

#include <pthread.h>
#include <stdatomic.h>

#define TTABLE_SIZE_DEFAULT 256
Zobrist *t_table = NULL;

static inline int16_t tt_score_w(int16_t score, int ply){
    if(score <= MATE_THR) return score - ply;
    else if(score >= -MATE_THR) return score + ply;
    return score;
}

static inline int16_t tt_score_r(int16_t score, int ply){
    if(score <= MATE_THR) return score + ply;
    else if(score >= -MATE_THR) return score - ply;
    return score;
}

uint64_t node_count;
uint64_t nodes_since_check;

uint16_t killers[MAX_PLY][2];
int32_t history[2][64][64];
int8_t reduct_factor[64][64];
int8_t lmp_factor[2][64];

void init_search(){

    init_zobrist();
    init_masks();
    init_eval();

    for(int i = 1; i < 64; ++i){
        for(int j = 1; j < 64; ++j) reduct_factor[i][j] = (int8_t) (0.99 + log((double)i) * log((double)j)/3.14);
    }

    for(int i = 0; i < 64; ++i){
        lmp_factor[1][i] = (3 + i*i);
        lmp_factor[0][i] = (3 + i*i)/2;
    }

    t_table = create_ttable(TTABLE_SIZE_DEFAULT);
    memset(killers, 0, sizeof(killers));
    memset(history, 0, sizeof(history));
};

void clear_search(){
    if(t_table) destroy_ttable(t_table);
    t_table = create_ttable(TTABLE_SIZE_DEFAULT);
    memset(killers, 0, sizeof(killers));
    memset(history, 0, sizeof(history));
}

static struct{

    pthread_t handle;
    int can_join;
    atomic_int stop;
    atomic_int running;

    int32_t depth;
    int32_t ms_soft;
    int32_t ms_hard;
    int32_t nodes;
    Position *p;

} search_state;

int can_start(){
    return !search_state.can_join;
};

void *start_thread(void *unused){
    uci_search(search_state.p, search_state.depth, search_state.ms_soft);
}

void start_search(Position *p, const search_params *sp){

    if(search_state.can_join) pthread_join(search_state.handle, NULL);

    search_state.stop = 0;
    search_state.running = 0;
    search_state.can_join = 0;

    search_state.depth = sp->depth;
    search_state.ms_soft = sp->ms_soft;
    search_state.ms_hard = sp->ms_hard;
    search_state.nodes = sp->nodes;
    search_state.p = p;

    if(!pthread_create(&search_state.handle, NULL, start_thread, NULL)){
        search_state.can_join = 1;
        search_state.stop = 0;
        search_state.running = 1;
    }

};


void stop_search(){

    if(!search_state.can_join){
        fprintf(stderr, "There is no search thread running!\n");
        return;
    }
    search_state.stop = 1;
};

void wait_search(){
    if(!search_state.can_join){
        fprintf(stderr, "There is no search thread running!\n");
        return;
    }
    pthread_join(search_state.handle, NULL);

};

void unblock_search(){
    search_state.ms_hard = -1;
    search_state.nodes = 0;
    search_state.can_join = 0;
    search_state.running = 0;
    search_state.stop = 0;
};

struct timespec start;

int64_t check_stop(){

    nodes_since_check = 0;

    if(search_state.ms_hard >= 0){
        
        struct timespec curr;
    
        clock_gettime(CLOCK_MONOTONIC, &curr);
        int64_t ret = (curr.tv_sec - start.tv_sec)*1000 + (curr.tv_nsec - start.tv_nsec)/1000000;
        if(ret >= search_state.ms_hard) stop_search();
        return ret;
    }
    else if((search_state.nodes > 0)){
        if(node_count > search_state.nodes) stop_search();
    } 
    return 0;

}

static inline int32_t CLAMP(int32_t score, int32_t min, int32_t max){
    return (score > max ? max : (score < min ? min : score));
}

#define MAX_HIST 64000
static inline void update_hist(int color, uint16_t move, int32_t bonus){
    bonus = CLAMP(bonus, -MAX_HIST, MAX_HIST);
    history[color][FROM(move)][TO(move)] += bonus - (int32_t)(((int64_t) history[color][FROM(move)][TO(move)] * abs(bonus)) / MAX_HIST);
}

#define TT_MOVE_SCORE 100000000
#define SC_CAPTURE 1000000
#define KILLERS_0 200000
#define KILLERS_1 100000

static const int32_t values[8] = {0, 100, 250, 300, 500, 900, 1000, 0};

void score_moves(Position *p, uint16_t *moves, int32_t *score, int cnt, int ply, uint16_t tt_move){

    for(int i = 0; i < cnt; ++i){

        uint16_t mv = moves[i];

        if(mv == tt_move) score[i] = TT_MOVE_SCORE;
        else if(FLAG(mv) & CAPTURE){
            // SECTION_MVV_LVA
            int lva = TYPE(p->piece_at[FROM(mv)]), 
                mvv = FLAG(mv) == ENPS ? PAWN : TYPE(p->piece_at[TO(mv)]);
            score[i] = values[mvv]*10000 + (1000 - values[lva]);
            if(FLAG(mv) == CAP)  score[i] += see_ge(p, mv, 0) ? 0 : -10000000;             
            else if(FLAG(mv) & PROMOTION) score[i] += (FLAG(mv) == PROM_CQ ? 8000000 : -1000000);
        }
        else if(FLAG(mv) & PROMOTION){
            score[i] = (FLAG(mv) == PROM_Q ? 800*10000 : -1000000);
        }
        
        else if(mv == killers[ply][0]) score[i] = KILLERS_0;
        else if(mv == killers[ply][1]) score[i] = KILLERS_1; 
        else score[i] = history[p->col][FROM(mv)][TO(mv)];
    }
}

#define CONTEMPT 2

int16_t qsearch(Position *p, int16_t alpha, int16_t beta, int ply){

    ++node_count; ++nodes_since_check;
    if(nodes_since_check > 2047) check_stop();  

    if(ply >= MAX_PLY) return eval(p);
    if(search_state.stop) return 0;

    int seen = 0, cont = 2 + CONTEMPT * (p->phase > 24 ? 24 : p->phase);

    // SECTION_DRAW_CHECK
    for(uint32_t i = 4; (i <= p->drule_cnt) && i <= p->ply; i += 2){
        if(p->hash_hist[p->ply - i] == p->hash){
            if(i <= ply || (++seen == 2)) return (ply % 2 ? cont : -cont); 
        }
    }
    if(p->drule_cnt >= 100) return (ply % 2 ? cont : -cont);

    int16_t best = -INF, legal = 0;
    int chk = in_check(p);

    // SECTION_QSEARCH_END
    if(!chk){
        legal = 1;
        best = eval(p);
        if(best >= beta) return best;
        if(best > alpha) alpha = best;
    }

    uint16_t moves[256]; 
    int32_t score[256];
    
    int mc = generate_moves(moves, p, (chk ? GEN_ALL : GEN_CAP), NULL);   
    score_moves(p, moves, score, mc, ply, 0);

    for(int i = 0; i < mc; ++i){

        int mxidx = i;
        for(int j = i; j < mc; ++j) if(score[j] > score[mxidx]) mxidx = j;

        uint16_t tmp;
        tmp = moves[i];
        moves[i] = moves[mxidx];
        moves[mxidx] = tmp;
        int32_t stmp;
        stmp = score[i];
        score[i] = score[mxidx];
        score[mxidx] = stmp;       

        if(!chk && !(FLAG(moves[i]) & PROMOTION) && (FLAG(moves[i]) != ENPS) && !see_ge(p, moves[i], 0)) continue;

        if(!make_move(moves[i], p)) continue;
        legal = 1;

        int16_t pos = qsearch(p, -beta, -alpha, ply + 1);
        unmake_move(p);

        if(search_state.stop) return best;
        pos = -pos;

        if(pos > best){
            best = pos;
            if(best > alpha) alpha = best;
        }
        if(best >= beta) return best;
    
    }

    if(chk && !legal) best = MATED + ply;
    if(p->drule_cnt >= 100) return (ply % 2 ? cont : -cont);
    
    return best;

}

int16_t eval_stack[MAX_PLY + 8];

Search_result search(Position *p, int depth, int16_t alpha, int16_t beta, int ply, int is_null){

    Search_result best;
    best.score = -INF;
    best.move = 0;
    best.flag = EXACT;
    best.depth = depth;

    if(ply >= MAX_PLY - 2){
        best.score = eval(p);
        return best;
    }
    if(search_state.stop) return best;

    int chk = in_check(p), is_pv = (beta - alpha) > 1;
    if(chk) depth++; // SECTION_CHECK_EXTENSION
    best.depth = depth;

    if(depth <= 0){
        best.score = qsearch(p, alpha, beta, ply);
        best.depth = 0;
        return best;
    }

    ++node_count; ++nodes_since_check;
    if(nodes_since_check > 2047) check_stop();  

    // SECTION_DRAW_CHECK
    int cont = 2 + CONTEMPT * (p->phase > 24 ? 24 : p->phase);
    
    if(ply > 0){

        int seen = 0;
        for(uint32_t i = 4; (i <= p->drule_cnt) && i <= p->ply; i += 2){
            if(p->hash_hist[p->ply - i] == p->hash){
                if(i <= ply || (++seen == 2)){
                    best.score = ply % 2 ? cont : -cont; 
                    return best;
                }
            }
        }
        if(search_state.stop){
            best.score = 0;
            return best;
        }
    }
    if(p->drule_cnt >= 100){
        best.score = (ply % 2 ? cont : -cont);
        return best;
    }

    // SECTION_TT_CUTOFF
    uint16_t ttm = 0, qmoves[256];
    Zobrist_entry *tt_h = get_result(t_table, p->hash);
    if(tt_h){
        
        ttm = tt_h->res.move;
        if(!is_pv && tt_h->res.depth >= depth && ply > 0){
            Search_result e = tt_h->res;
            e.score = tt_score_r(e.score, ply);

            if((e.flag == EXACT) ||
               (tt_h->res.flag == LOWER_BOUND && e.score >= beta) || 
               (tt_h->res.flag == UPPER_BOUND && e.score <= alpha)){return e;}

        }

    }

    // FLAGS
    int legal = 0, qmt = 0, mt = 0, improving = 1;

    uint64_t zgzw = !(p->pieces[KNIGHT][p->col] | p->pieces[BISHOP][p->col] | 
            p->pieces[ROOK][p->col]   | p->pieces[QUEEN][p->col]);

    int16_t o_alpha = alpha, stat_eval = chk ? 0 : eval(p);
    
    // eval stack overwrite
    if(chk) eval_stack[ply] = NO_EVAL;
    else eval_stack[ply] = stat_eval;

    // SECTION_IMPROVING_FLAG
    if(chk) improving = 0;
    else if(ply > 1 && eval_stack[ply-2] != NO_EVAL) improving = (eval_stack[ply-2] < stat_eval);
    else if(ply > 3 && eval_stack[ply-4] != NO_EVAL) improving = (eval_stack[ply-4] < stat_eval);

    // SECTION_RFP
    int16_t rfp_margin = 150*depth - (improving ? 100 : 0);
    
    if (!(ttm && (FLAG(ttm) & CAPTURE)) && !chk && !is_pv 
              && depth <= 6 && (stat_eval >= (beta + rfp_margin))
              && abs(beta) < -MATE_THR){
        best.score = (stat_eval + beta)/2;
        return best;
    }

    // SECTION_NMP
    if(!chk && !is_pv && !zgzw && (depth >= 3) && (stat_eval >= beta) 
            && !is_null && abs(beta) < -MATE_THR){
        
        make_move_null(p);
        int nd = depth - 1 - (3 + depth/4);
        nd = nd < 0 ? 0 : nd;

        Search_result pos = search(p, nd, -beta, -beta+1, ply+1, 1);
        unmake_move_null(p);

        if(search_state.stop) return best;

        pos.score = -pos.score;
        if(pos.score >= beta){
            Search_result r = {.move = 0, .score = (pos.score >= (-MATE_THR) ? beta : pos.score), .depth = depth-3, .flag=EXACT};
            return r;
        }
    }

    if(!ttm && depth > 3) --depth; // SECTION_IIR, apparently 
    best.depth = depth;

    // SECTION_TT_SEARCH
    if(tt_h){

        if(ttm && is_pseudolegal(p, ttm)){
            if(make_move(ttm, p)){
                
                Search_result pos;
                legal = 1;
                pos = search(p, depth-1, -beta, -alpha, ply + 1, 0);
                pos.score = -pos.score;

                unmake_move(p);
                
                if(IS_QUIET(ttm)) qmoves[qmt++] = ttm;

                if(search_state.stop) return best;

                if(pos.score > best.score){
                    best.score = pos.score;
                    best.move = ttm;
                    if(best.score > alpha) alpha = best.score;
                }

                if(best.score >= beta){

                    if(IS_QUIET(best.move)){
                        if(killers[ply][0] != best.move){
                            killers[ply][1] = killers[ply][0];
                            killers[ply][0] = best.move;
                        }
            
                        int32_t bonus = 300*depth - 200; 
                        update_hist(p->col, best.move, bonus);
                    }
                    
                    best.flag = LOWER_BOUND;
                    best.score = tt_score_w(best.score, ply);
                    overwrite_result(t_table, p->hash, best); 
                    best.score = tt_score_r(best.score, ply);  
                    return best;
                }

                ++mt;
       
            }
            else ttm = 0;

        }
        else ttm = 0;
        
    }

    uint16_t moves[256];
    int32_t score[256];

    int c_cnt, mc = generate_moves(moves, p, GEN_ALL, &c_cnt);
    score_moves(p, moves, score, mc, ply, ttm);

    for(int i = 0; i < mc; ++i){

        int mxidx = i;
        for(int j = i; j < mc; ++j) if(score[j] > score[mxidx]) mxidx = j;

        uint16_t tmp;
        tmp = moves[i];
        moves[i] = moves[mxidx];
        moves[mxidx] = tmp;
        int32_t stmp;
        stmp = score[i];
        score[i] = score[mxidx];
        score[mxidx] = stmp;
        
        int qt = IS_QUIET(moves[i]);

        if(ttm && moves[i] == ttm) continue;
        if(!make_move(moves[i], p)) continue;

        int gives_check = in_check(p);
        ++mt;

        // SECTION_FP
        if(qt && !gives_check && !chk 
           && alpha < -MATE_THR && best.score > MATE_THR && legal && !is_pv
           && depth <= 4 && (stat_eval + (150*depth - (improving ? 0 : 50))) <= alpha){
            unmake_move(p);
            continue;
        }

        // SECTION_LMP
        if(!is_pv && !chk && legal && depth <= 5 && best.score > MATE_THR 
            && qt && (qmt > lmp_factor[improving][depth]) && !gives_check){
            unmake_move(p);
            continue;
        }

        Search_result pos;

        if(qt) qmoves[qmt++] = moves[i];

        if(!legal){
            legal = 1;
            pos = search(p, depth-1, -beta, -alpha, ply + 1, 0);
            pos.score = -pos.score;
        }
        else{
            
            // SECTION_LMR
            int red = 0, sdepth = depth-1;
            if(depth >= 3 && mt >= 4 && qt && !chk && 
               score[i] != KILLERS_0 && score[i] != KILLERS_1 && !gives_check){
                red = reduct_factor[depth > 63 ? 63 : depth][mt > 63 ? 63 : mt];
            }

            if(improving && red > 0) --red;
            if(is_pv && red > 0) --red;
            
            sdepth -= red;
            if(sdepth < 1 && red) sdepth = 1;

            // SECTION_PVS
            pos = search(p, sdepth, -alpha-1, -alpha, ply + 1, 0);
            pos.score = -pos.score;

            if(pos.score > alpha && red){
                pos = search(p, depth-1, -alpha-1, -alpha, ply + 1, 0);
                pos.score = -pos.score;

            }

            if(pos.score > alpha && pos.score < beta){
                pos = search(p, depth-1, -beta, -alpha, ply + 1, 0);
                pos.score = -pos.score;
            }

        }

        unmake_move(p);

        if(search_state.stop) return best;

        if(pos.score > best.score){
            best.score = pos.score;
            best.move = moves[i];
            if(best.score > alpha) alpha = best.score;
        }

        if(best.score >= beta){

            if(qt){
                // SECTION_KILLER
                if(killers[ply][0] != best.move){
                    killers[ply][1] = killers[ply][0];
                    killers[ply][0] = best.move;
                }
    
                // SECTION_HIST
                int32_t bonus = 300*depth - 200; 
                update_hist(p->col, best.move, bonus);
                for(int j = 0; j < qmt-1; ++j) update_hist(p->col, qmoves[j], -bonus);
            }
            
            best.flag = LOWER_BOUND;
            best.score = tt_score_w(best.score, ply);
            overwrite_result(t_table, p->hash, best); 
            best.score = tt_score_r(best.score, ply);  
            return best;
        }
        
    }

    if(!legal){
        best.score = chk ? MATED + ply : 0;
    }
    else if(best.score <= o_alpha){
        best.flag = UPPER_BOUND;
        best.move = 0;
    }

    Search_result st = best;
    st.score = tt_score_w(best.score, ply);
    if(st.flag == UPPER_BOUND) st.move = 0;
    overwrite_result(t_table, p->hash, st);

    return best;
}

#define MAX_DEPTH 64
void uci_search(Position *p, int depth, int ms_soft){

    int64_t elapsed;
    clock_gettime(CLOCK_MONOTONIC, &start);
    if(depth == -1) depth = MAX_DEPTH;
    
    node_count = 0;
    nodes_since_check = 0;

    memset(killers, 0, sizeof(killers));
    for(int f = 0; f < 64; ++f){
        for(int t = 0; t < 64; ++t){
            history[0][f][t] /= 2;
            history[1][f][t] /= 2;
        }
    }

    Search_result r = {.score = 0, .move = 0};
    uint16_t moves[256];
    int mvc = generate_moves(moves, p, GEN_ALL, NULL);

    for(int i = 0; i < mvc; ++i){
        if(make_move(moves[i], p)){
            r.move = moves[i];
            unmake_move(p);
            break;
        }
    }

    Search_result tmp;

    // SECTION_ITERATIVE_DEEPENING
    for(int i = 0; i <= depth; ++i){
        tmp = search(p, i, -INF, INF, 0, 0);
        if(search_state.stop) break;
        r = tmp;
        r.depth = i;
        if((elapsed = check_stop()) > ms_soft) break; 
    }

    char mv[8];
    move_to_str(r.move, mv);
    printf("info depth %d ", r.depth);

    if(r.score <= MATE_THR) printf("score mate %d ", -(r.score-MATED+1)/2);
    else if(r.score >= -MATE_THR) printf("score mate %d ", (-MATED-r.score + 1)/2);
    else printf("score cp %d ", r.score);

    printf("nodes %lu ", node_count);
    printf("nps %lu\n", (node_count * 1000) / (elapsed ? elapsed : 1));

    printf("bestmove %s\n", mv);
    fflush(stdout);
    return;

}
