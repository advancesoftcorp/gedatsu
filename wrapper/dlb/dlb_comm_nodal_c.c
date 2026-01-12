#include <stdlib.h>
#include "dlb_comm_nodal_c.h"
#include "monolis_utils.h"

/* 動的負荷分散のための通信テーブル作成（節点グラフ） */
void gedatsu_dlb_get_nodal_graph_comm_table(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph,
  MONOLIS_COM* com)
{
  GEDATSU_UPDATE_DB* update_db = NULL;
  int* domain_id_org = NULL;
  int* send_n_node_list = NULL;
  int* recv_n_node_list = NULL;
  int* send_n_edge_list = NULL;
  int* recv_n_edge_list = NULL;
  int i, comm_size, my_rank;

  /* 送信計算点の情報取得 */
  my_rank = monolis_mpi_get_local_my_rank(com->comm);
  comm_size = monolis_mpi_get_local_comm_size(com->comm);

  gedatsu_dlb_get_domain_id_org(graph, com, &domain_id_org);

  update_db = (GEDATSU_UPDATE_DB*)malloc(sizeof(GEDATSU_UPDATE_DB) * comm_size);
  for(i = 0; i < comm_size; i++) {
    update_db[i].n_send_node = 0;
    update_db[i].n_send_edge = 0;
    update_db[i].is_send_node = NULL;
    update_db[i].is_send_edge = NULL;
  }

  for(i = 0; i < comm_size; i++) {
    if(my_rank == i) continue;

    update_db[i].is_send_node = monolis_alloc_I_1d(update_db[i].is_send_node, graph->n_vertex);
    gedatsu_dlb_get_n_move_vertex(graph, &update_db[i].n_send_node, 
      update_db[i].is_send_node, domain_id_org, my_rank, i);

    update_db[i].is_send_edge = monolis_alloc_I_1d(update_db[i].is_send_edge, graph->index[graph->n_vertex]);
    gedatsu_dlb_get_n_move_edge(graph, &update_db[i].n_send_edge,
      update_db[i].is_send_node, update_db[i].is_send_edge);
  }

  /* 送信計算点の全体情報取得 */
  send_n_node_list = monolis_alloc_I_1d(send_n_node_list, comm_size);
  recv_n_node_list = monolis_alloc_I_1d(recv_n_node_list, comm_size);

  for(i = 0; i < comm_size; i++) {
    send_n_node_list[i] = update_db[i].n_send_node;
  }

  for(i = 0; i < comm_size; i++) {
    recv_n_node_list[i] = send_n_node_list[i];
  }
  monolis_alltoall_I1(comm_size, recv_n_node_list, com->comm);

  /* エッジの全体情報取得 */
  send_n_edge_list = monolis_alloc_I_1d(send_n_edge_list, comm_size);
  recv_n_edge_list = monolis_alloc_I_1d(recv_n_edge_list, comm_size);

  for(i = 0; i < comm_size; i++) {
    send_n_edge_list[i] = update_db[i].n_send_edge;
  }

  for(i = 0; i < comm_size; i++) {
    recv_n_edge_list[i] = send_n_edge_list[i];
  }
  monolis_alltoall_I1(comm_size, recv_n_edge_list, com->comm);

  gedatsu_dlb_generate_nodal_graph_comm_table(dlb, graph, update_db,
    send_n_node_list, recv_n_node_list,
    send_n_edge_list, recv_n_edge_list, com);

  /* メモリ解放 */
  for(i = 0; i < comm_size; i++) {
    if(update_db[i].is_send_node) monolis_dealloc_I_1d(&update_db[i].is_send_node);
    if(update_db[i].is_send_edge) monolis_dealloc_I_1d(&update_db[i].is_send_edge);
  }
  free(update_db);
  monolis_dealloc_I_1d(&domain_id_org);
  monolis_dealloc_I_1d(&send_n_node_list);
  monolis_dealloc_I_1d(&recv_n_node_list);
  monolis_dealloc_I_1d(&send_n_edge_list);
  monolis_dealloc_I_1d(&recv_n_edge_list);
}

/* データ通信のための通信テーブルの作成 */
void gedatsu_dlb_generate_nodal_graph_comm_table(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph,
  GEDATSU_UPDATE_DB* update_db,
  int* send_n_node_list,
  int* recv_n_node_list,
  int* send_n_edge_list,
  int* recv_n_edge_list,
  MONOLIS_COM* com)
{
  int i, in, j, n_item;
  int my_rank, comm_size;

  monolis_com_finalize(&dlb->COM_node);
  monolis_com_finalize(&dlb->COM_edge);

  my_rank = monolis_mpi_get_local_my_rank(com->comm);
  comm_size = monolis_mpi_get_local_comm_size(com->comm);

  dlb->COM_node.comm = com->comm;
  dlb->COM_node.my_rank = com->my_rank;
  dlb->COM_node.comm_size = com->comm_size;

  dlb->COM_edge.comm = com->comm;
  dlb->COM_edge.my_rank = com->my_rank;
  dlb->COM_edge.comm_size = com->comm_size;

  /* node セクション */
  /* send table の作成 */
  n_item = 0;
  for(i = 0; i < comm_size; i++) {
    if(send_n_node_list[i] != 0) {
      dlb->COM_node.send_n_neib = dlb->COM_node.send_n_neib + 1;
      n_item = n_item + send_n_node_list[i];
    }
  }

  if(dlb->COM_node.send_n_neib == 0) {
    dlb->COM_node.send_neib_pe = monolis_palloc_I_1d(dlb->COM_node.send_neib_pe, 1);
    dlb->COM_node.send_index = monolis_palloc_I_1d(dlb->COM_node.send_index, 2);
    dlb->COM_node.send_item = monolis_palloc_I_1d(dlb->COM_node.send_item, 1);
  } else {
    dlb->COM_node.send_neib_pe = monolis_palloc_I_1d(dlb->COM_node.send_neib_pe, dlb->COM_node.send_n_neib);
    dlb->COM_node.send_index = monolis_palloc_I_1d(dlb->COM_node.send_index, dlb->COM_node.send_n_neib + 1);
    dlb->COM_node.send_item = monolis_palloc_I_1d(dlb->COM_node.send_item, n_item);
  }

  in = 0;
  for(i = 0; i < comm_size; i++) {
    if(send_n_node_list[i] != 0) {
      dlb->COM_node.send_neib_pe[in] = i; /* 0-based indexing */
      dlb->COM_node.send_index[in + 1] = dlb->COM_node.send_index[in] + send_n_node_list[i];
      in++;
    }
  }

  in = 0;
  for(i = 0; i < comm_size; i++) {
    for(j = 0; j < graph->n_vertex; j++) {
      if(update_db[i].n_send_node == 0) continue;
      if(update_db[i].is_send_node[j] == 1) {
        dlb->COM_node.send_item[in] = j + 1; /* 1-based indexing */
        in++;
      }
    }
  }

  /* recv table の作成 */
  n_item = 0;
  for(i = 0; i < comm_size; i++) {
    if(recv_n_node_list[i] != 0) {
      dlb->COM_node.recv_n_neib = dlb->COM_node.recv_n_neib + 1;
      n_item = n_item + recv_n_node_list[i];
    }
  }

  if(dlb->COM_node.recv_n_neib == 0) {
    dlb->COM_node.recv_neib_pe = monolis_palloc_I_1d(dlb->COM_node.recv_neib_pe, 1);
    dlb->COM_node.recv_index = monolis_palloc_I_1d(dlb->COM_node.recv_index, 2);
    dlb->COM_node.recv_item = monolis_palloc_I_1d(dlb->COM_node.recv_item, 1);
  } else {
    dlb->COM_node.recv_neib_pe = monolis_palloc_I_1d(dlb->COM_node.recv_neib_pe, dlb->COM_node.recv_n_neib);
    dlb->COM_node.recv_index = monolis_palloc_I_1d(dlb->COM_node.recv_index, dlb->COM_node.recv_n_neib + 1);
    dlb->COM_node.recv_item = monolis_palloc_I_1d(dlb->COM_node.recv_item, n_item);
  }

  in = 0;
  for(i = 0; i < comm_size; i++) {
    if(recv_n_node_list[i] != 0) {
      dlb->COM_node.recv_neib_pe[in] = i; /* 0-based indexing */
      dlb->COM_node.recv_index[in + 1] = dlb->COM_node.recv_index[in] + recv_n_node_list[i];
      in++;
    }
  }

  monolis_get_sequence_array_I(dlb->COM_node.recv_item, n_item, 1, 1);

  /* edge セクション */
  /* send table の作成 */
  n_item = 0;
  for(i = 0; i < comm_size; i++) {
    if(send_n_edge_list[i] != 0) {
      dlb->COM_edge.send_n_neib = dlb->COM_edge.send_n_neib + 1;
      n_item = n_item + send_n_edge_list[i];
    }
  }

  if(dlb->COM_edge.send_n_neib == 0) {
    dlb->COM_edge.send_neib_pe = monolis_palloc_I_1d(dlb->COM_edge.send_neib_pe, 1);
    dlb->COM_edge.send_index = monolis_palloc_I_1d(dlb->COM_edge.send_index, 2);
    dlb->COM_edge.send_item = monolis_palloc_I_1d(dlb->COM_edge.send_item, 1);
  } else {
    dlb->COM_edge.send_neib_pe = monolis_palloc_I_1d(dlb->COM_edge.send_neib_pe, dlb->COM_edge.send_n_neib);
    dlb->COM_edge.send_index = monolis_palloc_I_1d(dlb->COM_edge.send_index, dlb->COM_edge.send_n_neib + 1);
    dlb->COM_edge.send_item = monolis_palloc_I_1d(dlb->COM_edge.send_item, n_item);
  }

  in = 0;
  for(i = 0; i < comm_size; i++) {
    if(send_n_edge_list[i] != 0) {
      dlb->COM_edge.send_neib_pe[in] = i; /* 0-based indexing */
      dlb->COM_edge.send_index[in + 1] = dlb->COM_edge.send_index[in] + send_n_edge_list[i];
      in++;
    }
  }

  in = 0;
  for(i = 0; i < comm_size; i++) {
    for(j = 0; j < graph->index[graph->n_vertex]; j++) {
      if(update_db[i].n_send_edge == 0) continue;
      if(update_db[i].is_send_edge[j] == 1) {
        dlb->COM_edge.send_item[in] = j + 1; /* 1-based indexing */
        in++;
      }
    }
  }

  /* recv table の作成 */
  n_item = 0;
  for(i = 0; i < comm_size; i++) {
    if(recv_n_edge_list[i] != 0) {
      dlb->COM_edge.recv_n_neib = dlb->COM_edge.recv_n_neib + 1;
      n_item = n_item + recv_n_edge_list[i];
    }
  }

  if(dlb->COM_edge.recv_n_neib == 0) {
    dlb->COM_edge.recv_neib_pe = monolis_palloc_I_1d(dlb->COM_edge.recv_neib_pe, 1);
    dlb->COM_edge.recv_index = monolis_palloc_I_1d(dlb->COM_edge.recv_index, 2);
    dlb->COM_edge.recv_item = monolis_palloc_I_1d(dlb->COM_edge.recv_item, 1);
  } else {
    dlb->COM_edge.recv_neib_pe = monolis_palloc_I_1d(dlb->COM_edge.recv_neib_pe, dlb->COM_edge.recv_n_neib);
    dlb->COM_edge.recv_index = monolis_palloc_I_1d(dlb->COM_edge.recv_index, dlb->COM_edge.recv_n_neib + 1);
    dlb->COM_edge.recv_item = monolis_palloc_I_1d(dlb->COM_edge.recv_item, n_item);
  }

  in = 0;
  for(i = 0; i < comm_size; i++) {
    if(recv_n_edge_list[i] != 0) {
      dlb->COM_edge.recv_neib_pe[in] = i; /* 0-based indexing */
      dlb->COM_edge.recv_index[in + 1] = dlb->COM_edge.recv_index[in] + recv_n_edge_list[i];
      in++;
    }
  }

  monolis_get_sequence_array_I(dlb->COM_edge.recv_item, n_item, 1, 1);
}

/* オーバーラップ計算点を含む、送信するエッジ数の取得 */
void gedatsu_dlb_get_n_move_edge(
  GEDATSU_GRAPH* graph,
  int* n_move_edge,
  int* is_move_node,
  int* is_move)
{
  int i, j, jS, jE, jn;

  for(i = 0; i < graph->n_vertex; i++) {
    jS = graph->index[i];
    jE = graph->index[i + 1];
    for(j = jS; j < jE; j++) {
      jn = graph->item[j] - 1; /* 0-based indexing */
      if(is_move_node[i] == 1 && is_move_node[jn] == 1) {
        is_move[j] = 1;
      }
    }
  }

  *n_move_edge = 0;
  for(i = 0; i < graph->index[graph->n_vertex]; i++) {
    if(is_move[i] == 1) {
      (*n_move_edge)++;
    }
  }
}

/* オーバーラップ計算点を含む、送信する計算点数の取得 */
void gedatsu_dlb_get_n_move_vertex(
  GEDATSU_GRAPH* graph,
  int* n_move_vertex,
  int* is_move,
  int* domain_id_org,
  int my_rank,
  int did)
{
  int i, j, jS, jE, jn;

  for(i = 0; i < graph->n_vertex; i++) {
    is_move[i] = 0;
  }

  for(i = 0; i < graph->n_vertex; i++) {
    if(domain_id_org[i] == my_rank && graph->vertex_domain_id[i] == did) {
      is_move[i] = 1;
    } else {
      continue;
    }

    jS = graph->index[i];
    jE = graph->index[i + 1];
    for(j = jS; j < jE; j++) {
      jn = graph->item[j] - 1; /* 0-based indexing */
      if(domain_id_org[jn] != did) {
        is_move[jn] = 1;
      }
    }
  }

  *n_move_vertex = 0;
  for(i = 0; i < graph->n_vertex; i++) {
    if(is_move[i] == 1) {
      (*n_move_vertex)++;
    }
  }
}

/* 元の領域番号の取得 */
void gedatsu_dlb_get_domain_id_org(
  GEDATSU_GRAPH* graph,
  MONOLIS_COM* com,
  int** domain_id_org)
{
  int my_rank;
  int i;
  double tcomm;

  *domain_id_org = monolis_alloc_I_1d(*domain_id_org, graph->n_vertex);

  my_rank = monolis_mpi_get_local_my_rank(com->comm);

  for(i = 0; i < graph->n_vertex; i++) {
    (*domain_id_org)[i] = my_rank;
  }

  monolis_mpi_update_I(com, graph->n_vertex, 1, *domain_id_org);
}

/* 他の関数は実装の複雑さのため、スタブとして提供 */

void gedatsu_dlb_get_temporary_nodal_graph(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph_org,
  GEDATSU_GRAPH* graph_tmp,
  int* recv_global_id,
  int* recv_domain_org,
  MONOLIS_COM* com)
{
  int n_recv_node, n_recv_edge, n_send_edge;
  int n_merge_node, n_merge_edge, n_my_edge;
  int i, j, jS, jE, in, i1, i2, my_rank, id1, id2;
  int* domain_id_org = NULL;
  int* recv_global_id_local = NULL;
  int* recv_domain_new = NULL;
  int* recv_domain_org_local = NULL;
  int* send_edge = NULL;
  int* recv_edge = NULL;
  int* is_merge_node = NULL;
  int* is_merge_edge = NULL;
  int* global_id_tmp = NULL;
  int* recv_global_id_tmp = NULL;
  int* recv_global_id_used = NULL;
  int** my_edge = NULL;
  int* ids = NULL;
  int* perm = NULL;

  my_rank = monolis_mpi_get_local_my_rank(com->comm);

  /* 計算点の送受信 */
  n_recv_node = dlb->COM_node.recv_index[dlb->COM_node.recv_n_neib];

  recv_global_id_local = monolis_alloc_I_1d(recv_global_id_local, n_recv_node);
  recv_domain_new = monolis_alloc_I_1d(recv_domain_new, n_recv_node);
  recv_domain_org_local = monolis_alloc_I_1d(recv_domain_org_local, n_recv_node);

  monolis_SendRecv_I(dlb->COM_node.send_n_neib, dlb->COM_node.send_neib_pe,
    dlb->COM_node.recv_n_neib, dlb->COM_node.recv_neib_pe,
    dlb->COM_node.send_index, dlb->COM_node.send_item,
    dlb->COM_node.recv_index, dlb->COM_node.recv_item,
    graph_org->vertex_id, recv_global_id_local, 1, dlb->COM_node.comm);

  monolis_SendRecv_I(dlb->COM_node.send_n_neib, dlb->COM_node.send_neib_pe,
    dlb->COM_node.recv_n_neib, dlb->COM_node.recv_neib_pe,
    dlb->COM_node.send_index, dlb->COM_node.send_item,
    dlb->COM_node.recv_index, dlb->COM_node.recv_item,
    graph_org->vertex_domain_id, recv_domain_new, 1, dlb->COM_node.comm);

  gedatsu_dlb_get_domain_id_org(graph_org, com, &domain_id_org);

  monolis_SendRecv_I(dlb->COM_node.send_n_neib, dlb->COM_node.send_neib_pe,
    dlb->COM_node.recv_n_neib, dlb->COM_node.recv_neib_pe,
    dlb->COM_node.send_index, dlb->COM_node.send_item,
    dlb->COM_node.recv_index, dlb->COM_node.recv_item,
    domain_id_org, recv_domain_org_local, 1, dlb->COM_node.comm);

  /* エッジの送受信 */
  n_send_edge = graph_org->index[graph_org->n_vertex];
  n_recv_edge = dlb->COM_edge.recv_index[dlb->COM_edge.recv_n_neib];

  send_edge = monolis_alloc_I_1d(send_edge, 2 * n_send_edge);
  recv_edge = monolis_alloc_I_1d(recv_edge, 2 * n_recv_edge);

  for(i = 0; i < graph_org->n_vertex; i++) {
    jS = graph_org->index[i];
    jE = graph_org->index[i + 1];
    for(j = jS; j < jE; j++) {
      in = graph_org->item[j] - 1; /* 0-based indexing */
      send_edge[2*j] = graph_org->vertex_id[i];
      send_edge[2*j + 1] = graph_org->vertex_id[in];
    }
  }

  monolis_SendRecv_I(dlb->COM_edge.send_n_neib, dlb->COM_edge.send_neib_pe,
    dlb->COM_edge.recv_n_neib, dlb->COM_edge.recv_neib_pe,
    dlb->COM_edge.send_index, dlb->COM_edge.send_item,
    dlb->COM_edge.recv_index, dlb->COM_edge.recv_item,
    send_edge, recv_edge, 2, dlb->COM_edge.comm);

  /* 検索用配列の作成 */
  global_id_tmp = monolis_alloc_I_1d(global_id_tmp, graph_org->n_vertex);
  for(i = 0; i < graph_org->n_vertex; i++) {
    global_id_tmp[i] = graph_org->vertex_id[i];
  }
  monolis_qsort_I_1d(global_id_tmp, graph_org->n_vertex, 1, graph_org->n_vertex);

  recv_global_id_used = monolis_alloc_I_1d(recv_global_id_used, n_recv_node);
  recv_global_id_tmp = monolis_alloc_I_1d(recv_global_id_tmp, n_recv_node);
  for(i = 0; i < n_recv_node; i++) {
    recv_global_id_tmp[i] = recv_global_id_local[i];
    recv_global_id_used[i] = 0;
  }
  monolis_qsort_I_1d(recv_global_id_tmp, n_recv_node, 1, n_recv_node);

  /* 計算点のマージ（自領域 + 受信領域） */
  is_merge_node = monolis_alloc_I_1d(is_merge_node, n_recv_node);
  n_merge_node = 0;
  for(i = 0; i < n_recv_node; i++) {
    in = recv_global_id_local[i];
    monolis_bsearch_I(global_id_tmp, graph_org->n_vertex, 1, graph_org->n_vertex, in, &id1);
    monolis_bsearch_I(recv_global_id_tmp, n_recv_node, 1, n_recv_node, in, &id2);
    if(id2 != -1) {
      recv_global_id_used[id2 - 1]++; /* 1-based to 0-based */
    }
    if(id1 == -1 && id2 != -1 && recv_global_id_used[id2 - 1] == 1) {
      is_merge_node[i] = 1;
      n_merge_node++;
    } else {
      is_merge_node[i] = 0;
    }
  }

  /* エッジのマージ（自領域 + 受信領域） */
  is_merge_edge = monolis_alloc_I_1d(is_merge_edge, n_recv_edge);
  n_merge_edge = 0;
  for(i = 0; i < n_recv_edge; i++) {
    i1 = recv_edge[2*i];
    i2 = recv_edge[2*i + 1];
    monolis_bsearch_I(global_id_tmp, graph_org->n_vertex, 1, graph_org->n_vertex, i1, &id1);
    monolis_bsearch_I(global_id_tmp, graph_org->n_vertex, 1, graph_org->n_vertex, i2, &id2);
    if(!(id1 != -1 && id2 != -1)) {
      is_merge_edge[i] = 1;
      n_merge_edge++;
    } else {
      is_merge_edge[i] = 0;
    }
  }

  /* アップデートされたグラフの作成 */
  gedatsu_graph_set_n_vertex(graph_tmp, graph_org->n_vertex + n_merge_node);

  for(i = 0; i < graph_org->n_vertex; i++) {
    graph_tmp->vertex_id[i] = graph_org->vertex_id[i];
    graph_tmp->vertex_domain_id[i] = dlb->domain_id_new[i];
  }

  in = graph_org->n_vertex;
  for(i = 0; i < n_recv_node; i++) {
    if(is_merge_node[i] == 1) {
      graph_tmp->vertex_id[in] = recv_global_id_local[i];
      graph_tmp->vertex_domain_id[in] = recv_domain_new[i];
      in++;
    }
  }

  n_my_edge = n_send_edge + n_merge_edge;
  my_edge = monolis_alloc_I_2d(my_edge, 2, n_my_edge);

  for(i = 0; i < n_send_edge; i++) {
    my_edge[0][i] = send_edge[2*i];
    my_edge[1][i] = send_edge[2*i + 1];
  }

  in = n_send_edge;
  for(i = 0; i < n_recv_edge; i++) {
    if(is_merge_edge[i] == 1) {
      my_edge[0][in] = recv_edge[2*i];
      my_edge[1][in] = recv_edge[2*i + 1];
      in++;
    }
  }

  ids = monolis_alloc_I_1d(ids, graph_tmp->n_vertex);
  perm = monolis_alloc_I_1d(perm, graph_tmp->n_vertex);

  monolis_get_sequence_array_I(perm, graph_tmp->n_vertex, 1, 1);

  for(i = 0; i < graph_tmp->n_vertex; i++) {
    ids[i] = graph_tmp->vertex_id[i];
  }

  monolis_qsort_I_2d(ids, perm, graph_tmp->n_vertex, 1, graph_tmp->n_vertex);

  for(i = 0; i < n_my_edge; i++) {
    monolis_bsearch_I(ids, graph_tmp->n_vertex, 1, graph_tmp->n_vertex, my_edge[0][i], &in);
    my_edge[0][i] = perm[in - 1]; /* 1-based to 0-based then store as 1-based */
    monolis_bsearch_I(ids, graph_tmp->n_vertex, 1, graph_tmp->n_vertex, my_edge[1][i], &in);
    my_edge[1][i] = perm[in - 1]; /* 1-based to 0-based then store as 1-based */
  }

  gedatsu_graph_set_edge(graph_tmp, n_my_edge, my_edge, 1); /* true = 1 */

  /* 出力パラメータに結果をコピー */
  if(recv_global_id != NULL) {
    for(i = 0; i < n_recv_node; i++) {
      recv_global_id[i] = recv_global_id_local[i];
    }
  }
  if(recv_domain_org != NULL) {
    for(i = 0; i < n_recv_node; i++) {
      recv_domain_org[i] = recv_domain_org_local[i];
    }
  }

  /* メモリ解放 */
  monolis_dealloc_I_1d(&domain_id_org);
  monolis_dealloc_I_1d(&recv_global_id_local);
  monolis_dealloc_I_1d(&recv_domain_new);
  monolis_dealloc_I_1d(&recv_domain_org_local);
  monolis_dealloc_I_1d(&send_edge);
  monolis_dealloc_I_1d(&recv_edge);
  monolis_dealloc_I_1d(&is_merge_node);
  monolis_dealloc_I_1d(&is_merge_edge);
  monolis_dealloc_I_1d(&global_id_tmp);
  monolis_dealloc_I_1d(&recv_global_id_tmp);
  monolis_dealloc_I_1d(&recv_global_id_used);
  monolis_dealloc_I_2d(&my_edge, 2, n_my_edge);
  monolis_dealloc_I_1d(&ids);
  monolis_dealloc_I_1d(&perm);
}

void gedatsu_dlb_get_new_nodal_graph(
  GEDATSU_GRAPH* graph_tmp,
  GEDATSU_GRAPH* graph_new,
  MONOLIS_COM* com)
{
  int my_rank, n_vertex, n_edge, i;
  int n_vertex_ovl, n_edge_ovl, n_edge_internal;
  int* perm = NULL;
  int* iperm = NULL;
  int* ids = NULL;
  int* OVL_vertex_id = NULL;
  int** edge = NULL;

  my_rank = monolis_mpi_get_local_my_rank(com->comm);

  /* internal region */
  gedatsu_graph_get_n_vertex_in_internal_region(graph_tmp, my_rank, &n_vertex);

  if(n_vertex == 0) {
    monolis_std_log_string("gedatsu_get_parted_graph_main");
    monolis_std_log_string("n_vertex equals zero");
  }

  graph_new->n_internal_vertex = n_vertex;

  gedatsu_graph_set_n_vertex(graph_new, n_vertex);

  gedatsu_graph_get_n_edge_in_internal_region(graph_tmp, my_rank, &n_edge_internal);

  gedatsu_graph_get_vertex_id_in_internal_region(graph_tmp, my_rank, graph_new->vertex_id);

  if(n_edge_internal == 0) return;

  ids = monolis_alloc_I_1d(ids, graph_new->n_vertex);
  perm = monolis_alloc_I_1d(perm, graph_new->n_vertex);
  iperm = monolis_alloc_I_1d(iperm, graph_new->n_vertex);

  monolis_get_sequence_array_I(perm, graph_new->n_vertex, 1, 1);
  
  /* idsにgraph_new->vertex_idをコピー */
  for(i = 0; i < graph_new->n_vertex; i++) {
    ids[i] = graph_new->vertex_id[i];
  }
  
  monolis_qsort_I_2d(ids, perm, graph_new->n_vertex, 1, graph_new->n_internal_vertex);

  for(i = 0; i < graph_new->n_vertex; i++) {
    iperm[perm[i] - 1] = i + 1; /* 1-based indexing adjustment */
  }

  edge = monolis_alloc_I_2d(edge, 2, n_edge_internal);

  gedatsu_graph_get_edge_in_internal_region(graph_tmp, my_rank, edge);

  for(i = 0; i < n_edge_internal; i++) {
    edge[0][i] = iperm[edge[0][i] - 1]; /* 1-based to 0-based then back to 1-based */
    edge[1][i] = iperm[edge[1][i] - 1];
  }

  gedatsu_graph_set_edge(graph_new, n_edge_internal, edge, 1); /* true = 1 */

  /* overlap region */
  gedatsu_graph_get_n_vertex_in_overlap_region(graph_tmp, my_rank, &n_vertex_ovl);

  if(n_vertex_ovl == 0) {
    /* メモリ解放 */
    monolis_dealloc_I_1d(&ids);
    monolis_dealloc_I_1d(&perm);
    monolis_dealloc_I_1d(&iperm);
    monolis_dealloc_I_2d(&edge, 2, n_edge_internal);
    return;
  }

  gedatsu_graph_get_n_edge_in_overlap_region(graph_tmp, my_rank, &n_edge_ovl);

  OVL_vertex_id = monolis_alloc_I_1d(OVL_vertex_id, n_vertex_ovl);

  gedatsu_graph_get_vertex_id_in_overlap_region(graph_tmp, my_rank, OVL_vertex_id);

  gedatsu_graph_add_n_vertex_with_vertex_id(graph_new, n_vertex_ovl, OVL_vertex_id);

  if(n_edge_ovl == 0) {
    /* メモリ解放 */
    monolis_dealloc_I_1d(&ids);
    monolis_dealloc_I_1d(&perm);
    monolis_dealloc_I_1d(&iperm);
    monolis_dealloc_I_1d(&OVL_vertex_id);
    monolis_dealloc_I_2d(&edge, 2, n_edge_internal);
    return;
  }

  monolis_dealloc_I_1d(&perm);
  monolis_dealloc_I_1d(&iperm);
  perm = monolis_alloc_I_1d(perm, graph_new->n_vertex);
  iperm = monolis_alloc_I_1d(iperm, graph_new->n_vertex);
  
  monolis_get_sequence_array_I(perm, graph_new->n_vertex, 1, 1);
  
  monolis_qsort_I_2d(graph_new->vertex_id, perm, graph_new->n_vertex, 1, graph_new->n_internal_vertex);
  monolis_qsort_I_2d(graph_new->vertex_id, perm, graph_new->n_vertex, 
    graph_new->n_internal_vertex + 1, graph_new->n_vertex);

  for(i = 0; i < graph_new->n_vertex; i++) {
    iperm[perm[i] - 1] = i + 1; /* 1-based indexing adjustment */
  }

  /* 既存のedgeを解放し、新しいサイズで再割り当て */
  monolis_dealloc_I_2d(&edge, 2, n_edge_internal);
  edge = monolis_alloc_I_2d(edge, 2, n_edge_ovl);

  gedatsu_graph_get_edge_in_overlap_region(graph_tmp, my_rank, edge);

  for(i = 0; i < n_edge_ovl; i++) {
    edge[0][i] = iperm[edge[0][i] - 1]; /* 1-based to 0-based then back to 1-based */
    edge[1][i] = iperm[edge[1][i] - 1];
  }

  gedatsu_graph_add_edge(graph_new, n_edge_ovl, edge, 1); /* true = 1 */

  /* メモリ解放 */
  monolis_dealloc_I_1d(&ids);
  monolis_dealloc_I_1d(&perm);
  monolis_dealloc_I_1d(&iperm);
  monolis_dealloc_I_1d(&OVL_vertex_id);
  monolis_dealloc_I_2d(&edge, 2, n_edge_ovl);
}

void gedatsu_dlb_get_nodal_graph_comm_table_modify(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph_new,
  int* recv_global_id,
  int* recv_domain_org,
  MONOLIS_COM* com)
{
  int i, n_recv_node, id, pos, my_rank;
  int* ids = NULL;
  int* perm = NULL;

  my_rank = monolis_mpi_get_local_my_rank(com->comm);

  n_recv_node = dlb->COM_node.recv_index[dlb->COM_node.recv_n_neib];

  ids = monolis_alloc_I_1d(ids, graph_new->n_vertex);
  perm = monolis_alloc_I_1d(perm, graph_new->n_vertex);

  monolis_get_sequence_array_I(perm, graph_new->n_vertex, 1, 1);

  /* idsにgraph_new->vertex_idをコピー */
  for(i = 0; i < graph_new->n_vertex; i++) {
    ids[i] = graph_new->vertex_id[i];
  }

  monolis_qsort_I_2d(ids, perm, graph_new->n_vertex, 1, graph_new->n_vertex);

  for(i = 0; i < n_recv_node; i++) {
    id = recv_global_id[i];
    monolis_bsearch_I(ids, graph_new->n_vertex, 1, graph_new->n_vertex, id, &pos);

    if(pos == -1 || recv_domain_org[i] == my_rank) {
      dlb->COM_node.recv_item[i] = -1;
    } else {
      dlb->COM_node.recv_item[i] = perm[pos - 1]; /* 1-based to 0-based */
    }
  }

  /* メモリ解放 */
  monolis_dealloc_I_1d(&ids);
  monolis_dealloc_I_1d(&perm);
}