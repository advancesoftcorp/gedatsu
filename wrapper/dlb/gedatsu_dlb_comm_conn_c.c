#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include "gedatsu_dlb_comm_conn_c.h"
#include "gedatsu_dlb_comm_nodal_c.h"
#include "monolis_utils.h"

/* 動的負荷分散のための通信テーブル作成（付随グラフ） */
void gedatsu_dlb_get_conn_graph_comm_table(
  GEDATSU_DLB* dlb_node,
  GEDATSU_DLB* dlb_conn,
  GEDATSU_GRAPH* graph,
  MONOLIS_COM* com)
{
  GEDATSU_UPDATE_DB* update_db = NULL;
  int* domain_id_org = NULL;
  int* send_n_list = NULL;
  int* recv_n_list = NULL;
  int* vertex_id_tmp = NULL;
  int* valid_id = NULL;
  bool* is_stay_conn = NULL;
  bool* is_internal_conn = NULL;
  bool* is_used = NULL;
  int i, j, in, jn, jS, jE, n_item, comm_size, my_rank, n_stay;
  int n_item_valid, idx;
  bool is_stay;

  /* MPI情報の取得 */
  my_rank = monolis_mpi_get_local_my_rank(com->comm);
  comm_size = monolis_mpi_get_local_comm_size(com->comm);

  /* update_dbの初期化 */
  update_db = (GEDATSU_UPDATE_DB*)calloc(comm_size, sizeof(GEDATSU_UPDATE_DB));

  dlb_conn->old.n_vertex = graph->n_vertex;
  dlb_conn->old.vertex_id = monolis_alloc_I_1d(dlb_conn->old.vertex_id, dlb_conn->old.n_vertex);
  for(i = 0; i < graph->n_vertex; i++) {
    dlb_conn->old.vertex_id[i] = graph->vertex_id[i];
  }

  is_stay_conn = (bool*)calloc(dlb_conn->old.n_vertex, sizeof(bool));

  gedatsu_dlb_get_domain_id_org(dlb_node->old.n_vertex, com, &domain_id_org);

  /* 条件 (1) による要素の判定 */
  n_stay = 0;
  for(i = 0; i < graph->n_vertex; i++) {
    jS = graph->index[i];
    jE = graph->index[i + 1];
    is_stay = false;
    
    for(j = jS; j < jE; j++) {
      in = graph->item[j];
      jn = dlb_node->old.vertex_domain_id[in];
      if(jn == my_rank) {
        is_stay = true;
      }
    }
    
    if(is_stay) {
      is_stay_conn[i] = true;
      n_stay++;
    }
  }

  /* 条件 (2) による要素の判定 */
  is_internal_conn = (bool*)calloc(dlb_conn->old.n_vertex, sizeof(bool));

  monolis_get_bool_list_of_internal_connetivity(
    com,
    dlb_node->old.n_vertex,
    graph->n_vertex,
    graph->index,
    graph->item,
    is_internal_conn);

  for(i = 0; i < comm_size; i++) {
    if(my_rank == i) continue;

    /* 各領域番号に送る要素数を格納 */
    update_db[i].is_send_node = monolis_alloc_I_1d(update_db[i].is_send_node, graph->n_vertex);
    gedatsu_dlb_get_move_connectivity(graph, &update_db[i].n_send_node, update_db[i].is_send_node,
      is_internal_conn, dlb_node->old.vertex_domain_id, i);
  }

  /* 送信計算要素の全体の送信個数取得 */
  send_n_list = monolis_alloc_I_1d(send_n_list, comm_size);
  recv_n_list = monolis_alloc_I_1d(recv_n_list, comm_size);

  for(i = 0; i < comm_size; i++) {
    send_n_list[i] = update_db[i].n_send_node;
  }

  for(i = 0; i < comm_size; i++) {
    recv_n_list[i] = send_n_list[i];
  }
  monolis_alltoall_I1(comm_size, recv_n_list, com->comm);

  /* COM_internal構造体の初期化 */
  monolis_com_finalize(&dlb_conn->COM_internal);
  dlb_conn->COM_internal.comm = com->comm;

  /* send table の作成 */
  n_item = 0;
  for(i = 0; i < comm_size; i++) {
    if(send_n_list[i] != 0) {
      dlb_conn->COM_internal.send_n_neib++;
      n_item += send_n_list[i];
    }
  }

  gedatsu_dlb_alloc_comm_table(dlb_conn->COM_internal.send_n_neib, n_item,
    &dlb_conn->COM_internal.send_neib_pe, &dlb_conn->COM_internal.send_index, &dlb_conn->COM_internal.send_item);

  in = 0;
  for(i = 0; i < comm_size; i++) {
    if(send_n_list[i] != 0) {
      dlb_conn->COM_internal.send_neib_pe[in] = i;
      dlb_conn->COM_internal.send_index[in + 1] = dlb_conn->COM_internal.send_index[in] + send_n_list[i];
      in++;
    }
  }

  in = 0;
  for(i = 0; i < comm_size; i++) {
    if(update_db[i].n_send_node == 0) continue;
    for(j = 0; j < graph->n_vertex; j++) {
      if(update_db[i].is_send_node[j] == 1) {
        dlb_conn->COM_internal.send_item[in] = j + 1; /* C: 0-origin -> Fortran: 1-origin */
        in++;
      }
    }
  }

  /* recv table の作成 */
  n_item = 0;
  for(i = 0; i < comm_size; i++) {
    if(recv_n_list[i] != 0) {
      dlb_conn->COM_internal.recv_n_neib++;
      n_item += recv_n_list[i];
    }
  }

  gedatsu_dlb_alloc_comm_table(dlb_conn->COM_internal.recv_n_neib, n_item,
    &dlb_conn->COM_internal.recv_neib_pe, &dlb_conn->COM_internal.recv_index, &dlb_conn->COM_internal.recv_item);

  in = 0;
  for(i = 0; i < comm_size; i++) {
    if(recv_n_list[i] != 0) {
      dlb_conn->COM_internal.recv_neib_pe[in] = i;
      dlb_conn->COM_internal.recv_index[in + 1] = dlb_conn->COM_internal.recv_index[in] + recv_n_list[i];
      in++;
    }
  }

  /* データ送信側で自領域からなくなった成分を詰めるための並べ替え配列 */
  gedatsu_dlb_create_perm_array_conn(dlb_conn, graph, is_stay_conn);

  monolis_get_sequence_array_I(dlb_conn->COM_internal.recv_item, n_item, n_stay + 1, 1);

  dlb_conn->new_graph.n_vertex = n_stay + n_item;

  /* conn グローバル id アップデート */
  vertex_id_tmp = monolis_alloc_I_1d(vertex_id_tmp, dlb_conn->new_graph.n_vertex);

  in = 0;
  for(i = 0; i < graph->n_vertex; i++) {
    if(is_stay_conn[i]) {
      vertex_id_tmp[in] = dlb_conn->old.vertex_id[i];
      in++;
    }
  }

  monolis_SendRecv_I_c_main(
    dlb_conn->old.n_vertex, dlb_conn->new_graph.n_vertex, 1, 
    dlb_conn->old.vertex_id, vertex_id_tmp, dlb_conn->COM_internal.comm,
    dlb_conn->COM_internal.recv_n_neib, dlb_conn->COM_internal.recv_index[dlb_conn->COM_internal.recv_n_neib],
    dlb_conn->COM_internal.recv_neib_pe, dlb_conn->COM_internal.recv_index, dlb_conn->COM_internal.recv_item,
    dlb_conn->COM_internal.send_n_neib, dlb_conn->COM_internal.send_index[dlb_conn->COM_internal.send_n_neib],
    dlb_conn->COM_internal.send_neib_pe, dlb_conn->COM_internal.send_index, dlb_conn->COM_internal.send_item);

  /* 重複削除・通信テーブル更新 */
  is_used = (bool*)calloc(dlb_conn->new_graph.n_vertex, sizeof(bool));

  valid_id = monolis_alloc_I_1d(valid_id, dlb_conn->new_graph.n_vertex);
  for(i = 0; i < dlb_conn->new_graph.n_vertex; i++) {
    valid_id[i] = vertex_id_tmp[i];
  }
  monolis_qsort_I_1d(valid_id, dlb_conn->new_graph.n_vertex, 0, dlb_conn->new_graph.n_vertex - 1);
  n_item_valid = n_item;
  monolis_get_uniq_array_I(valid_id, dlb_conn->new_graph.n_vertex, &n_item_valid);

  for(i = 0; i < graph->n_vertex; i++) {
    if(is_stay_conn[i]) {
      in = dlb_conn->old.vertex_id[i];
      monolis_bsearch_I(valid_id, n_item_valid, 0, n_item_valid - 1, in, &idx);
      if(is_used[idx]) {
        fprintf(stderr, "ERROR in gedatsu_dlb_get_conn_graph_comm_table\n");
        exit(1);
      }
      is_used[idx] = true;
    }
  }

  for(i = 0; i < dlb_conn->COM_internal.recv_index[dlb_conn->COM_internal.recv_n_neib]; i++) {
    j = dlb_conn->COM_internal.recv_item[i];
    jn = vertex_id_tmp[j - 1]; /* 1-origin -> 0-origin */
    monolis_bsearch_I(valid_id, n_item_valid, 0, n_item_valid - 1, jn, &idx);

    if(is_used[idx]) {
      dlb_conn->COM_internal.recv_item[i] = -1;
    } else {
      is_used[idx] = true;
    }
  }

  in = n_stay;
  for(i = 0; i < dlb_conn->COM_internal.recv_index[dlb_conn->COM_internal.recv_n_neib]; i++) {
    if(dlb_conn->COM_internal.recv_item[i] == -1) continue;
    dlb_conn->COM_internal.recv_item[i] = in + 1; /* 1-origin for Fortran convention */
    in++;
  }

  /* 重複を除去した要素の構成 */
  dlb_conn->new_graph.n_internal_vertex = n_item_valid;
  dlb_conn->new_graph.n_vertex = n_item_valid;

  dlb_conn->new_graph.vertex_id = monolis_alloc_I_1d(dlb_conn->new_graph.vertex_id, dlb_conn->new_graph.n_vertex);

  in = 0;
  for(i = 0; i < graph->n_vertex; i++) {
    if(is_stay_conn[i]) {
      dlb_conn->new_graph.vertex_id[in] = dlb_conn->old.vertex_id[i];
      in++;
    }
  }

  monolis_SendRecv_I_c_main(
    dlb_conn->old.n_vertex, dlb_conn->new_graph.n_vertex, 1, 
    dlb_conn->old.vertex_id, dlb_conn->new_graph.vertex_id, dlb_conn->COM_internal.comm,
    dlb_conn->COM_internal.recv_n_neib, dlb_conn->COM_internal.recv_index[dlb_conn->COM_internal.recv_n_neib],
    dlb_conn->COM_internal.recv_neib_pe, dlb_conn->COM_internal.recv_index, dlb_conn->COM_internal.recv_item,
    dlb_conn->COM_internal.send_n_neib, dlb_conn->COM_internal.send_index[dlb_conn->COM_internal.send_n_neib],
    dlb_conn->COM_internal.send_neib_pe, dlb_conn->COM_internal.send_index, dlb_conn->COM_internal.send_item);

  /* メモリ解放 */
  for(i = 0; i < comm_size; i++) {
    if(update_db[i].is_send_node) monolis_dealloc_I_1d(&update_db[i].is_send_node);
  }
  free(update_db);
  monolis_dealloc_I_1d(&domain_id_org);
  monolis_dealloc_I_1d(&send_n_list);
  monolis_dealloc_I_1d(&recv_n_list);
  monolis_dealloc_I_1d(&vertex_id_tmp);
  monolis_dealloc_I_1d(&valid_id);
  free(is_stay_conn);
  free(is_internal_conn);
  if(is_used) free(is_used);
}

/* データ送信で自領域からなくなった成分を詰めるための並べ替え配列の作成 */
void gedatsu_dlb_create_perm_array_conn(
  GEDATSU_DLB* dlb_conn,
  GEDATSU_GRAPH* graph,
  bool* is_stay_conn)
{
  int i, in_internal;

  dlb_conn->perm = monolis_alloc_I_1d(dlb_conn->perm, graph->n_vertex);
  for(i = 0; i < graph->n_vertex; i++) {
    dlb_conn->perm[i] = -1;
  }

  in_internal = 0;
  for(i = 0; i < graph->n_vertex; i++) {
    if(is_stay_conn[i]) {
      in_internal++;
      dlb_conn->perm[i] = in_internal; /* Fortran: 1-origin */
    }
  }
}

/* 負荷分散：付随グラフ情報のアップデート（配列のメモリ再確保） */
void gedatsu_dlb_update_conn_graph_main(
  GEDATSU_DLB* dlb_node,
  GEDATSU_DLB* dlb_conn,
  GEDATSU_GRAPH* graph_org,
  GEDATSU_GRAPH* graph_new,
  MONOLIS_COM* com)
{
  GEDATSU_GRAPH graph_tmp;
  int* send_conn_gid = NULL;
  int* recv_conn_gid = NULL;
  int* send_edge_index = NULL;
  int* recv_edge_index = NULL;
  int* send_edge_item = NULL;
  int* recv_edge_item = NULL;
  int* send_item_dummy = NULL;
  int* recv_item_dummy = NULL;
  int* send_n_edge_per_elem = NULL;
  int* recv_n_edge_per_elem = NULL;
  int i, j, jS, jE, in, jn, lid, n_remain, n_recv, n_send;
  int n_send_edge, n_recv_edge, n_total_edge, n_recv_valid, n_recv_edge_valid;

  /* graph_tmpの初期化 */
  graph_tmp.n_vertex = 0;
  graph_tmp.vertex_id = NULL;
  graph_tmp.index = NULL;
  graph_tmp.item = NULL;

  /* (1) perm 配列から、自領域に残る要素を graph_org からカウント */
  n_remain = 0;
  for(i = 0; i < graph_org->n_vertex; i++) {
    if(dlb_conn->perm[i] != -1) n_remain++;
  }

  n_total_edge = 0;
  for(i = 0; i < graph_org->n_vertex; i++) {
    if(dlb_conn->perm[i] != -1) {
      n_total_edge += (graph_org->index[i + 1] - graph_org->index[i]);
    }
  }

  /* (2) dlb_conn->COM_internal の通信テーブルで、要素を送信し、受信した要素情報を graph_tmp に格納 */
  /* 送信データの準備 */
  n_send = dlb_conn->COM_internal.send_index[dlb_conn->COM_internal.send_n_neib];
  send_conn_gid = monolis_alloc_I_1d(send_conn_gid, n_send);

  /* 送信する要素のグローバルIDを収集 */
  for(i = 0; i < n_send; i++) {
    in = dlb_conn->COM_internal.send_item[i] - 1; /* Fortran: 1-origin -> C: 0-origin */
    send_conn_gid[i] = graph_org->vertex_id[in];
  }

  /* 送信するエッジ情報の準備 */
  n_send_edge = 0;
  for(i = 0; i < n_send; i++) {
    in = dlb_conn->COM_internal.send_item[i] - 1; /* Fortran: 1-origin -> C: 0-origin */
    n_send_edge += (graph_org->index[in + 1] - graph_org->index[in]);
  }

  send_edge_index = monolis_alloc_I_1d(send_edge_index, n_send + 1);
  send_edge_item = monolis_alloc_I_1d(send_edge_item, n_send_edge);

  send_edge_index[0] = 0;
  jn = 0;
  for(i = 0; i < n_send; i++) {
    in = dlb_conn->COM_internal.send_item[i] - 1; /* Fortran: 1-origin -> C: 0-origin */
    jS = graph_org->index[in];
    jE = graph_org->index[in + 1];

    for(j = jS; j < jE; j++) {
      lid = graph_org->item[j];
      send_edge_item[jn] = dlb_node->gid[lid];
      jn++;
    }
    send_edge_index[i + 1] = jn;
  }

  /* 受信データの準備 */
  n_recv = dlb_conn->COM_internal.recv_index[dlb_conn->COM_internal.recv_n_neib];
  recv_conn_gid = monolis_alloc_I_1d(recv_conn_gid, n_recv);

  /* ダミーの send_item と recv_item を作成（1から連番） */
  send_item_dummy = monolis_alloc_I_1d(send_item_dummy, n_send);
  recv_item_dummy = monolis_alloc_I_1d(recv_item_dummy, n_recv);
  monolis_get_sequence_array_I(send_item_dummy, n_send, 1, 1);
  monolis_get_sequence_array_I(recv_item_dummy, n_recv, 1, 1);

  /* 要素のグローバルIDを受信 */
  monolis_SendRecv_I_c_main(
    n_send, n_recv, 1, 
    send_conn_gid, recv_conn_gid, dlb_conn->COM_internal.comm,
    dlb_conn->COM_internal.recv_n_neib, dlb_conn->COM_internal.recv_index[dlb_conn->COM_internal.recv_n_neib],
    dlb_conn->COM_internal.recv_neib_pe, dlb_conn->COM_internal.recv_index, recv_item_dummy,
    dlb_conn->COM_internal.send_n_neib, dlb_conn->COM_internal.send_index[dlb_conn->COM_internal.send_n_neib],
    dlb_conn->COM_internal.send_neib_pe, dlb_conn->COM_internal.send_index, send_item_dummy);

  /* 各要素のエッジ数（節点数）を計算して配列に格納 */
  send_n_edge_per_elem = monolis_alloc_I_1d(send_n_edge_per_elem, n_send);
  recv_n_edge_per_elem = monolis_alloc_I_1d(recv_n_edge_per_elem, n_recv);

  for(i = 0; i < n_send; i++) {
    send_n_edge_per_elem[i] = send_edge_index[i + 1] - send_edge_index[i];
  }

  /* 各要素のエッジ数情報を送信 */
  monolis_SendRecv_I_c_main(
    n_send, n_recv, 1, 
    send_n_edge_per_elem, recv_n_edge_per_elem, dlb_conn->COM_internal.comm,
    dlb_conn->COM_internal.recv_n_neib, dlb_conn->COM_internal.recv_index[dlb_conn->COM_internal.recv_n_neib],
    dlb_conn->COM_internal.recv_neib_pe, dlb_conn->COM_internal.recv_index, recv_item_dummy,
    dlb_conn->COM_internal.send_n_neib, dlb_conn->COM_internal.send_index[dlb_conn->COM_internal.send_n_neib],
    dlb_conn->COM_internal.send_neib_pe, dlb_conn->COM_internal.send_index, send_item_dummy);

  /* 受信側のindex配列を構築 */
  recv_edge_index = monolis_alloc_I_1d(recv_edge_index, n_recv + 1);
  recv_edge_index[0] = 0;
  for(i = 0; i < n_recv; i++) {
    recv_edge_index[i + 1] = recv_edge_index[i] + recv_n_edge_per_elem[i];
  }

  /* 受信するエッジの総数を計算 */
  n_recv_edge = recv_edge_index[n_recv];

  /* エッジの item 配列を受信（可変長） */
  recv_edge_item = monolis_alloc_I_1d(recv_edge_item, n_recv_edge);
  monolis_SendRecv_V_I_c_main(
    n_send_edge, send_edge_item, n_recv_edge, recv_edge_item, 
    n_send + 1, send_edge_index, n_recv + 1, recv_edge_index,
    dlb_conn->COM_internal.comm,
    dlb_conn->COM_internal.recv_n_neib, dlb_conn->COM_internal.recv_index[dlb_conn->COM_internal.recv_n_neib],
    dlb_conn->COM_internal.recv_neib_pe, dlb_conn->COM_internal.recv_index, recv_item_dummy,
    dlb_conn->COM_internal.send_n_neib, dlb_conn->COM_internal.send_index[dlb_conn->COM_internal.send_n_neib],
    dlb_conn->COM_internal.send_neib_pe, dlb_conn->COM_internal.send_index, send_item_dummy);

  /* graph_tmp に受信データを格納 */
  graph_tmp.n_vertex = n_recv;
  graph_tmp.vertex_id = monolis_alloc_I_1d(graph_tmp.vertex_id, n_recv);
  graph_tmp.index = monolis_alloc_I_1d(graph_tmp.index, n_recv + 1);
  graph_tmp.item = monolis_alloc_I_1d(graph_tmp.item, n_recv_edge);

  for(i = 0; i < n_recv; i++) {
    graph_tmp.vertex_id[i] = recv_conn_gid[i];
  }
  for(i = 0; i <= n_recv; i++) {
    graph_tmp.index[i] = recv_edge_index[i];
  }
  for(i = 0; i < n_recv_edge; i++) {
    graph_tmp.item[i] = recv_edge_item[i];
  }

  /* (3) graph_new に graph_tmp を足す（グローバル節点番号） */
  n_recv_valid = 0;
  n_recv_edge_valid = 0;

  for(i = 0; i < n_recv; i++) {
    if(dlb_conn->COM_internal.recv_item[i] != -1) {
      n_recv_valid++;
      n_recv_edge_valid += recv_edge_index[i + 1] - recv_edge_index[i];
    }
  }

  graph_new->n_vertex = n_remain + n_recv_valid;
  n_total_edge = n_total_edge + n_recv_edge_valid;

  graph_new->vertex_id = monolis_alloc_I_1d(graph_new->vertex_id, graph_new->n_vertex);
  graph_new->index = monolis_alloc_I_1d(graph_new->index, graph_new->n_vertex + 1);
  graph_new->item = monolis_alloc_I_1d(graph_new->item, n_total_edge);

  /* 残る要素をコピー */
  in = 0;
  jn = 0;
  graph_new->index[0] = 0;
  for(i = 0; i < graph_org->n_vertex; i++) {
    if(dlb_conn->perm[i] == -1) continue;
    
    graph_new->vertex_id[in] = graph_org->vertex_id[i];

    jS = graph_org->index[i];
    jE = graph_org->index[i + 1];
    for(j = jS; j < jE; j++) {
      lid = graph_org->item[j];
      graph_new->item[jn] = dlb_node->gid[lid];
      jn++;
    }
    in++;
    graph_new->index[in] = jn;
  }

  /* 受信した要素を追加 */
  for(i = 0; i < n_recv; i++) {
    if(dlb_conn->COM_internal.recv_item[i] == -1) continue;

    graph_new->vertex_id[in] = graph_tmp.vertex_id[i];

    jS = graph_tmp.index[i];
    jE = graph_tmp.index[i + 1];
    for(j = jS; j < jE; j++) {
      graph_new->item[jn] = graph_tmp.item[j];
      jn++;
    }
    in++;
    graph_new->index[in] = jn;
  }

  /* (4) graph_new の item をグローバル節点番号からローカル節点番号に変換 */
  gedatsu_dlb_convert_conn_gid_to_lid(dlb_node, graph_new);

  /* メモリ解放 */
  monolis_dealloc_I_1d(&send_conn_gid);
  monolis_dealloc_I_1d(&recv_conn_gid);
  monolis_dealloc_I_1d(&send_edge_index);
  monolis_dealloc_I_1d(&recv_edge_index);
  monolis_dealloc_I_1d(&send_edge_item);
  monolis_dealloc_I_1d(&recv_edge_item);
  monolis_dealloc_I_1d(&send_item_dummy);
  monolis_dealloc_I_1d(&recv_item_dummy);
  monolis_dealloc_I_1d(&send_n_edge_per_elem);
  monolis_dealloc_I_1d(&recv_n_edge_per_elem);
  if(graph_tmp.vertex_id) monolis_dealloc_I_1d(&graph_tmp.vertex_id);
  if(graph_tmp.index) monolis_dealloc_I_1d(&graph_tmp.index);
  if(graph_tmp.item) monolis_dealloc_I_1d(&graph_tmp.item);
}

/* 付随グラフのitem配列をグローバルIDからローカルIDに変換 */
void gedatsu_dlb_convert_conn_gid_to_lid(
  GEDATSU_DLB* dlb_node,
  GEDATSU_GRAPH* graph)
{
  int* sorted_gid = NULL;
  int* perm = NULL;
  int i, j, jS, jE, gid, lid;

  /* 節点のグローバルIDをソートして検索用配列を作成 */
  sorted_gid = monolis_alloc_I_1d(sorted_gid, dlb_node->new_graph.n_vertex);
  perm = monolis_alloc_I_1d(perm, dlb_node->new_graph.n_vertex);

  for(i = 0; i < dlb_node->new_graph.n_vertex; i++) {
    sorted_gid[i] = dlb_node->new_graph.vertex_id[i];
  }
  monolis_get_sequence_array_I(perm, dlb_node->new_graph.n_vertex, 1, 1);
  monolis_qsort_I_2d(sorted_gid, perm, dlb_node->new_graph.n_vertex, 0, dlb_node->new_graph.n_vertex - 1);

  /* 付随グラフの各エッジについてグローバルIDをローカルIDに変換 */
  for(i = 0; i < graph->n_vertex; i++) {
    jS = graph->index[i];
    jE = graph->index[i + 1];

    for(j = jS; j < jE; j++) {
      gid = graph->item[j];

      /* バイナリサーチでグローバルIDに対応するローカルIDを検索 */
      monolis_bsearch_I(sorted_gid, dlb_node->new_graph.n_vertex, 0, dlb_node->new_graph.n_vertex - 1, gid, &lid);

      if(lid != -1) {
        graph->item[j] = perm[lid];
      } else {
        fprintf(stderr, "ERROR: gedatsu_dlb_convert_conn_gid_to_lid\n");
        fprintf(stderr, "Global ID not found: %d\n", gid);
        exit(1);
      }
    }
  }

  /* メモリ解放 */
  monolis_dealloc_I_1d(&sorted_gid);
  monolis_dealloc_I_1d(&perm);
}

/* 送信する付随グラフ要素の判定 */
void gedatsu_dlb_get_move_connectivity(
  GEDATSU_GRAPH* graph,
  int* n_send_conn,
  int* is_send_conn,
  bool* is_internal,
  int* domain_id_new,
  int did)
{
  int i, j, jS, jE, jn;
  bool is_move;

  /* is_send_connを初期化 */
  for(i = 0; i < graph->n_vertex; i++) {
    is_send_conn[i] = 0;
  }

  for(i = 0; i < graph->n_vertex; i++) {
    if(!is_internal[i]) continue;
    jS = graph->index[i];
    jE = graph->index[i + 1];
    is_move = false;
    
    for(j = jS; j < jE; j++) {
      jn = graph->item[j];
      if(domain_id_new[jn] == did) {
        is_move = true;
        break;
      }
    }
    
    if(is_move) is_send_conn[i] = 1;
  }

  *n_send_conn = 0;
  for(i = 0; i < graph->n_vertex; i++) {
    if(is_send_conn[i] == 1) (*n_send_conn)++;
  }
}
