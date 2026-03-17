#include <stdlib.h>
#include "gedatsu_graph_repart_c.h"
#include "gedatsu_dlb_handler_c.h"
#include "gedatsu_dlb_comm_nodal_c.h"
#include "gedatsu_dlb_comm_conn_c.h"
#include "monolis_utils.h"

/* 動的負荷分散のための事前分析 */
void gedatsu_dlb_analysis_with_weight(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph_node,
  int* node_wgt,
  int* edge_wgt,
  MONOLIS_COM* com)
{
  int comm_size;
  
  dlb->old.n_vertex = graph_node->n_vertex;

  monolis_com_get_n_internal_vertex(com, &graph_node->n_internal_vertex);

  comm_size = monolis_mpi_get_local_comm_size(com->comm);
  if(comm_size == 1) {
    graph_node->n_internal_vertex = graph_node->n_vertex;
  }

  gedatsu_graph_repartition_with_weight(graph_node, com, node_wgt, edge_wgt);

  dlb->old.vertex_domain_id = monolis_alloc_I_1d(dlb->old.vertex_domain_id, graph_node->n_vertex);
  
  for(int i = 0; i < graph_node->n_vertex; i++) {
    dlb->old.vertex_domain_id[i] = graph_node->vertex_domain_id[i];
  }
}

/* 負荷分散：ノードグラフ情報のマネジメント構造体の確保 */
void gedatsu_dlb_construct_nodal_graph_manager(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph_node,
  MONOLIS_COM* com)
{
  dlb->gid = monolis_alloc_I_1d(dlb->gid, graph_node->n_vertex);
  for(int i = 0; i < graph_node->n_vertex; i++) {
    dlb->gid[i] = graph_node->vertex_id[i];
  }

  gedatsu_dlb_get_nodal_graph_comm_table(dlb, graph_node, com);
}

/* 負荷分散：付随グラフ情報のマネジメント構造体の確保 */
void gedatsu_dlb_construct_connectivity_graph_manager(
  GEDATSU_DLB* dlb_node,
  GEDATSU_DLB* dlb_conn,
  GEDATSU_GRAPH* graph_conn,
  MONOLIS_COM* com)
{
  int comm_size = monolis_mpi_get_local_comm_size(com->comm);
  if(comm_size == 1) {
    graph_conn->n_internal_vertex = graph_conn->n_vertex;
  }

  gedatsu_dlb_get_conn_graph_comm_table(dlb_node, dlb_conn, graph_conn, com);
}

/* 負荷分散：負荷分散前の計算点数を取得 */
void gedatsu_dlb_get_old_n_vertex(
  GEDATSU_DLB* dlb,
  int* n_vertex)
{
  *n_vertex = dlb->old.n_vertex;
}

/* 負荷分散：更新後のグラフの全ノード数を取得 */
void gedatsu_dlb_get_new_n_vertex(
  GEDATSU_DLB* dlb,
  int* n_vertex)
{
  *n_vertex = dlb->new_graph.n_vertex;
}

/* 負荷分散：更新後のグラフの内部ノード数を取得 */
void gedatsu_dlb_get_new_n_internal_vertex(
  GEDATSU_DLB* dlb,
  int* n_internal_vertex)
{
  *n_internal_vertex = dlb->new_graph.n_internal_vertex;
}

/* 負荷分散：ノードグラフ情報の通信テーブル更新 */
void gedatsu_dlb_update_communicator(
  GEDATSU_DLB* dlb,
  MONOLIS_COM* com)
{
  monolis_com_finalize(com);
  monolis_com_copy(&dlb->COM_overlap, com);
}

/* 負荷分散：付随グラフ情報のアップデート（配列のメモリ再確保） */
void gedatsu_dlb_update_connectivity_graph(
  GEDATSU_DLB* dlb_node,
  GEDATSU_DLB* dlb_conn,
  GEDATSU_GRAPH* graph_conn_org,
  GEDATSU_GRAPH* graph_conn_new,
  MONOLIS_COM* com)
{
  gedatsu_dlb_update_conn_graph_main(dlb_node, dlb_conn, graph_conn_org, graph_conn_new, com);
}

/* 負荷分散：1次元整数配列のアップデート（配列のメモリ再確保） */
void gedatsu_dlb_update_I_1d(
  GEDATSU_DLB* dlb,
  int ndof,
  int* var_org,
  int* var_new)
{
  int i, in, j;
  double tcomm;

  for(i = 0; i < dlb->old.n_vertex; i++) {
    in = dlb->perm[i];
    if(in == -1) continue;
    for(j = 0; j < ndof; j++) {
      var_new[ndof * (in - 1) + j] = var_org[ndof * i + j];
    }
  }

  monolis_SendRecv_I_c_main(
    dlb->old.n_vertex,
    dlb->new_graph.n_vertex,
    ndof,
    var_org,
    var_new,
    dlb->COM_internal.comm,
    dlb->COM_internal.recv_n_neib,
    dlb->COM_internal.recv_index[dlb->COM_internal.recv_n_neib],
    dlb->COM_internal.recv_neib_pe,
    dlb->COM_internal.recv_index,
    dlb->COM_internal.recv_item,
    dlb->COM_internal.send_n_neib,
    dlb->COM_internal.send_index[dlb->COM_internal.send_n_neib],
    dlb->COM_internal.send_neib_pe,
    dlb->COM_internal.send_index,
    dlb->COM_internal.send_item);

  monolis_mpi_update_I(&dlb->COM_overlap, dlb->new_graph.n_vertex, ndof, var_new);
}

/* 負荷分散：1次元整数配列のアップデート（配列のメモリ再確保、可変ブロックサイズ） */
void gedatsu_dlb_update_V_I_1d(
  GEDATSU_DLB* dlb,
  int* n_dof_list_in,
  int* n_dof_list_out,
  int* var_org,
  int* var_new)
{
  int i, in, j;
  double tcomm;
  int* temp_1 = NULL;
  int* temp_2 = NULL;

  temp_1 = monolis_alloc_I_1d(temp_1, dlb->old.n_vertex + 1);
  temp_2 = monolis_alloc_I_1d(temp_2, dlb->new_graph.n_vertex + 1);
  monolis_get_ndof_index_from_ndof_list(dlb->old.n_vertex, n_dof_list_in, temp_1);
  monolis_get_ndof_index_from_ndof_list(dlb->new_graph.n_vertex, n_dof_list_out, temp_2);

  for(i = 0; i < dlb->old.n_vertex; i++) {
    in = dlb->perm[i];
    if(in == -1) continue;
    for(j = 0; j < n_dof_list_in[i]; j++) {
      var_new[temp_2[in] + j] = var_org[temp_1[i] + j];
    }
  }

  monolis_SendRecv_V_I_c_main(
    temp_1[dlb->old.n_vertex],
    var_org,
    temp_2[dlb->new_graph.n_vertex],
    var_new,
    dlb->old.n_vertex + 1,
    temp_1,
    dlb->new_graph.n_vertex + 1,
    temp_2,
    dlb->COM_internal.comm,
    dlb->COM_internal.recv_n_neib,
    dlb->COM_internal.recv_index[dlb->COM_internal.recv_n_neib],
    dlb->COM_internal.recv_neib_pe,
    dlb->COM_internal.recv_index,
    dlb->COM_internal.recv_item,
    dlb->COM_internal.send_n_neib,
    dlb->COM_internal.send_index[dlb->COM_internal.send_n_neib],
    dlb->COM_internal.send_neib_pe,
    dlb->COM_internal.send_index,
    dlb->COM_internal.send_item);

  monolis_mpi_update_V_I(&dlb->COM_overlap, dlb->new_graph.n_vertex, temp_2, var_new);

  monolis_dealloc_I_1d(&temp_1);
  monolis_dealloc_I_1d(&temp_2);
}

/* 負荷分散：1次元実数配列のアップデート（配列のメモリ再確保） */
void gedatsu_dlb_update_R_1d(
  GEDATSU_DLB* dlb,
  int ndof,
  double* var_org,
  double* var_new)
{
  int i, in, j;
  double tcomm;

  for(i = 0; i < dlb->old.n_vertex; i++) {
    in = dlb->perm[i];
    if(in == -1) continue;
    for(j = 0; j < ndof; j++) {
      var_new[ndof * (in - 1) + j] = var_org[ndof * i + j];
    }
  }

  monolis_SendRecv_R_c_main(
    dlb->old.n_vertex,
    dlb->new_graph.n_vertex,
    ndof,
    var_org,
    var_new,
    dlb->COM_internal.comm,
    dlb->COM_internal.recv_n_neib,
    dlb->COM_internal.recv_index[dlb->COM_internal.recv_n_neib],
    dlb->COM_internal.recv_neib_pe,
    dlb->COM_internal.recv_index,
    dlb->COM_internal.recv_item,
    dlb->COM_internal.send_n_neib,
    dlb->COM_internal.send_index[dlb->COM_internal.send_n_neib],
    dlb->COM_internal.send_neib_pe,
    dlb->COM_internal.send_index,
    dlb->COM_internal.send_item);

  monolis_mpi_update_R(&dlb->COM_overlap, dlb->new_graph.n_vertex, ndof, var_new);
}

/* 負荷分散：1次元実数配列のアップデート（配列のメモリ再確保、可変ブロックサイズ） */
void gedatsu_dlb_update_V_R_1d(
  GEDATSU_DLB* dlb,
  int* n_dof_list_in,
  int* n_dof_list_out,
  double* var_org,
  double* var_new)
{
  int i, in, j;
  double tcomm;
  int* temp_1 = NULL;
  int* temp_2 = NULL;

  temp_1 = monolis_alloc_I_1d(temp_1, dlb->old.n_vertex + 1);
  temp_2 = monolis_alloc_I_1d(temp_2, dlb->new_graph.n_vertex + 1);
  monolis_get_ndof_index_from_ndof_list(dlb->old.n_vertex, n_dof_list_in, temp_1);
  monolis_get_ndof_index_from_ndof_list(dlb->new_graph.n_vertex, n_dof_list_out, temp_2);

  for(i = 0; i < dlb->old.n_vertex; i++) {
    in = dlb->perm[i];
    if(in == -1) continue;
    for(j = 0; j < n_dof_list_in[i]; j++) {
      var_new[temp_2[in] + j] = var_org[temp_1[i] + j];
    }
  }

  monolis_SendRecv_V_R_c_main(
    temp_1[dlb->old.n_vertex],
    var_org,
    temp_2[dlb->new_graph.n_vertex],
    var_new,
    dlb->old.n_vertex + 1,
    temp_1,
    dlb->new_graph.n_vertex + 1,
    temp_2,
    dlb->COM_internal.comm,
    dlb->COM_internal.recv_n_neib,
    dlb->COM_internal.recv_index[dlb->COM_internal.recv_n_neib],
    dlb->COM_internal.recv_neib_pe,
    dlb->COM_internal.recv_index,
    dlb->COM_internal.recv_item,
    dlb->COM_internal.send_n_neib,
    dlb->COM_internal.send_index[dlb->COM_internal.send_n_neib],
    dlb->COM_internal.send_neib_pe,
    dlb->COM_internal.send_index,
    dlb->COM_internal.send_item);

  monolis_mpi_update_V_R(&dlb->COM_overlap, dlb->new_graph.n_vertex, temp_2, var_new);

  monolis_dealloc_I_1d(&temp_1);
  monolis_dealloc_I_1d(&temp_2);
}

/* 負荷分散：1次元複素数配列のアップデート（配列のメモリ再確保） */
void gedatsu_dlb_update_C_1d(
  GEDATSU_DLB* dlb,
  int ndof,
  double _Complex* var_org,
  double _Complex* var_new)
{
  int i, in, j;
  double tcomm;

  for(i = 0; i < dlb->old.n_vertex; i++) {
    in = dlb->perm[i];
    if(in == -1) continue;
    for(j = 0; j < ndof; j++) {
      var_new[ndof * (in - 1) + j] = var_org[ndof * i + j];
    }
  }

  monolis_SendRecv_C_c_main(
    dlb->old.n_vertex,
    dlb->new_graph.n_vertex,
    ndof,
    var_org,
    var_new,
    dlb->COM_internal.comm,
    dlb->COM_internal.recv_n_neib,
    dlb->COM_internal.recv_index[dlb->COM_internal.recv_n_neib],
    dlb->COM_internal.recv_neib_pe,
    dlb->COM_internal.recv_index,
    dlb->COM_internal.recv_item,
    dlb->COM_internal.send_n_neib,
    dlb->COM_internal.send_index[dlb->COM_internal.send_n_neib],
    dlb->COM_internal.send_neib_pe,
    dlb->COM_internal.send_index,
    dlb->COM_internal.send_item);

  monolis_mpi_update_C(&dlb->COM_overlap, dlb->new_graph.n_vertex, ndof, var_new);
}

/* 負荷分散：1次元複素数配列のアップデート（配列のメモリ再確保、可変ブロックサイズ） */
void gedatsu_dlb_update_V_C_1d(
  GEDATSU_DLB* dlb,
  int* n_dof_list_in,
  int* n_dof_list_out,
  double _Complex* var_org,
  double _Complex* var_new)
{
  int i, in, j;
  double tcomm;
  int* temp_1 = NULL;
  int* temp_2 = NULL;

  temp_1 = monolis_alloc_I_1d(temp_1, dlb->old.n_vertex + 1);
  temp_2 = monolis_alloc_I_1d(temp_2, dlb->new_graph.n_vertex + 1);
  monolis_get_ndof_index_from_ndof_list(dlb->old.n_vertex, n_dof_list_in, temp_1);
  monolis_get_ndof_index_from_ndof_list(dlb->new_graph.n_vertex, n_dof_list_out, temp_2);

  for(i = 0; i < dlb->old.n_vertex; i++) {
    in = dlb->perm[i];
    if(in == -1) continue;
    for(j = 0; j < n_dof_list_in[i]; j++) {
      var_new[temp_2[in] + j] = var_org[temp_1[i] + j];
    }
  }

  monolis_SendRecv_V_C_c_main(
    temp_1[dlb->old.n_vertex],
    var_org,
    temp_2[dlb->new_graph.n_vertex],
    var_new,
    dlb->old.n_vertex + 1,
    temp_1,
    dlb->new_graph.n_vertex + 1,
    temp_2,
    dlb->COM_internal.comm,
    dlb->COM_internal.recv_n_neib,
    dlb->COM_internal.recv_index[dlb->COM_internal.recv_n_neib],
    dlb->COM_internal.recv_neib_pe,
    dlb->COM_internal.recv_index,
    dlb->COM_internal.recv_item,
    dlb->COM_internal.send_n_neib,
    dlb->COM_internal.send_index[dlb->COM_internal.send_n_neib],
    dlb->COM_internal.send_neib_pe,
    dlb->COM_internal.send_index,
    dlb->COM_internal.send_item);

  monolis_mpi_update_V_C(&dlb->COM_overlap, dlb->new_graph.n_vertex, temp_2, var_new);

  monolis_dealloc_I_1d(&temp_1);
  monolis_dealloc_I_1d(&temp_2);
}