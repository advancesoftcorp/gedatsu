/* dlb_comm_conn_c.h */
#ifndef DLB_COMM_CONN_C_H
#define DLB_COMM_CONN_C_H

#ifdef __cplusplus
extern "C" {
#endif

#include "gedatsu_def_graph_c.h"
#include "gedatsu_def_dlb_c.h"
#include "monolis_utils.h"

/* External function prototypes */
void monolis_alltoall_I1(int n, int* data, int comm);
void monolis_SendRecv_I(
  int send_n_neib, int* send_neib_pe,
  int recv_n_neib, int* recv_neib_pe,
  int* send_index, int* send_item,
  int* recv_index, int* recv_item,
  int* send_data, int* recv_data, int ndof, int comm);

/**
 * @brief 動的負荷分散のための通信テーブル作成（付随グラフ）
 * @param[out] dlb DLB 構造体
 * @param[in] nodal_graph 節点グラフ構造体
 * @param[in] conn_graph 接続性グラフ構造体
 * @param[in] com COM 構造体
 * @ingroup dlb
 */
void gedatsu_dlb_get_conn_graph_comm_table(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* nodal_graph,
  GEDATSU_GRAPH* conn_graph,
  MONOLIS_COM* com);

/**
 * @brief 動的負荷分散のためのグラフ構造アップデート
 * @param[in,out] dlb DLB 構造体
 * @param[in,out] nodal_graph_org 元の節点グラフ構造体
 * @param[in,out] nodal_graph_new 新しい節点グラフ構造体
 * @param[in,out] conn_graph_org 元の接続性グラフ構造体
 * @param[in,out] conn_graph_new 新しい接続性グラフ構造体
 * @param[in] recv_global_id 受信グローバルID
 * @param[in] com COM 構造体
 * @ingroup dlb
 */
void gedatsu_dlb_get_temporary_conn_graph(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* nodal_graph_org,
  GEDATSU_GRAPH* nodal_graph_new,
  GEDATSU_GRAPH* conn_graph_org,
  GEDATSU_GRAPH* conn_graph_new,
  int* recv_global_id,
  MONOLIS_COM* com);

/**
 * @brief オーバーラップ計算点を含む通信するエッジ数の取得
 * @param[in] graph グラフ構造体
 * @param[in] is_send_nodal_vertex 送信する節点フラグ
 * @param[out] n_send_node 送信する要素数
 * @param[out] is_send_node 送信する要素フラグ
 * @param[out] n_send_edge 送信するエッジ数
 * @param[out] is_send_edge 送信するエッジフラグ
 * @ingroup dlb
 */
void gedatsu_dlb_get_n_move_connectivity(
  GEDATSU_GRAPH* graph,
  int* is_send_nodal_vertex,
  int* n_send_node,
  int* is_send_node,
  int* n_send_edge,
  int* is_send_edge);

/**
 * @brief 更新後のグラフの通信テーブル修正
 * @param[in,out] dlb DLB 構造体
 * @param[in,out] graph_new 新しいグラフ構造体
 * @param[in] recv_global_id 受信グローバルID
 * @param[in] com COM 構造体
 * @ingroup dlb
 */
void gedatsu_dlb_get_conn_graph_comm_table_modify(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph_new,
  int* recv_global_id,
  MONOLIS_COM* com);

/* External function from dlb_comm_nodal_c.h */
void gedatsu_dlb_get_domain_id_org(
  GEDATSU_GRAPH* graph,
  MONOLIS_COM* com,
  int** domain_id_org);

void gedatsu_dlb_get_n_move_vertex(
  GEDATSU_GRAPH* graph,
  int* n_move_vertex,
  int* is_move,
  int* domain_id_org,
  int my_rank,
  int did);

void gedatsu_dlb_generate_nodal_graph_comm_table(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph,
  GEDATSU_UPDATE_DB* update_db,
  int* send_n_node_list,
  int* recv_n_node_list,
  int* send_n_edge_list,
  int* recv_n_edge_list,
  MONOLIS_COM* com);

#ifdef __cplusplus
}
#endif

#endif