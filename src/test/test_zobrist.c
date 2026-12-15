#include "../moves.h"
#include "../zobrist.h"

int main(){

    init_zobrist();
    init_masks();

    Position *p = parse_FEN("r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
    write_FEN(p, stdout);


    printf("%lx\n", p->hash);
    printf("%lx\n", hash_pos(p->piece_at, p->sq_enps, p->cstl, p->col));

    make_move(MOVE(8, 24, DPAWN), p);
    write_FEN(p, stdout);
    printf("%lx\n", p->hash);
    printf("%lx\n", hash_pos(p->piece_at, p->sq_enps, p->cstl, p->col));

    make_move(MOVE(25, 16, ENPS), p);
    write_FEN(p, stdout);
    printf("%lx\n", p->hash);
    printf("%lx\n", hash_pos(p->piece_at, p->sq_enps, p->cstl, p->col));

    make_move(MOVE(0, 0, CS_KING), p);
    write_FEN(p, stdout);
    printf("%lx\n", p->hash);
    printf("%lx\n", hash_pos(p->piece_at, p->sq_enps, p->cstl, p->col));

    make_move(MOVE(0, 0, CS_QUEEN), p);
    write_FEN(p, stdout);
    printf("%lx\n", p->hash);
    printf("%lx\n", hash_pos(p->piece_at, p->sq_enps, p->cstl, p->col));

    make_move(MOVE(12, 40, CAP), p);
    write_FEN(p, stdout);
    printf("%lx\n", p->hash);
    printf("%lx\n", hash_pos(p->piece_at, p->sq_enps, p->cstl, p->col));

    unmake_move(p);
    write_FEN(p, stdout);
    printf("%lx\n", p->hash);
    printf("%lx\n", hash_pos(p->piece_at, p->sq_enps, p->cstl, p->col));

    unmake_move(p);
    write_FEN(p, stdout);
    printf("%lx\n", p->hash);
    printf("%lx\n", hash_pos(p->piece_at, p->sq_enps, p->cstl, p->col));

    unmake_move(p);
    write_FEN(p, stdout);
    printf("%lx\n", p->hash);
    printf("%lx\n", hash_pos(p->piece_at, p->sq_enps, p->cstl, p->col));

    unmake_move(p);
    write_FEN(p, stdout);
    printf("%lx\n", p->hash);
    printf("%lx\n", hash_pos(p->piece_at, p->sq_enps, p->cstl, p->col));

    make_move_null(p);
    write_FEN(p, stdout);
    printf("%lx\n", p->hash);
    printf("%lx\n", hash_pos(p->piece_at, p->sq_enps, p->cstl, p->col));

    unmake_move_null(p);
    write_FEN(p, stdout);
    printf("%lx\n", p->hash);
    printf("%lx\n", hash_pos(p->piece_at, p->sq_enps, p->cstl, p->col));

    return 0;
}