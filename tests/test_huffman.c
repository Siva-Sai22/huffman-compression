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
	// TODO: write new test based on the header which contains the tree
}

int main(void) {
	UNITY_BEGIN();
	RUN_TEST(test_frequencies_after_reading_file);
	RUN_TEST(test_tree_building);
	RUN_TEST(test_write_header);
	return UNITY_END();
}
