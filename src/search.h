#ifndef SEARCH_H
#define SEARCH_H

#include <stdint.h>
#include "board.h"
#include "zobrist.h"

#define MAX_PLY 128

int16_t qsearch(Position *p, int16_t alpha, int16_t beta, int ply);
Search_result search(Position *p, int depth, int16_t alpha, int16_t beta, int ply, int is_null);

void init_search();
void clear_search();

typedef struct s{
    int depth;
    int64_t nodes;
    int64_t ms_soft;
    int64_t ms_hard;
}search_params;

int can_start();
void start_search(Position *p, const search_params *sp);
void stop_search();
void wait_search();
void unblock_search();

void uci_search(Position *p, int depth, int ms_soft);
int poll_timer();

#endif