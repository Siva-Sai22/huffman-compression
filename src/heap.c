#include "heap.h"
#include "binary_tree.h"
#include <stddef.h>

void heapify_down(tree_node_t **arr, int ind, size_t size) {
	while (ind < size) {
		int l = 2 * ind + 1, r = 2 * ind + 2;
		int mi = ind;

		if (l < size && arr[mi]->val.freq > arr[l]->val.freq) {
			mi = l;
		}
		if (r < size && arr[mi]->val.freq > arr[r]->val.freq) {
			mi = r;
		}

		if (arr[mi]->val.ch == arr[ind]->val.ch) {
			break;
		}

		tree_node_t *temp = arr[ind];
		arr[ind] = arr[mi];
		arr[mi] = temp;

		ind = mi;
	}
}

void heapify_up(tree_node_t **arr, int ind, size_t size) {
	while (ind > 0) {
		int p = (ind + 1) / 2 - 1;
		if (p >= 0 && arr[p]->val.freq > arr[ind]->val.freq) {
			tree_node_t *temp = arr[ind];
			arr[ind] = arr[p];
			arr[p] = temp;

			ind = p;
		} else {
			break;
		}
	}
}

tree_node_t *heap_pop(tree_node_t **arr, size_t *size) {
	tree_node_t *val = arr[0];

	arr[0] = arr[*(size)-1];
	(*size)--;
	heapify_down(arr, 0, *size);

	return val;
}

void heap_insert(tree_node_t **arr, size_t *size, tree_node_t *val) {
	arr[*size] = val;
	(*size)++;
	heapify_up(arr, *size - 1, *size);
}
