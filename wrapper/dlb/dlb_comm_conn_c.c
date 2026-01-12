#include <stdlib.h>
#include <stdbool.h>
#include "dlb_comm_conn_c.h"
#include "monolis_utils.h"

/* 動的負荷分散のための通信テーブル作成（付随グラフ） */
void gedatsu_dlb_get_conn_graph_comm_table(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* nodal_graph,
  GEDATSU_GRAPH* conn_graph,
  MONOLIS_COM* com)
{
  GEDATSU_UPDATE_DB* update_db = NULL;
  int* is_send_nodal_vertex = NULL;
  int* domain_id_org = NULL;
  int* send_n_node_list = NULL;
  int* recv_n_node_list = NULL;
  int* send_n_edge_list = NULL;
  int* recv_n_edge_list = NULL;
  int i, comm_size, my_rank, no_use;

  /* 送信計算点の情報取得 */
  my_rank = monolis_mpi_get_local_my_rank(com->comm);
  comm_size = monolis_mpi_get_local_comm_size(com->comm);

  gedatsu_dlb_get_domain_id_org(nodal_graph, com, &domain_id_org);

  update_db = (GEDATSU_UPDATE_DB*)malloc(sizeof(GEDATSU_UPDATE_DB) * comm_size);
  for(i = 0; i < comm_size; i++) {
    update_db[i].n_send_node = 0;
    update_db[i].n_send_edge = 0;
    update_db[i].is_send_node = NULL;
    update_db[i].is_send_edge = NULL;
  }

  for(i = 0; i < comm_size; i++) {
    if(my_rank == i) continue;
    
    /* 各領域番号に送る要素とエッジ数を格納 */
    is_send_nodal_vertex = monolis_alloc_I_1d(is_send_nodal_vertex, nodal_graph->n_vertex);
    gedatsu_dlb_get_n_move_vertex(nodal_graph, &no_use, 
      is_send_nodal_vertex, domain_id_org, my_rank, i);

    update_db[i].is_send_node = monolis_alloc_I_1d(update_db[i].is_send_node, conn_graph->n_vertex);
    update_db[i].is_send_edge = monolis_alloc_I_1d(update_db[i].is_send_edge, conn_graph->index[conn_graph->n_vertex]);
    
    gedatsu_dlb_get_n_move_connectivity(conn_graph, is_send_nodal_vertex,
      &update_db[i].n_send_node, update_db[i].is_send_node,
      &update_db[i].n_send_edge, update_db[i].is_send_edge);

    monolis_dealloc_I_1d(&is_send_nodal_vertex);
  }

  /* 送信計算点（要素）の全体情報取得 */
  send_n_node_list = monolis_alloc_I_1d(send_n_node_list, comm_size);
  recv_n_node_list = monolis_alloc_I_1d(recv_n_node_list, comm_size);

  for(i = 0; i < comm_size; i++) {
    send_n_node_list[i] = update_db[i].n_send_node;
  }

  for(i = 0; i < comm_size; i++) {
    recv_n_node_list[i] = send_n_node_list[i];
  }
  monolis_alltoall_I1(comm_size, recv_n_node_list, com->comm);

  /* エッジ（コネクティビティ）の全体情報取得 */
  send_n_edge_list = monolis_alloc_I_1d(send_n_edge_list, comm_size);
  recv_n_edge_list = monolis_alloc_I_1d(recv_n_edge_list, comm_size);

  for(i = 0; i < comm_size; i++) {
    send_n_edge_list[i] = update_db[i].n_send_edge;
  }

  for(i = 0; i < comm_size; i++) {
    recv_n_edge_list[i] = send_n_edge_list[i];
  }
  monolis_alltoall_I1(comm_size, recv_n_edge_list, com->comm);

  gedatsu_dlb_generate_nodal_graph_comm_table(dlb, conn_graph, update_db,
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

/* 動的負荷分散のためのグラフ構造アップデート */
void gedatsu_dlb_get_temporary_conn_graph(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* nodal_graph_org,
  GEDATSU_GRAPH* nodal_graph_new,
  GEDATSU_GRAPH* conn_graph_org,
  GEDATSU_GRAPH* conn_graph_new,
  int* recv_global_id,
  MONOLIS_COM* com)
{
  GEDATSU_GRAPH graph_temp;
  int n_recv_node, n_recv_edge, n_send_edge, n_recv_conn;
  int n_merge_edge, n_item;
  int i, j, jS, jE, in, jn, i1, my_rank, id1, id2;
  int* send_edge = NULL;
  int* recv_edge = NULL;
  int* is_merge_edge = NULL;
  int* global_conn_id_tmp = NULL;
  int* recv_conn_index = NULL;
  int* recv_conn_item = NULL;
  int* recv_global_id_tmp = NULL;
  int* recv_global_id_used = NULL;
  int* is_dup = NULL;
  bool is_move_tmp;

  /* 初期化 */
  graph_temp.n_vertex = 0;
  graph_temp.vertex_id = NULL;
  graph_temp.index = NULL;
  graph_temp.item = NULL;

  my_rank = monolis_mpi_get_local_my_rank(com->comm);

  /* 計算点の送受信 */
  n_recv_node = dlb->COM_node.recv_index[dlb->COM_node.recv_n_neib];

  /* recv_global_id is assumed to be pre-allocated by caller */

  monolis_SendRecv_I(dlb->COM_node.send_n_neib, dlb->COM_node.send_neib_pe,
    dlb->COM_node.recv_n_neib, dlb->COM_node.recv_neib_pe,
    dlb->COM_node.send_index, dlb->COM_node.send_item,
    dlb->COM_node.recv_index, dlb->COM_node.recv_item,
    conn_graph_org->vertex_id, recv_global_id, 1, dlb->COM_node.comm);

  /* エッジの送受信 */
  n_send_edge = conn_graph_org->index[conn_graph_org->n_vertex];
  n_recv_edge = dlb->COM_edge.recv_index[dlb->COM_edge.recv_n_neib];

  send_edge = monolis_alloc_I_1d(send_edge, 2 * n_send_edge);
  recv_edge = monolis_alloc_I_1d(recv_edge, 2 * n_recv_edge);

  for(i = 0; i < conn_graph_org->n_vertex; i++) {
    jS = conn_graph_org->index[i];
    jE = conn_graph_org->index[i + 1];
    for(j = jS; j < jE; j++) {
      in = conn_graph_org->item[j] - 1; /* 0-based indexing */
      send_edge[2*j] = conn_graph_org->vertex_id[i];
      send_edge[2*j + 1] = nodal_graph_org->vertex_id[in];
    }
  }

  monolis_SendRecv_I(dlb->COM_edge.send_n_neib, dlb->COM_edge.send_neib_pe,
    dlb->COM_edge.recv_n_neib, dlb->COM_edge.recv_neib_pe,
    dlb->COM_edge.send_index, dlb->COM_edge.send_item,
    dlb->COM_edge.recv_index, dlb->COM_edge.recv_item,
    send_edge, recv_edge, 2, dlb->COM_edge.comm);

  /* 2次元エッジ配列をconn情報に変換 */
  if(n_recv_edge > 0) {
    n_recv_conn = 1;
    for(i = 0; i < n_recv_edge - 1; i++) {
      if(recv_edge[2*i] != recv_edge[2*(i+1)]) {
        n_recv_conn++;
      }
    }

    recv_conn_index = monolis_alloc_I_1d(recv_conn_index, n_recv_conn + 1);
    recv_conn_item = monolis_alloc_I_1d(recv_conn_item, n_recv_edge);

    n_recv_conn = 1;
    recv_conn_index[1] = 1;
    for(i = 0; i < n_recv_edge - 1; i++) {
      if(recv_edge[2*i] != recv_edge[2*(i+1)]) {
        n_recv_conn++;
        recv_conn_index[n_recv_conn] = recv_conn_index[n_recv_conn - 1] + 1;
      } else {
        recv_conn_index[n_recv_conn]++;
      }
    }

    for(i = 0; i < n_recv_edge; i++) {
      recv_conn_item[i] = recv_edge[2*i + 1];
    }
  } else {
    n_recv_conn = 0;
    recv_conn_index = monolis_alloc_I_1d(recv_conn_index, 1);
    recv_conn_item = monolis_alloc_I_1d(recv_conn_item, 1);
  }

  /* graph_temp にグローバルIDのまま結合 */
  graph_temp.n_vertex = conn_graph_org->n_vertex + n_recv_conn;

  graph_temp.vertex_id = monolis_alloc_I_1d(graph_temp.vertex_id, graph_temp.n_vertex);
  graph_temp.index = monolis_alloc_I_1d(graph_temp.index, graph_temp.n_vertex + 1);
  graph_temp.item = monolis_alloc_I_1d(graph_temp.item, n_send_edge + n_recv_edge);

  /* conn_graph_org セクション */
  for(i = 0; i < conn_graph_org->n_vertex; i++) {
    graph_temp.vertex_id[i] = conn_graph_org->vertex_id[i];
  }

  for(i = 0; i <= conn_graph_org->n_vertex; i++) {
    graph_temp.index[i] = conn_graph_org->index[i];
  }

  for(i = 0; i < n_send_edge; i++) {
    in = conn_graph_org->item[i] - 1; /* 0-based indexing */
    graph_temp.item[i] = nodal_graph_org->vertex_id[in];
  }

  /* recv_conn セクション */
  for(i = conn_graph_org->n_vertex; i < graph_temp.n_vertex; i++) {
    graph_temp.vertex_id[i] = recv_global_id[i - conn_graph_org->n_vertex];
  }

  for(i = conn_graph_org->n_vertex; i < graph_temp.n_vertex; i++) {
    graph_temp.index[i + 1] = recv_conn_index[i - conn_graph_org->n_vertex + 1] + graph_temp.index[conn_graph_org->n_vertex];
  }

  for(i = n_send_edge; i < n_send_edge + n_recv_edge; i++) {
    graph_temp.item[i] = recv_conn_item[i - n_send_edge];
  }

  /* recv_conn 中の重複削除 */
  global_conn_id_tmp = monolis_alloc_I_1d(global_conn_id_tmp, conn_graph_org->n_vertex);
  for(i = 0; i < conn_graph_org->n_vertex; i++) {
    global_conn_id_tmp[i] = conn_graph_org->vertex_id[i];
  }
  monolis_qsort_I_1d(global_conn_id_tmp, conn_graph_org->n_vertex, 1, conn_graph_org->n_vertex);

  recv_global_id_tmp = monolis_alloc_I_1d(recv_global_id_tmp, n_recv_conn);
  for(i = 0; i < n_recv_conn; i++) {
    recv_global_id_tmp[i] = recv_global_id[i];
  }
  monolis_qsort_I_1d(recv_global_id_tmp, n_recv_conn, 1, n_recv_conn);
  
  recv_global_id_used = monolis_alloc_I_1d(recv_global_id_used, n_recv_conn);
  for(i = 0; i < n_recv_conn; i++) {
    recv_global_id_used[i] = 0;
  }

  is_dup = monolis_alloc_I_1d(is_dup, graph_temp.n_vertex);
  for(i = 0; i < graph_temp.n_vertex; i++) {
    is_dup[i] = 0;
  }

  for(i = conn_graph_org->n_vertex; i < graph_temp.n_vertex; i++) {
    in = graph_temp.vertex_id[i];
    monolis_bsearch_I(global_conn_id_tmp, conn_graph_org->n_vertex, 1, conn_graph_org->n_vertex, in, &id1);
    monolis_bsearch_I(recv_global_id_tmp, n_recv_conn, 1, n_recv_conn, in, &id2);
    if(id2 != -1) {
      recv_global_id_used[id2 - 1]++; /* 1-based to 0-based */
    }
    if(id1 != -1 || (id2 != -1 && recv_global_id_used[id2 - 1] > 1)) {
      is_dup[i] = 1;
    }
  }
  monolis_dealloc_I_1d(&global_conn_id_tmp);

  /* 検索用配列の作成（nodal_graph_new のグローバル節点id） */
  global_conn_id_tmp = monolis_alloc_I_1d(global_conn_id_tmp, nodal_graph_new->n_vertex);
  for(i = 0; i < nodal_graph_new->n_vertex; i++) {
    global_conn_id_tmp[i] = nodal_graph_new->vertex_id[i];
  }
  monolis_qsort_I_1d(global_conn_id_tmp, nodal_graph_new->n_vertex, 1, nodal_graph_new->n_vertex);

  /* マージするconn数の取得 */
  is_merge_edge = monolis_alloc_I_1d(is_merge_edge, graph_temp.n_vertex);
  for(i = 0; i < graph_temp.n_vertex; i++) {
    is_merge_edge[i] = 0;
  }

  for(i = 0; i < graph_temp.n_vertex; i++) {
    if(is_dup[i] == 1) continue;
    jS = graph_temp.index[i];
    jE = graph_temp.index[i + 1];
    is_merge_edge[i] = 1;
    for(j = jS; j < jE; j++) {
      i1 = graph_temp.item[j];
      monolis_bsearch_I(global_conn_id_tmp, nodal_graph_new->n_vertex, 1, nodal_graph_new->n_vertex, i1, &id1);
      if(id1 == -1) {
        is_merge_edge[i] = 0;
        break;
      }
    }
  }

  n_merge_edge = 0;
  n_item = 0;
  for(i = 0; i < graph_temp.n_vertex; i++) {
    if(is_merge_edge[i] == 1) {
      n_merge_edge++;
      n_item += graph_temp.index[i + 1] - graph_temp.index[i];
    }
  }

  /* conn_graph_new の作成 */
  conn_graph_new->n_vertex = n_merge_edge;
  conn_graph_new->vertex_id = monolis_alloc_I_1d(conn_graph_new->vertex_id, conn_graph_new->n_vertex);
  conn_graph_new->index = monolis_alloc_I_1d(conn_graph_new->index, conn_graph_new->n_vertex + 1);
  conn_graph_new->item = monolis_alloc_I_1d(conn_graph_new->item, n_item);

  /* インデックスの初期化 */
  conn_graph_new->index[0] = 0;

  in = 0;
  jn = 0;
  for(i = 0; i < graph_temp.n_vertex; i++) {
    jS = graph_temp.index[i];
    jE = graph_temp.index[i + 1];
    if(is_merge_edge[i] == 1) {
      conn_graph_new->vertex_id[in] = graph_temp.vertex_id[i];
      conn_graph_new->index[in + 1] = conn_graph_new->index[in] + (jE - jS);
      for(j = jS; j < jE; j++) {
        conn_graph_new->item[jn] = graph_temp.item[j];
        jn++;
      }
      in++;
    }
  }

  /* メモリ解放 */
  monolis_dealloc_I_1d(&graph_temp.vertex_id);
  monolis_dealloc_I_1d(&graph_temp.index);
  monolis_dealloc_I_1d(&graph_temp.item);
  monolis_dealloc_I_1d(&send_edge);
  monolis_dealloc_I_1d(&recv_edge);
  monolis_dealloc_I_1d(&recv_conn_index);
  monolis_dealloc_I_1d(&recv_conn_item);
  monolis_dealloc_I_1d(&global_conn_id_tmp);
  monolis_dealloc_I_1d(&recv_global_id_tmp);
  monolis_dealloc_I_1d(&recv_global_id_used);
  monolis_dealloc_I_1d(&is_dup);
  monolis_dealloc_I_1d(&is_merge_edge);
}

/* オーバーラップ計算点を含む通信するエッジ数の取得 */
void gedatsu_dlb_get_n_move_connectivity(
  GEDATSU_GRAPH* graph,
  int* is_send_nodal_vertex,
  int* n_send_node,
  int* is_send_node,
  int* n_send_edge,
  int* is_send_edge)
{
  int i, j, jS, jE, jn;
  bool is_move_tmp;

  /* 初期化 */
  for(i = 0; i < graph->n_vertex; i++) {
    is_send_node[i] = 0;
  }

  for(i = 0; i < graph->n_vertex; i++) {
    jS = graph->index[i];
    jE = graph->index[i + 1];
    is_move_tmp = true;
    for(j = jS; j < jE; j++) {
      jn = graph->item[j] - 1; /* 0-based indexing */
      if(is_send_nodal_vertex[jn] == 0) {
        is_move_tmp = false;
        break;
      }
    }
    if(is_move_tmp) {
      is_send_node[i] = 1;
    }
  }

  *n_send_node = 0;
  for(i = 0; i < graph->n_vertex; i++) {
    if(is_send_node[i] == 1) {
      (*n_send_node)++;
    }
  }

  *n_send_edge = 0;
  for(i = 0; i < graph->index[graph->n_vertex]; i++) {
    is_send_edge[i] = 0;
  }

  for(i = 0; i < graph->n_vertex; i++) {
    if(is_send_node[i] == 0) continue;
    jS = graph->index[i];
    jE = graph->index[i + 1];
    for(j = jS; j < jE; j++) {
      (*n_send_edge)++;
      is_send_edge[j] = 1;
    }
  }
}

/* 更新後のグラフの通信テーブル修正 */
void gedatsu_dlb_get_conn_graph_comm_table_modify(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph_new,
  int* recv_global_id,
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

  for(i = 0; i < graph_new->n_vertex; i++) {
    ids[i] = graph_new->vertex_id[i];
  }

  monolis_qsort_I_2d(ids, perm, graph_new->n_vertex, 1, graph_new->n_vertex);

  for(i = 0; i < n_recv_node; i++) {
    id = recv_global_id[i];
    monolis_bsearch_I(ids, graph_new->n_vertex, 1, graph_new->n_vertex, id, &pos);

    if(pos == -1) {
      dlb->COM_node.recv_item[i] = -1;
    } else {
      dlb->COM_node.recv_item[i] = perm[pos - 1];
    }
  }

  /* メモリ解放 */
  monolis_dealloc_I_1d(&ids);
  monolis_dealloc_I_1d(&perm);
}