#ifndef HEAP
#define HEAP

#include "binary_tree.h"
#include <stddef.h>

void heapify_down(tree_node_t **arr, int ind, size_t size);
void heapify_up(tree_node_t **arr, int ind, size_t size);
tree_node_t *heap_pop(tree_node_t **arr, size_t *size);
void heap_insert(tree_node_t **arr, size_t *size, tree_node_t *val);

#endif /* HEAP */
