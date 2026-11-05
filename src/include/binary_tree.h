#ifndef BINARY_TREE
#define BINARY_TREE

#include "symbol.h"

typedef struct tree_node_t {
	symbol_t val;
	struct tree_node_t *left;
	struct tree_node_t *right;
} tree_node_t;

tree_node_t *create_node(symbol_t data);
void free_node(tree_node_t *node);

#endif /* BINARY_TREE */
