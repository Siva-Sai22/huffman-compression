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

	// Header length = 8 * 128 (one byte per code length) + 128 * 1
	// (one-bit codes) = 1152 bits. It is written as the 11-bit value
	// 10010000000, followed by the 1152-bit symbol table. Total output is
	// 11 + 1152 = 1163 bits: 145 full bytes plus 3 buffered bits.
	TEST_ASSERT_EQUAL_INT(3, writer.bits_used);
	TEST_ASSERT_EQUAL_HEX8(0x03, writer.byte);

	// Clear the write buffer
	fflush(fptr);
	// Put pointer back to the start
	rewind(fptr);

	uint8_t header[256];
	size_t bytes_read = fread(header, 1, sizeof(header), fptr);

	TEST_ASSERT_EQUAL_size_t(145, bytes_read);

	// The first 11 bits hold the header length: 10010000000 == 1152.
	uint32_t encoded_length = ((uint32_t)header[0] << 3) | (header[1] >> 5);
	TEST_ASSERT_EQUAL_UINT32(1152, encoded_length);

	// After the length, every 8 symbols produce 8 * (8 + 1) = 72 bits, so
	// the symbol table repeats the same 9-byte pattern.
	static const uint8_t pattern[9] = {0x30, 0x18, 0x0C, 0x06, 0x03,
									   0x01, 0x80, 0xC0, 0x60};
	TEST_ASSERT_EQUAL_HEX8(0x90, header[0]);
	TEST_ASSERT_EQUAL_HEX8(0x00, header[1]);
	for (size_t i = 2; i < bytes_read; i++) {
		TEST_ASSERT_EQUAL_HEX8(pattern[(i - 2) % sizeof(pattern)], header[i]);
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
