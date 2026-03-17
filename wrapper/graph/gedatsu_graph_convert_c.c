#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gedatsu_graph_convert_c.h"
#include "metis.h"

/** 単一メッシュ形式からコネクティビティグラフ形式に変換 */
void gedatsu_convert_simple_mesh_to_connectivity_graph(
  int   n_elem,
  int   n_base,
  int** elem,
  int*  index,
  int*  item)
{
  int i, j;
  for(i = 0; i < n_elem + 1; i++) {
    index[i] = i*n_base;
  }

  for(i = 0; i < n_elem; i++) {
    for(j = 0; j < n_base; j++) {
      item[n_base*i+j] = elem[i][j];
    }
  }
}

/** 単一メッシュ形式から節点グラフ形式に変換 */
void gedatsu_convert_connectivity_graph_to_nodal_graph(
  int   nnode,
  int   n_elem,
  int*  conn_index,
  int*  conn_item,
  int** nodal_index,
  int** nodal_item)
{
  idx_t numflag = 0;

  int ierr = METIS_MeshToNodal(
    &n_elem,
    &nnode,
    conn_index,
    conn_item,
    &numflag,
    nodal_index,
    nodal_item);
}

/** 単一メッシュ形式から計算点グラフ形式に変換 */
void gedatsu_convert_simple_mesh_to_nodal_graph(
  int   n_node,
  int   n_elem,
  int   n_base,
  int** elem,
  int*  n_vertex,
  int** index,
  int** item)
{
  int* c_index = (int*)calloc(n_elem + 1, sizeof(int));
  int* c_item  = (int*)calloc(n_elem * n_base, sizeof(int));

  *n_vertex = n_node;

  gedatsu_convert_simple_mesh_to_connectivity_graph(n_elem, n_base, elem, c_index, c_item);

  gedatsu_convert_connectivity_graph_to_nodal_graph(n_node, n_elem, c_index, c_item, index, item);

  free(c_index);
  free(c_item);
}

/** コネクティビティグラフから単一メッシュ形式に変換 */
void gedatsu_convert_connectivity_graph_to_simple_mesh(
  int    n_vertex,
  int*   index,
  int*   item,
  int*   n_node,
  int*   n_elem,
  int*   n_base,
  int*** elem)
{
  int i, j, jS, jE, n_node_per_elem, max_val;

  *n_elem = n_vertex;
  *n_base = index[1] - index[0];

  /* maxval(item) */
  max_val = 0;
  for(i = 0; i < index[n_vertex]; i++) {
    if(item[i] > max_val) max_val = item[i];
  }
  *n_node = max_val;

  *elem = (int**)calloc(*n_elem, sizeof(int*));
  for(i = 0; i < *n_elem; i++) {
    (*elem)[i] = (int*)calloc(*n_base, sizeof(int));
  }

  for(i = 0; i < *n_elem; i++) {
    jS = index[i];
    jE = index[i + 1];
    n_node_per_elem = jE - jS;

    if(n_node_per_elem != *n_base) {
      fprintf(stderr, "ERROR: gedatsu_convert_connectivity_graph_to_simple_mesh\n");
      fprintf(stderr, "  Inconsistent number of nodes per element\n");
      fprintf(stderr, "  Element: %d has %d nodes\n", i + 1, n_node_per_elem);
      fprintf(stderr, "  Expected: %d nodes\n", *n_base);
      exit(1);
    }

    for(j = 0; j < *n_base; j++) {
      (*elem)[i][j] = item[jS + j];
    }
  }
}
