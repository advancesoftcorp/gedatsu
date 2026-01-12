/* dlb_comm_nodal_c.h */
#ifndef DLB_COMM_NODAL_C_H
#define DLB_COMM_NODAL_C_H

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
void monolis_com_finalize(MONOLIS_COM* com);
int* monolis_palloc_I_1d(int* var, int size);

/**
 * @brief 動的負荷分散のための通信テーブル作成（節点グラフ）
 * @param[in,out] dlb DLB 構造体
 * @param[in] graph グラフ構造体
 * @param[in] com COM 構造体
 * @ingroup dlb
 */
void gedatsu_dlb_get_nodal_graph_comm_table(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph,
  MONOLIS_COM* com);

/**
 * @brief データ通信のための通信テーブルの作成
 * @param[in,out] dlb DLB 構造体
 * @param[in] graph グラフ構造体
 * @param[in] update_db データベース構造体配列
 * @param[in] send_n_node_list 送信ノード数リスト
 * @param[in] recv_n_node_list 受信ノード数リスト
 * @param[in] send_n_edge_list 送信エッジ数リスト
 * @param[in] recv_n_edge_list 受信エッジ数リスト
 * @param[in] com COM 構造体
 * @ingroup dlb
 */
void gedatsu_dlb_generate_nodal_graph_comm_table(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph,
  GEDATSU_UPDATE_DB* update_db,
  int* send_n_node_list,
  int* recv_n_node_list,
  int* send_n_edge_list,
  int* recv_n_edge_list,
  MONOLIS_COM* com);

/**
 * @brief 動的負荷分散のためのグラフ構造アップデート
 * @param[in,out] dlb DLB 構造体
 * @param[in,out] graph_org 元のグラフ構造体
 * @param[in,out] graph_tmp 一時的なグラフ構造体
 * @param[in,out] recv_global_id 受信グローバルID
 * @param[in,out] recv_domain_org 受信元領域番号
 * @param[in] com COM 構造体
 * @ingroup dlb
 */
void gedatsu_dlb_get_temporary_nodal_graph(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph_org,
  GEDATSU_GRAPH* graph_tmp,
  int* recv_global_id,
  int* recv_domain_org,
  MONOLIS_COM* com);

/**
 * @brief 更新後のグラフの取得
 * @param[in,out] graph_tmp 一時的なグラフ構造体
 * @param[in,out] graph_new 新しいグラフ構造体
 * @param[in] com COM 構造体
 * @ingroup dlb
 */
void gedatsu_dlb_get_new_nodal_graph(
  GEDATSU_GRAPH* graph_tmp,
  GEDATSU_GRAPH* graph_new,
  MONOLIS_COM* com);

/**
 * @brief 更新後のグラフの通信テーブル修正
 * @param[in,out] dlb DLB 構造体
 * @param[in,out] graph_new 新しいグラフ構造体
 * @param[in] recv_global_id 受信グローバルID
 * @param[in] recv_domain_org 受信元領域番号
 * @param[in] com COM 構造体
 * @ingroup dlb
 */
void gedatsu_dlb_get_nodal_graph_comm_table_modify(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph_new,
  int* recv_global_id,
  int* recv_domain_org,
  MONOLIS_COM* com);

/**
 * @brief オーバーラップ計算点を含む、送信する計算点数の取得
 * @param[in] graph グラフ構造体
 * @param[out] n_move_vertex 移動する頂点数
 * @param[out] is_move 移動フラグ
 * @param[in] domain_id_org 元の領域番号
 * @param[in] my_rank 自プロセスランク
 * @param[in] did 送信先領域番号
 * @ingroup dlb
 */
void gedatsu_dlb_get_n_move_vertex(
  GEDATSU_GRAPH* graph,
  int* n_move_vertex,
  int* is_move,
  int* domain_id_org,
  int my_rank,
  int did);

/**
 * @brief オーバーラップ計算点を含む、送信するエッジ数の取得
 * @param[in] graph グラフ構造体
 * @param[out] n_move_edge 移動するエッジ数
 * @param[in] is_move_node 移動する節点フラグ
 * @param[out] is_move 移動するエッジフラグ
 * @ingroup dlb
 */
void gedatsu_dlb_get_n_move_edge(
  GEDATSU_GRAPH* graph,
  int* n_move_edge,
  int* is_move_node,
  int* is_move);

/**
 * @brief 元の領域番号の取得
 * @param[in] graph グラフ構造体
 * @param[in] com COM 構造体
 * @param[out] domain_id_org 元の領域番号
 * @ingroup dlb
 */
void gedatsu_dlb_get_domain_id_org(
  GEDATSU_GRAPH* graph,
  MONOLIS_COM* com,
  int** domain_id_org);

/* External functions from graph module */
void gedatsu_graph_get_n_vertex_in_internal_region(
  GEDATSU_GRAPH* graph,
  int domain_id,
  int* n_vertex);

void gedatsu_graph_get_n_edge_in_internal_region(
  GEDATSU_GRAPH* graph,
  int domain_id,
  int* n_edge);

void gedatsu_graph_get_vertex_id_in_internal_region(
  GEDATSU_GRAPH* graph,
  int domain_id,
  int* vertex_id);

void gedatsu_graph_get_edge_in_internal_region(
  GEDATSU_GRAPH* graph,
  int domain_id,
  int** edge);

void gedatsu_graph_get_n_vertex_in_overlap_region(
  GEDATSU_GRAPH* graph,
  int domain_id,
  int* n_vertex);

void gedatsu_graph_get_n_edge_in_overlap_region(
  GEDATSU_GRAPH* graph,
  int domain_id,
  int* n_edge);

void gedatsu_graph_get_vertex_id_in_overlap_region(
  GEDATSU_GRAPH* graph,
  int domain_id,
  int* vertex_id);

void gedatsu_graph_get_edge_in_overlap_region(
  GEDATSU_GRAPH* graph,
  int domain_id,
  int** edge);

void gedatsu_graph_set_n_vertex(
  GEDATSU_GRAPH* graph,
  int n_vertex);

void gedatsu_graph_set_edge(
  GEDATSU_GRAPH* graph,
  int n_edge,
  int** edge,
  int is_sort);

void gedatsu_graph_add_n_vertex_with_vertex_id(
  GEDATSU_GRAPH* graph,
  int n_vertex,
  int* vertex_id);

void gedatsu_graph_add_edge(
  GEDATSU_GRAPH* graph,
  int n_edge,
  int** edge,
  int is_sort);

#ifdef __cplusplus
}
#endif

#endif