#ifndef HUFFMAN_H
#define HUFFMAN_H

#include "binary_tree.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define HUFFMAN_SYMBOL_COUNT 256

typedef struct {
	size_t freq[HUFFMAN_SYMBOL_COUNT];

	tree_node_t *root;

	tree_node_t *heap[HUFFMAN_SYMBOL_COUNT];
	size_t heap_size;

	int prefix_code_table[HUFFMAN_SYMBOL_COUNT];
} state_t;

// is this private?
typedef struct {
	int bits_used;
	uint8_t byte;
	FILE *fptr;
} bit_writer;

void state_init(state_t *state);
int huffman_build_frequencies(char *filepath, state_t *state);
void huffman_build_tree(state_t *state);
void huffman_build_prefix_codes(state_t *state);
void huffman_write_compressed_file(char *input_filepath, char *output_filepath,
								   state_t *state);
void write_header(bit_writer *writer, state_t *state);

#endif /* HUFFMAN_H */
