#include "huffman.h"
#include "binary_tree.h"
#include "heap.h"
#include "symbol.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void state_init(state_t *state) {
	memset(state->freq, 0, sizeof(state->freq));
	state->root = NULL;
	state->heap_size = 0;
	memset(state->heap, 0, sizeof(state->heap));
	memset(state->prefix_code_table, 0, sizeof(state->prefix_code_table));
}

int huffman_build_frequencies(char *filepath, state_t *state) {
	FILE *fptr = fopen(filepath, "rb");
	if (!fptr) {
		perror("fopen");
		return 1;
	}

	int ch;
	while ((ch = fgetc(fptr)) != EOF) {
		state->freq[(unsigned char)ch]++;
	}

	fclose(fptr);
	return 0;
}

static void build_heap(state_t *state) {
	for (int i = 0; i < HUFFMAN_SYMBOL_COUNT; i++) {
		tree_node_t *node =
			create_node((symbol_t){.ch = (char)i, .freq = state->freq[i]});
		heap_insert(state->heap, &state->heap_size, node);
	}
}

void huffman_build_tree(state_t *state) {
	build_heap(state);

	while (state->heap_size > 1) {
		tree_node_t *left = heap_pop(state->heap, &state->heap_size);
		tree_node_t *right = heap_pop(state->heap, &state->heap_size);

		tree_node_t *parent = create_node(
			(symbol_t){.ch = '\0', .freq = left->val.freq + right->val.freq});
		parent->left = left;
		parent->right = right;

		heap_insert(state->heap, &state->heap_size, parent);
	}

	state->root = state->heap[0];
}

static void assign_prefix_codes(tree_node_t *node, int code, state_t *state) {
	if (!node)
		return;

	if (!node->left && !node->right) {
		state->prefix_code_table[node->val.ch] = code;
		return;
	}

	assign_prefix_codes(node->left, (code << 1), state);
	assign_prefix_codes(node->right, (code << 1) | 1, state);
}

void huffman_build_prefix_codes(state_t *state) {
	assign_prefix_codes(state->root, 0, state);
}

static void write_bit(bit_writer *writer, unsigned bit) {
	writer->byte = (writer->byte << 1) | (bit & 1);
	writer->bits_used++;

	if (writer->bits_used == 8) {
		// Add error handling for fwrite
		fwrite(&writer->byte, 1, 1, writer->fptr);
		writer->bits_used = 0;
		writer->byte = 0;
	}
}

static void finish_writer(bit_writer *writer) {
	if (writer->bits_used > 0) {
		writer->byte <<= (8 - writer->bits_used);
		fwrite(&writer->byte, 1, 1, writer->fptr);
		writer->bits_used = 0;
		writer->byte = 0;
	}
}

static void write_int(bit_writer *writer, uint32_t value) {
	int bits = 32 - __builtin_clz(value);
	for (int i = bits - 1; i >= 0; i--) {
		write_bit(writer, (value >> i) & 1);
	}
}

static void write_byte(bit_writer *writer, uint8_t value) {
	for (int i = 7; i >= 0; i--) {
		write_bit(writer, (value >> i) & 1);
	}
}

// HEADER_LEN CHAR_CODE_LEN CHAR_CODE ...
void write_header(bit_writer *writer, state_t *state) {
	uint32_t length =
		8 * 128; // 128 symbols, withe 8 bits each for their code lengths
	for (int i = 0; i < HUFFMAN_SYMBOL_COUNT; i++) {
		length += 32 - __builtin_clz(state->prefix_code_table[i]);
	}

	write_int(writer, length);

	for (int i = 0; i < HUFFMAN_SYMBOL_COUNT; i++) {
		write_byte(writer, 32 - __builtin_clz(state->prefix_code_table[i]));
		write_int(writer, state->prefix_code_table[i]);
	}
}

// TODO: Should include the length of content first as padding might be needed
// at the end of the file.
static void write_content(bit_writer *writer, char *filepath, state_t *state) {
	FILE *fptr = fopen(filepath, "rb");
	if (!fptr) {
		perror("fopen");
		return;
	}

	int ch;
	while ((ch = fgetc(fptr)) != EOF) {
		write_int(writer, state->prefix_code_table[ch]);
	}

	fclose(fptr);
}

void huffman_write_compressed_file(char *input_filepath, char *output_filepath,
								   state_t *state) {
	FILE *fptr = fopen(output_filepath, "wb");
	if (!fptr) {
		perror("fopen");
		return;
	}

	bit_writer *writer = malloc(sizeof(bit_writer));
	writer->bits_used = 0;
	writer->byte = 0;
	writer->fptr = fptr;

	write_header(writer, state);
	write_content(writer, input_filepath, state);

	finish_writer(writer);

	free(writer);
	fclose(fptr);
}
