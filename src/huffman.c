#include "huffman.h"
#include "binary_tree.h"
#include "heap.h"
#include "symbol.h"
#include <string.h>

void state_init(state_t *state) {
	memset(state->freq, 0, sizeof(state->freq));
	state->root = NULL;
	state->heap_size = 0;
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
		if (state->freq[i] > 0) {
			tree_node_t *node =
				create_node((symbol_t){.ch = (char)i, .freq = state->freq[i]});
			heap_insert(state->heap, &state->heap_size, node);
		}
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
