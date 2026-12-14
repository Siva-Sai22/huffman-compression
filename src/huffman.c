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

static void write_tree(bit_writer *writer, tree_node_t *node) {
	if (node->left == NULL && node->left == NULL) {
		write_bit(writer, 1);
		write_byte(writer, node->val.ch);
		return;
	}

	write_bit(writer, 0);
	write_tree(writer, node->left);
	write_tree(writer, node->right);
}

static void write_uint64(bit_writer *writer, uint64_t value) {
	for (int i = 63; i >= 0; i--) {
		write_bit(writer, (value >> i) & 1);
	}
}

// HEADER_LEN TREE
// 0 for non-leaf node, 1 for leaf node
// 8 bit code for each char
// Total = 8*256 + 256 + 255 (N-1 internal nodes) = 2559 = 12 bits
void write_header(bit_writer *writer, state_t *state) {
	uint32_t length = 2559;
	write_int(writer, length);
	write_tree(writer, state->root);
}

// End can contain padding
// 64 bits of length
static void write_content(bit_writer *writer, char *filepath, state_t *state) {
	FILE *fptr = fopen(filepath, "rb");
	if (!fptr) {
		perror("fopen");
		return;
	}

	uint64_t length = 0;
	int ch;
	while ((ch = fgetc(fptr)) != EOF) {
		length += 32 - __builtin_clz(state->prefix_code_table[ch]);
	}
	write_uint64(writer, length);

	fseek(fptr, 0, SEEK_SET);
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
