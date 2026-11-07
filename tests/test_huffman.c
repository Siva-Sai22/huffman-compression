#include "huffman.h"
#include "unity.h"

#include <stddef.h>
#include <stdint.h>

static state_t state;

void setUp(void) {
	state_t state;
	state_init(&state);
}

void tearDown(void) {
	free_node(state.root);
	state.root = NULL;

	state_init(&state);
}

// This will fail because the test file is utf-8
void test_frequencies_after_reading_file(void) {
	huffman_build_frequencies(
		"/home/sivasai/Cooking/scratch/huffman-compression/test.txt", &state);

	TEST_ASSERT_EQUAL_INT(333, state.freq['X']);
	TEST_ASSERT_EQUAL_INT(223000, state.freq['t']);
}

void test_tree_building(void) {
	state.freq['a'] = 33;
	state.freq['b'] = 22;
	state.freq['c'] = 11;

	huffman_build_tree(&state);

	TEST_ASSERT_NOT_NULL(state.root);
	TEST_ASSERT_EQUAL_INT(66, state.root->val.freq);
	TEST_ASSERT_EQUAL_INT(33, state.root->left->val.freq);
	TEST_ASSERT_EQUAL_CHAR('a', state.root->left->val.ch);
	TEST_ASSERT_EQUAL_INT(33, state.root->right->val.freq);
}

void test_write_header(void) {
	// Give every symbol a one-bit code of 1 so the expected bitstream stays
	// easy to follow while still covering all symbols in the table.
	for (int i = 0; i < HUFFMAN_SYMBOL_COUNT; i++) {
		state.prefix_code_table[i] = 1;
	}

	FILE *fptr = tmpfile();
	TEST_ASSERT_NOT_NULL(fptr);

	bit_writer writer = {.bits_used = 0, .byte = 0, .fptr = fptr};
	write_header(&writer, &state);

	// Length = 8 * 128 (code lengths) + 128 * 1 (codes) = 1152, written as
	// the 11-bit value 10010000000. Each symbol then adds a one-bit code
	// length and a one-bit code ("11"), giving 11 + 128 * 2 = 267 bits:
	// 33 full bytes plus 3 bits still buffered in the writer.
	TEST_ASSERT_EQUAL_INT(3, writer.bits_used);
	TEST_ASSERT_EQUAL_HEX8(0x07, writer.byte);

	// Clear the write buffer
	fflush(fptr);
	// Put pointer back to the start
	rewind(fptr);

	uint8_t header[64];
	size_t bytes_read = fread(header, 1, sizeof(header), fptr);

	TEST_ASSERT_EQUAL_size_t(33, bytes_read);
	// The first 8 bytes 10010000
	TEST_ASSERT_EQUAL_HEX8(0x90, header[0]);
	TEST_ASSERT_EQUAL_HEX8(0x1F, header[1]);
	for (size_t i = 2; i < bytes_read; i++) {
		TEST_ASSERT_EQUAL_HEX8(0xFF, header[i]);
	}

	fclose(fptr);
}

int main(void) {
	UNITY_BEGIN();
	RUN_TEST(test_frequencies_after_reading_file);
	RUN_TEST(test_tree_building);
	RUN_TEST(test_write_header);
	return UNITY_END();
}
