#include <stdlib.h>
#include <complex.h>
#include "dlb_handler_c.h"
#include "monolis_utils.h"

/* 動的負荷分散のための事前分析 */
void gedatsu_dlb_analysis_with_weight(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph,
  MONOLIS_COM* com,
  int n_node_wgt,
  int** node_wgt,
  int n_edge_wgt,
  int** edge_wgt)
{
  monolis_com_get_n_internal_vertex(com, &graph->n_internal_vertex);

  gedatsu_graph_repartition_with_weight(graph, com, n_node_wgt, node_wgt, n_edge_wgt, edge_wgt);

  gedatsu_dlb_get_domain_id_org(graph, com, &dlb->domain_id_old);
  dlb->domain_id_new = monolis_alloc_I_1d(dlb->domain_id_new, graph->n_vertex);
  
  /* domain_id_new を graph->vertex_domain_id からコピー */
  for(int i = 0; i < graph->n_vertex; i++) {
    dlb->domain_id_new[i] = graph->vertex_domain_id[i];
  }
}

/* 負荷分散：ノードグラフ情報のアップデート（配列のメモリ再確保） */
void gedatsu_dlb_update_nodal_graph(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph_org,
  MONOLIS_COM* com,
  GEDATSU_GRAPH* graph_new)
{
  GEDATSU_GRAPH graph_tmp;
  int* recv_global_id = NULL;
  int* recv_domain_org = NULL;
  int comm_size;

  /* 初期化 */
  graph_tmp.n_vertex = 0;
  graph_tmp.n_internal_vertex = 0;
  graph_tmp.vertex_id = NULL;
  graph_tmp.vertex_domain_id = NULL;
  graph_tmp.index = NULL;
  graph_tmp.item = NULL;

  comm_size = monolis_mpi_get_local_comm_size(com->comm);

  gedatsu_dlb_get_nodal_graph_comm_table(dlb, graph_org, com);

  gedatsu_dlb_get_temporary_nodal_graph(dlb, graph_org, &graph_tmp, 
    recv_global_id, recv_domain_org, com);

  gedatsu_dlb_get_new_nodal_graph(&graph_tmp, graph_new, com);

  gedatsu_dlb_get_nodal_graph_comm_table_modify(dlb, graph_new,
    recv_global_id, recv_domain_org, com);

  gedatsu_dlb_get_perm_array(dlb, graph_org, graph_new);

  /* 一時的なグラフのメモリ解放 */
  if(graph_tmp.vertex_id) monolis_dealloc_I_1d(&graph_tmp.vertex_id);
  if(graph_tmp.vertex_domain_id) monolis_dealloc_I_1d(&graph_tmp.vertex_domain_id);
  if(graph_tmp.index) monolis_dealloc_I_1d(&graph_tmp.index);
  if(graph_tmp.item) monolis_dealloc_I_1d(&graph_tmp.item);
  if(recv_global_id) monolis_dealloc_I_1d(&recv_global_id);
  if(recv_domain_org) monolis_dealloc_I_1d(&recv_domain_org);
}

/* 負荷分散：付随グラフ情報のアップデート（配列のメモリ再確保） */
void gedatsu_dlb_update_connectivity_graph(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* nodal_graph_org,
  GEDATSU_GRAPH* nodal_graph_new,
  GEDATSU_GRAPH* conn_graph_org,
  MONOLIS_COM* com,
  GEDATSU_GRAPH* conn_graph_new)
{
  int* recv_global_id = NULL;
  int comm_size;

  comm_size = monolis_mpi_get_local_comm_size(com->comm);

  gedatsu_dlb_get_conn_graph_comm_table(dlb, nodal_graph_org, conn_graph_org, com);

  gedatsu_dlb_get_temporary_conn_graph(dlb, nodal_graph_org, nodal_graph_new,
    conn_graph_org, conn_graph_new, recv_global_id, com);

  gedatsi_dlb_get_local_conn(nodal_graph_new, conn_graph_new);

  gedatsu_dlb_get_conn_graph_comm_table_modify(dlb, conn_graph_new, recv_global_id, com);

  gedatsu_dlb_get_perm_array(dlb, conn_graph_org, conn_graph_new);

  /* メモリ解放 */
  if(recv_global_id) monolis_dealloc_I_1d(&recv_global_id);
}

/* ローカル接続性の取得 */
void gedatsi_dlb_get_local_conn(
  GEDATSU_GRAPH* nodal_graph_new,
  GEDATSU_GRAPH* conn_graph_new)
{
  int i, id, idx;
  int* perm = NULL;
  int* ids = NULL;

  perm = monolis_alloc_I_1d(perm, nodal_graph_new->n_vertex);
  monolis_get_sequence_array_I(perm, nodal_graph_new->n_vertex, 1, 1);

  ids = monolis_alloc_I_1d(ids, nodal_graph_new->n_vertex);

  for(i = 0; i < nodal_graph_new->n_vertex; i++) {
    ids[i] = nodal_graph_new->vertex_id[i];
  }

  monolis_qsort_I_2d(ids, perm, nodal_graph_new->n_vertex, 1, nodal_graph_new->n_vertex);

  for(i = 0; i < conn_graph_new->index[conn_graph_new->n_vertex]; i++) {
    id = conn_graph_new->item[i];
    monolis_bsearch_I(ids, nodal_graph_new->n_vertex, 1, nodal_graph_new->n_vertex, id, &idx);
    if(idx == -1) {
      printf("Error: gedatsi_dlb_get_local_conn failed at index %d\n", i);
      exit(1);
    }
    conn_graph_new->item[i] = perm[idx - 1]; /* 1-based to 0-based */
  }

  /* メモリ解放 */
  monolis_dealloc_I_1d(&perm);
  monolis_dealloc_I_1d(&ids);
}

/* 負荷分散：1次元整数配列のアップデート（配列のメモリ再確保） */
void gedatsu_dlb_update_I_1d(
  GEDATSU_DLB* dlb,
  int ndof,
  int* var_org,
  int* var_new)
{
  int i, in, j;

  for(i = 0; i < dlb->n_vertex_new; i++) {
    in = dlb->perm[i];
    if(in == -1) continue;
    for(j = 0; j < ndof; j++) {
      var_new[ndof * i + j] = var_org[ndof * (in - 1) + j]; /* 1-based to 0-based */
    }
  }

  monolis_SendRecv_I(dlb->COM_node.send_n_neib, dlb->COM_node.send_neib_pe,
    dlb->COM_node.recv_n_neib, dlb->COM_node.recv_neib_pe,
    dlb->COM_node.send_index, dlb->COM_node.send_item,
    dlb->COM_node.recv_index, dlb->COM_node.recv_item,
    var_org, var_new, ndof, dlb->COM_node.comm);
}

/* 負荷分散：1次元実数配列のアップデート（配列のメモリ再確保） */
void gedatsu_dlb_update_R_1d(
  GEDATSU_DLB* dlb,
  int ndof,
  double* var_org,
  double* var_new)
{
  int i, in, j;

  for(i = 0; i < dlb->n_vertex_new; i++) {
    in = dlb->perm[i];
    if(in == -1) continue;
    for(j = 0; j < ndof; j++) {
      var_new[ndof * i + j] = var_org[ndof * (in - 1) + j]; /* 1-based to 0-based */
    }
  }

  monolis_SendRecv_R(dlb->COM_node.send_n_neib, dlb->COM_node.send_neib_pe,
    dlb->COM_node.recv_n_neib, dlb->COM_node.recv_neib_pe,
    dlb->COM_node.send_index, dlb->COM_node.send_item,
    dlb->COM_node.recv_index, dlb->COM_node.recv_item,
    var_org, var_new, ndof, dlb->COM_node.comm);
}

/* 負荷分散：1次元複素数配列のアップデート（配列のメモリ再確保） */
void gedatsu_dlb_update_C_1d(
  GEDATSU_DLB* dlb,
  int ndof,
  double complex* var_org,
  double complex* var_new)
{
  int i, in, j;

  for(i = 0; i < dlb->n_vertex_new; i++) {
    in = dlb->perm[i];
    if(in == -1) continue;
    for(j = 0; j < ndof; j++) {
      var_new[ndof * i + j] = var_org[ndof * (in - 1) + j]; /* 1-based to 0-based */
    }
  }

  monolis_SendRecv_C(dlb->COM_node.send_n_neib, dlb->COM_node.send_neib_pe,
    dlb->COM_node.recv_n_neib, dlb->COM_node.recv_neib_pe,
    dlb->COM_node.send_index, dlb->COM_node.send_item,
    dlb->COM_node.recv_index, dlb->COM_node.recv_item,
    var_org, var_new, ndof, dlb->COM_node.comm);
}

/* var_org から var_new にコピーする際のpermutation配列の作成 */
void gedatsu_dlb_get_perm_array(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph_org,
  GEDATSU_GRAPH* graph_new)
{
  int i, val, pos;
  int* gid = NULL;
  int* idx = NULL;

  dlb->n_vertex_old = graph_org->n_vertex;
  dlb->n_vertex_new = graph_new->n_vertex;

  dlb->perm = monolis_alloc_I_1d(dlb->perm, graph_new->n_vertex);

  gid = monolis_alloc_I_1d(gid, graph_org->n_vertex);
  idx = monolis_alloc_I_1d(idx, graph_org->n_vertex);

  for(i = 0; i < graph_org->n_vertex; i++) {
    gid[i] = graph_org->vertex_id[i];
  }
  
  monolis_get_sequence_array_I(idx, graph_org->n_vertex, 1, 1);
  monolis_qsort_I_2d(gid, idx, graph_org->n_vertex, 1, graph_org->n_vertex);

  for(i = 0; i < graph_new->n_vertex; i++) {
    val = graph_new->vertex_id[i];
    monolis_bsearch_I(gid, graph_org->n_vertex, 1, graph_org->n_vertex, val, &pos);
    if(pos == -1) {
      dlb->perm[i] = -1;
    } else {
      dlb->perm[i] = idx[pos - 1]; /* 1-based to 0-based */
    }
  }

  /* メモリ解放 */
  monolis_dealloc_I_1d(&gid);
  monolis_dealloc_I_1d(&idx);
}