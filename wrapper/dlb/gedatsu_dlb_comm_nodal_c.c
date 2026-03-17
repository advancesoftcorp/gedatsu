#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include "gedatsu_dlb_comm_nodal_c.h"
#include "monolis_utils.h"

/* 動的負荷分散のための通信テーブル作成（節点グラフ） */
void gedatsu_dlb_get_nodal_graph_comm_table(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph,
  MONOLIS_COM* com)
{
  GEDATSU_UPDATE_DB* update_db = NULL;
  int* domain_id_org = NULL;
  int* send_n_list = NULL;
  int* recv_n_list = NULL;
  int* send_gid = NULL;
  int* recv_overlap_gid = NULL;
  int* all_overlap_gid = NULL;
  int* gid3 = NULL;
  int* gid4 = NULL;
  int* send_displs = NULL;
  int* recv_displs = NULL;
  int* is_stay = NULL;
  int* valid_id = NULL;
  bool* is_first = NULL;
  bool* is_use_ovl_id = NULL;
  int i, j, k, in, comm_size, my_rank, n_item, n_send;
  int n_internal_1, n_internal_2, n_external_3, n_external_4;
  int n_external, n_valid;

  /* MPI情報の取得 */
  my_rank = monolis_mpi_get_local_my_rank(com->comm);
  comm_size = monolis_mpi_get_local_comm_size(com->comm);

  /* update_dbの初期化 */
  update_db = (GEDATSU_UPDATE_DB*)calloc(comm_size, sizeof(GEDATSU_UPDATE_DB));
  
  gedatsu_dlb_get_domain_id_org(graph->n_vertex, com, &domain_id_org);

  /* 内部節点セクション */
  /* 条件 (1) による内部節点の判定 */
  n_internal_1 = 0;
  for(i = 0; i < dlb->old.n_vertex; i++) {
    if(dlb->old.vertex_domain_id[i] == my_rank) {
      n_internal_1++;
    }
  }

  /* 条件 (2) による送受信内部節点の判定 */
  /* 各領域への送信計算点の情報を取得 */
  for(i = 0; i < comm_size; i++) {
    if(i == my_rank) continue;
    update_db[i].is_send_node = monolis_alloc_I_1d(update_db[i].is_send_node, graph->n_vertex);
    gedatsu_dlb_get_move_internal_vertex(graph, &update_db[i].n_send_node, 
      update_db[i].is_send_node, domain_id_org, i);
  }

  /* 内部節点のみの送信数を数える */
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
  monolis_com_finalize(&dlb->COM_internal);
  dlb->COM_internal.comm = com->comm;

  /* send table の作成(内部節点のみ) */
  n_item = 0;
  for(i = 0; i < comm_size; i++) {
    if(send_n_list[i] != 0) {
      dlb->COM_internal.send_n_neib++;
      n_item += send_n_list[i];
    }
  }

  gedatsu_dlb_alloc_comm_table(dlb->COM_internal.send_n_neib, n_item,
    &dlb->COM_internal.send_neib_pe, &dlb->COM_internal.send_index, &dlb->COM_internal.send_item);

  in = 0;
  for(i = 0; i < comm_size; i++) {
    if(send_n_list[i] != 0) {
      dlb->COM_internal.send_neib_pe[in] = i;
      dlb->COM_internal.send_index[in + 1] = dlb->COM_internal.send_index[in] + send_n_list[i];
      in++;
    }
  }

  in = 0;
  for(i = 0; i < comm_size; i++) {
    if(update_db[i].n_send_node == 0) continue;
    for(j = 0; j < graph->n_vertex; j++) {
      if(update_db[i].is_send_node[j] == 1) {
        dlb->COM_internal.send_item[in] = j;
        in++;
      }
    }
  }

  /* recv table の作成(内部節点のみ) */
  n_internal_2 = 0;
  for(i = 0; i < comm_size; i++) {
    if(recv_n_list[i] != 0) {
      dlb->COM_internal.recv_n_neib++;
      n_internal_2 += recv_n_list[i];
    }
  }

  gedatsu_dlb_alloc_comm_table(dlb->COM_internal.recv_n_neib, n_internal_2,
    &dlb->COM_internal.recv_neib_pe, &dlb->COM_internal.recv_index, &dlb->COM_internal.recv_item);

  in = 0;
  for(i = 0; i < comm_size; i++) {
    if(recv_n_list[i] != 0) {
      dlb->COM_internal.recv_neib_pe[in] = i;
      dlb->COM_internal.recv_index[in + 1] = dlb->COM_internal.recv_index[in] + recv_n_list[i];
      in++;
    }
  }

  monolis_get_sequence_array_I(dlb->COM_internal.recv_item, n_internal_2, n_internal_1 + 1, 1);

  dlb->new_graph.n_internal_vertex = n_internal_1 + n_internal_2;

  /* 条件 (3) によるオーバーラップ節点の判定 */
  gedatsu_dlb_get_stay_overlap_vertex(graph, &n_external_3, &is_stay, my_rank);

  /* 条件 (4) によるオーバーラップ節点の判定 */
  /* グローバル ID を通信して標準通信テーブルを構築 */
  for(i = 0; i < comm_size; i++) {
    if(i == my_rank) continue;
    update_db[i].n_send_node = 0;
    for(j = 0; j < graph->n_vertex; j++) {
      update_db[i].is_send_node[j] = 0;
    }
  }

  for(i = 0; i < comm_size; i++) {
    if(i == my_rank) continue;
    gedatsu_dlb_get_move_overlap_vertex(graph, &update_db[i].n_send_node,
      update_db[i].is_send_node, domain_id_org, i);
  }

  for(i = 0; i < comm_size; i++) {
    send_n_list[i] = update_db[i].n_send_node;
  }

  for(i = 0; i < comm_size; i++) {
    recv_n_list[i] = send_n_list[i];
  }
  monolis_alltoall_I1(comm_size, recv_n_list, com->comm);

  monolis_com_finalize(&dlb->COM_overlap);
  dlb->COM_overlap.comm = com->comm;

  /* 自領域の送信オーバーラップ節点数の合計 */
  n_send = 0;
  for(i = 0; i < comm_size; i++) {
    n_send += send_n_list[i];
  }

  /* 送信するオーバーラップ節点のグローバルIDを収集 */
  if(n_send > 0) {
    send_gid = monolis_alloc_I_1d(send_gid, n_send);

    in = 0;
    for(i = 0; i < comm_size; i++) {
      if(send_n_list[i] == 0) continue;

      for(j = 0; j < graph->n_vertex; j++) {
        if(update_db[i].is_send_node[j] == 1) {
          send_gid[in] = graph->vertex_id[j];
          in++;
        }
      }
    }
  } else {
    send_gid = monolis_alloc_I_1d(send_gid, 1);
  }

  n_external_4 = 0;
  for(i = 0; i < comm_size; i++) {
    n_external_4 += recv_n_list[i];
  }

  recv_overlap_gid = monolis_alloc_I_1d(recv_overlap_gid, n_external_4);
  send_displs = monolis_alloc_I_1d(send_displs, comm_size);
  recv_displs = monolis_alloc_I_1d(recv_displs, comm_size);

  send_displs[0] = 0;
  for(i = 1; i < comm_size; i++) {
    send_displs[i] = send_displs[i-1] + send_n_list[i-1];
  }

  recv_displs[0] = 0;
  for(i = 1; i < comm_size; i++) {
    recv_displs[i] = recv_displs[i-1] + recv_n_list[i-1];
  }

  monolis_alltoall_V_I(comm_size, 
    n_send, send_gid, send_n_list, send_displs,
    n_external_4, recv_overlap_gid, recv_n_list, recv_displs, com->comm);

  /* オーバーラップ部分の重複削除 */
  /* (3) には重複はないが、(3)-(4) 間および (4) の内部で重複が起こり得る */
  all_overlap_gid = monolis_alloc_I_1d(all_overlap_gid, n_external_3 + n_external_4);
  gid3 = monolis_alloc_I_1d(gid3, n_external_3);
  gid4 = monolis_alloc_I_1d(gid4, n_external_4);

  in = 0;
  for(i = 0; i < dlb->old.n_vertex; i++) {
    if(is_stay[i]) {
      all_overlap_gid[in] = graph->vertex_id[i];
      gid3[in] = graph->vertex_id[i];
      in++;
    }
  }

  for(i = 0; i < n_external_4; i++) {
    all_overlap_gid[in] = recv_overlap_gid[i];
    in++;
  }

  for(i = 0; i < n_external_4; i++) {
    gid4[i] = recv_overlap_gid[i];
  }

  /* ソートして重複を除去・通信テーブル修正 */
  monolis_qsort_I_1d(all_overlap_gid, n_external_3 + n_external_4, 0, n_external_3 + n_external_4 - 1);
  monolis_qsort_I_1d(gid3, n_external_3, 0, n_external_3 - 1);
  monolis_qsort_I_1d(gid4, n_external_4, 0, n_external_4 - 1);
  monolis_get_uniq_array_I(gid4, n_external_4, &n_item);

  is_first = (bool*)malloc(n_external_4 * sizeof(bool));
  is_use_ovl_id = (bool*)calloc(n_external_4, sizeof(bool));
  for(i = 0; i < n_external_4; i++) {
    is_first[i] = true;
  }

  n_external = n_external_3;
  for(i = 0; i < n_external_4; i++) {
    int val = recv_overlap_gid[i];
    monolis_bsearch_I(gid3, n_external_3, 0, n_external_3 - 1, val, &j);
    monolis_bsearch_I(gid4, n_item, 0, n_item - 1, val, &k);

    if(j == -1 && is_first[k]) {
      is_first[k] = false;
      is_use_ovl_id[i] = true;
      n_external++;
    }
  }

  /* グラフをマージ */
  dlb->new_graph.n_vertex = dlb->new_graph.n_internal_vertex + n_external;

  dlb->old.vertex_id = monolis_alloc_I_1d(dlb->old.vertex_id, dlb->old.n_vertex);
  dlb->new_graph.vertex_id = monolis_alloc_I_1d(dlb->new_graph.vertex_id, dlb->new_graph.n_vertex);
  for(i = 0; i < graph->n_vertex; i++) {
    dlb->old.vertex_id[i] = graph->vertex_id[i];
  }

  dlb->perm = monolis_alloc_I_1d(dlb->perm, dlb->old.n_vertex);
  for(i = 0; i < dlb->old.n_vertex; i++) {
    dlb->perm[i] = -1;
  }

  /* 条件 (1) */
  in = 0;
  for(i = 0; i < dlb->old.n_vertex; i++) {
    if(dlb->old.vertex_domain_id[i] == my_rank) {
      dlb->new_graph.vertex_id[in] = dlb->old.vertex_id[i];
      dlb->perm[i] = in;
      in++;
    }
  }

  /* 条件 (2) */
  monolis_SendRecv_I_c_main(
    dlb->old.n_vertex, dlb->new_graph.n_vertex, 1, 
    dlb->old.vertex_id, dlb->new_graph.vertex_id, dlb->COM_internal.comm,
    dlb->COM_internal.recv_n_neib, dlb->COM_internal.recv_index[dlb->COM_internal.recv_n_neib],
    dlb->COM_internal.recv_neib_pe, dlb->COM_internal.recv_index, dlb->COM_internal.recv_item,
    dlb->COM_internal.send_n_neib, dlb->COM_internal.send_index[dlb->COM_internal.send_n_neib],
    dlb->COM_internal.send_neib_pe, dlb->COM_internal.send_index, dlb->COM_internal.send_item);

  /* 条件 (3) */
  in = dlb->new_graph.n_internal_vertex;
  for(i = 0; i < dlb->old.n_vertex; i++) {
    if(is_stay[i]) {
      dlb->new_graph.vertex_id[in] = dlb->old.vertex_id[i];
      in++;
    }
  }

  /* 条件 (4) */
  for(i = 0; i < n_external_4; i++) {
    if(is_use_ovl_id[i]) {
      dlb->new_graph.vertex_id[in] = recv_overlap_gid[i];
      in++;
    }
  }

  /* halo 通信の構築 */
  monolis_com_get_comm_table_parallel(
    dlb->new_graph.n_internal_vertex,
    dlb->new_graph.n_vertex,
    dlb->new_graph.vertex_id,
    &dlb->COM_overlap);

  /* 重複チェック（修正後は重複がない） */
  valid_id = monolis_alloc_I_1d(valid_id, dlb->new_graph.n_vertex);
  for(i = 0; i < dlb->new_graph.n_vertex; i++) {
    valid_id[i] = dlb->new_graph.vertex_id[i];
  }
  monolis_qsort_I_1d(valid_id, dlb->new_graph.n_vertex, 0, dlb->new_graph.n_vertex - 1);
  monolis_get_uniq_array_I(valid_id, dlb->new_graph.n_vertex, &n_valid);
  if(n_valid != dlb->new_graph.n_vertex) {
    fprintf(stderr, "ERROR: gedatsu_dlb_get_nodal_graph_comm_table on %d\n", monolis_mpi_get_global_my_rank());
    fprintf(stderr, "Global ID duplication\n");
    exit(1);
  }

  /* メモリ解放 */
  for(i = 0; i < comm_size; i++) {
    if(update_db[i].is_send_node) monolis_dealloc_I_1d(&update_db[i].is_send_node);
  }
  free(update_db);
  monolis_dealloc_I_1d(&domain_id_org);
  monolis_dealloc_I_1d(&send_n_list);
  monolis_dealloc_I_1d(&recv_n_list);
  monolis_dealloc_I_1d(&send_gid);
  monolis_dealloc_I_1d(&recv_overlap_gid);
  monolis_dealloc_I_1d(&all_overlap_gid);
  monolis_dealloc_I_1d(&gid3);
  monolis_dealloc_I_1d(&gid4);
  monolis_dealloc_I_1d(&send_displs);
  monolis_dealloc_I_1d(&recv_displs);
  monolis_dealloc_I_1d(&valid_id);
  if(is_stay) free(is_stay);
  if(is_first) free(is_first);
  if(is_use_ovl_id) free(is_use_ovl_id);
}

/* 元の領域番号の取得 */
void gedatsu_dlb_get_domain_id_org(
  int n,
  MONOLIS_COM* com,
  int** domain_id_org)
{
  int my_rank, i;
  double tcomm;

  *domain_id_org = monolis_alloc_I_1d(*domain_id_org, n);

  my_rank = monolis_mpi_get_local_my_rank(com->comm);

  for(i = 0; i < n; i++) {
    (*domain_id_org)[i] = my_rank;
  }

  monolis_mpi_update_I(com, n, 1, *domain_id_org);
}

/* 内部計算点のうち、送信する計算点数の取得 */
void gedatsu_dlb_get_move_internal_vertex(
  GEDATSU_GRAPH* graph,
  int* n_move_vertex,
  int* is_move,
  int* domain_id_org,
  int did)
{
  int i, j, in, jS, jE;
  bool* is_external_neib = NULL;

  /* 内部節点として送信する計算点を判定 */
  is_external_neib = (bool*)calloc(graph->n_vertex, sizeof(bool));

  for(i = 0; i < graph->n_vertex; i++) {
    if(domain_id_org[i] == did) {
      jS = graph->index[i];
      jE = graph->index[i + 1];
      for(j = jS; j < jE; j++) {
        in = graph->item[j];
        is_external_neib[in] = true;
      }
    }
  }

  for(i = 0; i < graph->n_internal_vertex; i++) {
    if(graph->vertex_domain_id[i] == did && !is_external_neib[i]) {
      is_move[i] = 1;
    }
  }

  *n_move_vertex = 0;
  for(i = 0; i < graph->n_internal_vertex; i++) {
    if(is_move[i] == 1) (*n_move_vertex)++;
  }

  free(is_external_neib);
}

/* 外部計算点のうち、送信する計算点数の取得 */
void gedatsu_dlb_get_move_overlap_vertex(
  GEDATSU_GRAPH* graph,
  int* n_move_vertex,
  int* is_move,
  int* domain_id_org,
  int did)
{
  int i, j, in, jS, jE;

  /* is_moveを初期化 */
  for(i = 0; i < graph->n_vertex; i++) {
    is_move[i] = 0;
  }

  /* 更新後の rank_n の外点 */
  for(i = 0; i < graph->n_internal_vertex; i++) {
    if(domain_id_org[i] != did && graph->vertex_domain_id[i] == did) {
      jS = graph->index[i];
      jE = graph->index[i + 1];
      for(j = jS; j < jE; j++) {
        in = graph->item[j];
        if(graph->vertex_domain_id[in] != did) {
          is_move[in] = 1;
        }
      }
    }
  }

  *n_move_vertex = 0;
  for(i = 0; i < graph->n_vertex; i++) {
    if(is_move[i] == 1) (*n_move_vertex)++;
  }
}

/* 外部計算点のうち、維持する計算点数の取得 */
void gedatsu_dlb_get_stay_overlap_vertex(
  GEDATSU_GRAPH* graph,
  int* n_stay_vertex,
  int** is_stay,
  int my_rank)
{
  int i, j, jS, jE, jn;

  *is_stay = (int*)calloc(graph->n_vertex, sizeof(int));

  for(i = 0; i < graph->n_vertex; i++) {
    if(graph->vertex_domain_id[i] != my_rank) continue;

    jS = graph->index[i];
    jE = graph->index[i + 1];
    for(j = jS; j < jE; j++) {
      jn = graph->item[j];
      if(graph->vertex_domain_id[jn] != my_rank) {
        (*is_stay)[jn] = 1;
      }
    }
  }

  *n_stay_vertex = 0;
  for(i = 0; i < graph->n_vertex; i++) {
    if((*is_stay)[i]) (*n_stay_vertex)++;
  }
}

/* 通信テーブルのメモリ割り当て */
void gedatsu_dlb_alloc_comm_table(
  int n_neib,
  int n_item,
  int** neib_pe,
  int** index,
  int** item)
{
  if(n_neib == 0) {
    *neib_pe = monolis_alloc_I_1d(*neib_pe, 1);
    *index = monolis_alloc_I_1d(*index, 2);
    *item = monolis_alloc_I_1d(*item, 1);
  } else {
    *neib_pe = monolis_alloc_I_1d(*neib_pe, n_neib);
    *index = monolis_alloc_I_1d(*index, n_neib + 1);
    *item = monolis_alloc_I_1d(*item, n_item);
  }
}
