#include <stdlib.h>
#include "gedatsu_graph_repart_c.h"
#include "gedatsu_wrapper_parmetis_c.h"
#include "monolis_utils.h"

/* グラフを再分割して再分割後に属する領域番号を取得（節点重みなし） */
void gedatsu_graph_repartition(
  GEDATSU_GRAPH* graph,
  MONOLIS_COM* com)
{
  int n_part;
  int* vertex_id = NULL;
  int* vtxdist = NULL;

  /* MPIコミュニケータサイズを取得 */
  n_part = monolis_mpi_get_local_comm_size(com->comm);

  /* グラフの領域番号配列を再確保 */
  monolis_dealloc_I_1d(&graph->vertex_domain_id);
  graph->vertex_domain_id = monolis_alloc_I_1d(graph->vertex_domain_id, graph->n_vertex);

  /* 作業用配列を確保 */
  vtxdist = monolis_alloc_I_1d(vtxdist, n_part + 1);
  vertex_id = monolis_alloc_I_1d(vertex_id, graph->n_vertex);

  /* 各プロセスの頂点数分布を取得 */
  monolis_com_n_vertex_list(graph->n_internal_vertex, com->comm, &vtxdist);

  /* グローバル頂点IDを生成 */
  monolis_generate_global_vertex_id(graph->n_internal_vertex, graph->n_vertex, vertex_id, com);

  /* ParMETISを使用してグラフ再分割を実行 */
  gedatsu_repart_graph_parmetis(graph->n_vertex, vertex_id,
    vtxdist, graph->index, graph->item, n_part, graph->vertex_domain_id, com->comm);

  /* MPI通信で結果を更新 */
  monolis_mpi_update_I(com, graph->n_vertex, 1, graph->vertex_domain_id);

  /* 作業用配列を解放 */
  monolis_dealloc_I_1d(&vtxdist);
  monolis_dealloc_I_1d(&vertex_id);
}

/* グラフを再分割して再分割後に属する領域番号を取得（節点重みあり） */
void gedatsu_graph_repartition_with_weight(
  GEDATSU_GRAPH* graph,
  MONOLIS_COM* com,
  int* node_wgt,
  int* edge_wgt)
{
  int n_part;
  int* vertex_id = NULL;
  int* vtxdist = NULL;

  /* MPIコミュニケータサイズを取得 */
  n_part = monolis_mpi_get_local_comm_size(com->comm);

  /* グラフの領域番号配列を再確保 */
  monolis_dealloc_I_1d(&graph->vertex_domain_id);
  graph->vertex_domain_id = monolis_alloc_I_1d(graph->vertex_domain_id, graph->n_vertex);

  /* 作業用配列を確保 */
  vtxdist = monolis_alloc_I_1d(vtxdist, n_part + 1);
  vertex_id = monolis_alloc_I_1d(vertex_id, graph->n_vertex);

  /* 各プロセスの頂点数分布を取得 */
  monolis_com_n_vertex_list(graph->n_internal_vertex, com->comm, &vtxdist);

  /* グローバル頂点IDを生成 */
  monolis_generate_global_vertex_id(graph->n_internal_vertex, graph->n_vertex, vertex_id, com);

  /* ParMETISを使用してグラフ再分割を実行（重み付き） */
  gedatsu_repart_graph_parmetis_with_weight(graph->n_vertex, vertex_id,
    vtxdist, graph->index, graph->item, node_wgt, edge_wgt, n_part, graph->vertex_domain_id, com->comm);

  /* MPI通信で結果を更新 */
  monolis_mpi_update_I(com, graph->n_vertex, 1, graph->vertex_domain_id);

  /* 作業用配列を解放 */
  monolis_dealloc_I_1d(&vtxdist);
  monolis_dealloc_I_1d(&vertex_id);
}