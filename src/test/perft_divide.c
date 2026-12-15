#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "../moves.h"

Position *board;

uint64_t Perft(int depth){

	uint64_t nodes = 0;
	uint16_t move_list[256];
	int n_moves;

	if (depth == 0) return 1ULL;

	n_moves = generate_moves(move_list, board, GEN_ALL, NULL);

	for (int i = 0; i < n_moves; i++) {
		if(make_move(move_list[i], board)){
			nodes += Perft(depth - 1);
			unmake_move(board);
		}
	}

	return nodes;
}

uint64_t Perft_div(int depth){

	uint16_t move_list[256];
	int n_moves;

	if (depth == 0) return 1ULL;

	n_moves = generate_moves(move_list, board, GEN_ALL, NULL);

	for (int i = 0; i < n_moves; i++) {
		if(make_move(move_list[i], board)){
			char move[5];

			move[0] = (move_list[i] & 0x07) + 'a';
			move[1] = ((move_list[i] >> 3) & 0x07) + '1';
			move[2] = ((move_list[i] >> 6) & 0x07) + 'a';
			move[3] = ((move_list[i] >> 9) & 0x07) + '1';
			move[4] = '\0';

			printf("Move: %s; Perft: %lu.\n", move, Perft(depth-1));
			unmake_move(board);
		}
	}

}

int main(int argc, char* argv[]){

	init_masks();

	if(argc < 2){
		fprintf(stderr, "Too few arguments\n");
		return -1;
	}
	else if (argc > 3){
		fprintf(stderr, "Too many arguments\n");
		return -1;
	}

	int dpt;

	if(argc == 2){

		board = parse_FEN("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");

		if(board == NULL){
			fprintf(stderr, "FEN is not valid\n");
			return -1;
		}

		for(char *c = argv[1]; *c; ++c){
			if(*c > '9' || *c < '0'){
				fprintf(stderr, "Value is not a valid digit\n");
				return -1;
			}
		}

		dpt = atoi(argv[1]);
	}
	else{
		board = parse_FEN(argv[1]);
		if(board == NULL){
			fprintf(stderr, "FEN is not valid\n");
			return -1;
		}
		for(char *c = argv[2]; *c; ++c){
			if(*c > '9' || *c < '0'){
				fprintf(stderr, "Value is not a valid digit\n");
				return -1;
			}
		}
		dpt = atoi(argv[2]);

	}

	if(dpt < 1){
		fprintf(stderr, "Depth is not valid\n");
		return -1;
	}

	Perft_div(dpt);
	return 0;

}