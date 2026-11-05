#include "binary_tree.h"
#include <stdio.h>
#include <stdlib.h>

tree_node_t *create_node(symbol_t data) {
	tree_node_t *node = (tree_node_t *)malloc(sizeof(tree_node_t));
	if (!node) {
		perror("malloc");
		return NULL;
	}

	node->val = data;
	node->left = NULL;
	node->right = NULL;

	return node;
}

void free_node(tree_node_t *node) {
	if (!node) {
		return;
	}

	free_node(node->left);
	free_node(node->right);
	free(node);
}
