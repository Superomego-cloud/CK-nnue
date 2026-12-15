#include "../moves.h"
#include "../zobrist.h"

int main(){

    Position *p = gen_pos();
    write_FEN(p, stdout);

    init_zobrist();
    init_masks();

    make_move(MOVE(12, 28, DPAWN), p);
    write_FEN(p, stdout);

    make_move(MOVE(50, 34, DPAWN), p);
    write_FEN(p, stdout);

    make_move(MOVE(6, 21, QUIET), p);
    write_FEN(p, stdout);

}