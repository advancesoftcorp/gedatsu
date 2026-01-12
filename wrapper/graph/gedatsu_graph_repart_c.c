#include <stdlib.h>
#include "gedatsu_graph_repart_c.h"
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
  monolis_com_n_vertex_list(graph->n_internal_vertex, com->comm, vtxdist);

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
  int n_node_wgt,
  int** node_wgt,
  int n_edge_wgt,
  int** edge_wgt)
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
  monolis_com_n_vertex_list(graph->n_internal_vertex, com->comm, vtxdist);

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
/* DLB構造体を初期化 */
void gedatsu_dlb_init(
  GEDATSU_DLB* dlb,
  MONOLIS_COM* com)
{
  int i;
  
  /* 基本的な初期化 */
  dlb->domain_id_new = NULL;
  
  /* 通信構造体の初期化 */
  dlb->COM_node.send_n_neib = 0;
  dlb->COM_node.recv_n_neib = 0;
  dlb->COM_node.send_neib_pe = NULL;
  dlb->COM_node.recv_neib_pe = NULL;
  dlb->COM_node.send_index = NULL;
  dlb->COM_node.recv_index = NULL;
  dlb->COM_node.send_item = NULL;
  dlb->COM_node.recv_item = NULL;
  
  dlb->COM_edge.send_n_neib = 0;
  dlb->COM_edge.recv_n_neib = 0;
  dlb->COM_edge.send_neib_pe = NULL;
  dlb->COM_edge.recv_neib_pe = NULL;
  dlb->COM_edge.send_index = NULL;
  dlb->COM_edge.recv_index = NULL;
  dlb->COM_edge.send_item = NULL;
  dlb->COM_edge.recv_item = NULL;
  
  /* 通信情報を設定 */
  if (com != NULL) {
    dlb->COM_node.comm = com->comm;
    dlb->COM_node.my_rank = com->my_rank;
    dlb->COM_node.comm_size = com->comm_size;
    
    dlb->COM_edge.comm = com->comm;
    dlb->COM_edge.my_rank = com->my_rank;
    dlb->COM_edge.comm_size = com->comm_size;
  }
}

/* DLB構造体を解放 */
void gedatsu_dlb_finalize(
  GEDATSU_DLB* dlb)
{
  /* ドメインID配列の解放 */
  if (dlb->domain_id_new != NULL) {
    monolis_dealloc_I_1d(&dlb->domain_id_new);
  }
  
  /* 通信構造体の解放 */
  monolis_com_finalize(&dlb->COM_node);
  monolis_com_finalize(&dlb->COM_edge);
}

/* 新しいドメインIDを設定 */
void gedatsu_dlb_set_new_domain_id(
  GEDATSU_DLB* dlb,
  int n_vertex,
  int* new_domain_id)
{
  int i;
  
  /* 既存の配列を解放 */
  if (dlb->domain_id_new != NULL) {
    monolis_dealloc_I_1d(&dlb->domain_id_new);
  }
  
  /* 新しい配列を割り当て */
  dlb->domain_id_new = monolis_alloc_I_1d(dlb->domain_id_new, n_vertex);
  
  /* 値をコピー */
  for (i = 0; i < n_vertex; i++) {
    dlb->domain_id_new[i] = new_domain_id[i];
  }
}
