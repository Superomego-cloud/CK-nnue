cmake_minimum_required(VERSION 3.25)

project(check_kerr C ASM)

add_executable(perft)
set_target_properties(perft PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/../bin/vnni/test/)

target_sources(
	perft
	PRIVATE
		src/board.c
		src/nnue_eval.c
		src/mask_gen.c
		src/moves.c
		src/search.c
		src/zobrist.c
		src/nnue-vnni.s
		src/test/perft.c
)

target_compile_options(perft PRIVATE -O3 -march=alderlake -mbmi2 -fPIE -mavxvnni -mno-avx512f)
target_link_libraries(perft m)

add_executable(perft_divide)
set_target_properties(perft_divide PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/../bin/vnni/test/)

target_sources(
	perft_divide
	PRIVATE
		src/board.c
		src/nnue_eval.c
		src/mask_gen.c
		src/moves.c
		src/search.c
		src/zobrist.c
		src/nnue-vnni.s
		src/test/perft_divide.c
)

target_compile_options(perft_divide PRIVATE -O3 -march=alderlake -mbmi2 -fPIE -mavxvnni -mno-avx512f)
target_link_libraries(perft_divide m)

add_executable(test_fen)
set_target_properties(test_fen PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/../bin/vnni/test/)

target_sources(
	test_fen
	PRIVATE
		src/board.c
		src/nnue_eval.c
		src/mask_gen.c
		src/moves.c
		src/search.c
		src/zobrist.c
		src/nnue-vnni.s
		src/test/test_fen.c
)

target_compile_options(test_fen PRIVATE -O3 -march=alderlake -mbmi2 -fPIE -mavxvnni -mno-avx512f)
target_link_libraries(test_fen m)

add_executable(test_zobrist)
set_target_properties(test_zobrist PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/../bin/vnni/test/)

target_sources(
	test_zobrist
	PRIVATE
		src/board.c
		src/nnue_eval.c
		src/mask_gen.c
		src/moves.c
		src/search.c
		src/zobrist.c
		src/nnue-vnni.s
		src/test/test_zobrist.c
)

target_compile_options(test_zobrist PRIVATE -O3 -march=alderlake -mbmi2 -fPIE -mavxvnni -mno-avx512f)
target_link_libraries(test_zobrist m)

add_executable(test_eval)
set_target_properties(test_eval PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/../bin/vnni/test/)

target_sources(
	test_eval
	PRIVATE
		src/board.c
		src/nnue_eval.c
		src/mask_gen.c
		src/moves.c
		src/search.c
		src/zobrist.c
		src/nnue-vnni.s
		src/test/test_eval.c
)

target_compile_options(test_eval PRIVATE -g -O0 -Wall -Wextra -mbmi2 -fPIE)
target_link_libraries(test_eval m)

add_executable(test_qsearch)
set_target_properties(test_qsearch PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/../bin/vnni/test/)

target_sources(
	test_qsearch
	PRIVATE
		src/board.c
		src/nnue_eval.c
		src/mask_gen.c
		src/moves.c
		src/search.c
		src/zobrist.c
		src/nnue-vnni.s
		src/test/test_qsearch.c
)

target_compile_options(test_qsearch PRIVATE -O3 -march=alderlake -mbmi2 -fPIE -mavxvnni -mno-avx512f)
target_link_libraries(test_qsearch m)

add_executable(test_search)
set_target_properties(test_search PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/../bin/vnni/test/)

target_sources(
	test_search
	PRIVATE
		src/board.c
		src/nnue_eval.c
		src/mask_gen.c
		src/moves.c
		src/search.c
		src/zobrist.c
		src/nnue-vnni.s
		src/test/test_search.c
)

target_compile_options(test_search PRIVATE -O3 -march=alderlake -mbmi2 -fPIE -mavxvnni -mno-avx512f)
target_link_libraries(test_search m)

add_executable(test_search_root)
set_target_properties(test_search_root PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/../bin/vnni/test/)

target_sources(
	test_search_root
	PRIVATE
		src/board.c
		src/nnue_eval.c
		src/mask_gen.c
		src/moves.c
		src/search.c
		src/zobrist.c
		src/nnue-vnni.s
		src/test/test_search_root.c
)

target_compile_options(test_search_root PRIVATE -O3 -march=alderlake -mbmi2 -fPIE -mavxvnni -mno-avx512f)
target_link_libraries(test_search_root m)

add_executable(test_see)
set_target_properties(test_see PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/../bin/vnni/test/)

target_sources(
	test_see
	PRIVATE
		src/board.c
		src/nnue_eval.c
		src/mask_gen.c
		src/moves.c
		src/search.c
		src/zobrist.c
		src/nnue-vnni.s
		src/test/test_see.c
)

target_compile_options(test_see PRIVATE -O3 -march=alderlake -mbmi2 -fPIE -mavxvnni -mno-avx512f)
target_link_libraries(test_see m)

add_executable(uci_main)
set_target_properties(uci_main PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/../bin/vnni/)

target_sources(
	uci_main
	PRIVATE
		src/board.c
		src/nnue_eval.c
		src/mask_gen.c
		src/moves.c
		src/search.c
		src/zobrist.c
		src/nnue-vnni.s
		src/uci_main.c
)

target_compile_options(uci_main PRIVATE -O3 -march=alderlake -mbmi2 -fPIE -mavxvnni -mno-avx512f)
target_link_libraries(uci_main m)

