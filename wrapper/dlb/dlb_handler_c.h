/* dlb_handler_c.h */
#ifndef DLB_HANDLER_C_H
#define DLB_HANDLER_C_H

#ifdef __cplusplus
extern "C" {
#endif

#include "gedatsu_def_graph_c.h"
#include "gedatsu_def_dlb_c.h"
#include "monolis_utils.h"
#include <complex.h>

/* External function prototypes */
void monolis_SendRecv_I(
  int send_n_neib, int* send_neib_pe,
  int recv_n_neib, int* recv_neib_pe,
  int* send_index, int* send_item,
  int* recv_index, int* recv_item,
  int* send_data, int* recv_data, int ndof, int comm);

void monolis_SendRecv_R(
  int send_n_neib, int* send_neib_pe,
  int recv_n_neib, int* recv_neib_pe,
  int* send_index, int* send_item,
  int* recv_index, int* recv_item,
  double* send_data, double* recv_data, int ndof, int comm);

void monolis_SendRecv_C(
  int send_n_neib, int* send_neib_pe,
  int recv_n_neib, int* recv_neib_pe,
  int* send_index, int* send_item,
  int* recv_index, int* recv_item,
  double complex* send_data, double complex* recv_data, int ndof, int comm);

/**
 * @brief 動的負荷分散のための事前分析
 * @param[out] dlb DLB 構造体
 * @param[in,out] graph グラフ構造体
 * @param[in] com COM 構造体
 * @param[in] n_node_wgt ノード重みの次元数
 * @param[in] node_wgt ノード重み
 * @param[in] n_edge_wgt エッジ重みの次元数
 * @param[in] edge_wgt エッジ重み
 * @ingroup dlb
 */
void gedatsu_dlb_analysis_with_weight(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph,
  MONOLIS_COM* com,
  int n_node_wgt,
  int** node_wgt,
  int n_edge_wgt,
  int** edge_wgt);

/**
 * @brief 負荷分散：ノードグラフ情報のアップデート（配列のメモリ再確保）
 * @param[in] dlb DLB 構造体
 * @param[in,out] graph_org 元のグラフ構造体
 * @param[in] com COM 構造体
 * @param[in,out] graph_new 新しいグラフ構造体
 * @ingroup dlb
 */
void gedatsu_dlb_update_nodal_graph(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph_org,
  MONOLIS_COM* com,
  GEDATSU_GRAPH* graph_new);

/**
 * @brief 負荷分散：付随グラフ情報のアップデート（配列のメモリ再確保）
 * @param[in] dlb DLB 構造体
 * @param[in,out] nodal_graph_org 元の節点グラフ構造体
 * @param[in,out] nodal_graph_new 新しい節点グラフ構造体
 * @param[in,out] conn_graph_org 元の接続性グラフ構造体
 * @param[in] com COM 構造体
 * @param[in,out] conn_graph_new 新しい接続性グラフ構造体
 * @ingroup dlb
 */
void gedatsu_dlb_update_connectivity_graph(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* nodal_graph_org,
  GEDATSU_GRAPH* nodal_graph_new,
  GEDATSU_GRAPH* conn_graph_org,
  MONOLIS_COM* com,
  GEDATSU_GRAPH* conn_graph_new);

/**
 * @brief ローカル接続性の取得
 * @param[in] nodal_graph_new 新しい節点グラフ構造体
 * @param[in,out] conn_graph_new 新しい接続性グラフ構造体
 * @ingroup dlb
 */
void gedatsi_dlb_get_local_conn(
  GEDATSU_GRAPH* nodal_graph_new,
  GEDATSU_GRAPH* conn_graph_new);

/**
 * @brief 負荷分散：1次元整数配列のアップデート（配列のメモリ再確保）
 * @param[in] dlb DLB 構造体
 * @param[in] ndof 1節点あたりの自由度
 * @param[in,out] var_org アップデート前の配列
 * @param[in,out] var_new アップデート後の配列
 * @ingroup dlb
 */
void gedatsu_dlb_update_I_1d(
  GEDATSU_DLB* dlb,
  int ndof,
  int* var_org,
  int* var_new);

/**
 * @brief 負荷分散：1次元実数配列のアップデート（配列のメモリ再確保）
 * @param[in] dlb DLB 構造体
 * @param[in] ndof 1節点あたりの自由度
 * @param[in,out] var_org アップデート前の配列
 * @param[in,out] var_new アップデート後の配列
 * @ingroup dlb
 */
void gedatsu_dlb_update_R_1d(
  GEDATSU_DLB* dlb,
  int ndof,
  double* var_org,
  double* var_new);

/**
 * @brief 負荷分散：1次元複素数配列のアップデート（配列のメモリ再確保）
 * @param[in] dlb DLB 構造体
 * @param[in] ndof 1節点あたりの自由度
 * @param[in,out] var_org アップデート前の配列
 * @param[in,out] var_new アップデート後の配列
 * @ingroup dlb
 */
void gedatsu_dlb_update_C_1d(
  GEDATSU_DLB* dlb,
  int ndof,
  double complex* var_org,
  double complex* var_new);

/**
 * @brief var_org から var_new にコピーする際のpermutation配列の作成
 * @param[in,out] dlb DLB 構造体
 * @param[in] graph_org 元のグラフ構造体
 * @param[in] graph_new 新しいグラフ構造体
 * @ingroup dlb
 */
void gedatsu_dlb_get_perm_array(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph_org,
  GEDATSU_GRAPH* graph_new);

/* External functions from other modules */
void gedatsu_graph_repartition_with_weight(
  GEDATSU_GRAPH* graph,
  MONOLIS_COM* com,
  int n_node_wgt,
  int** node_wgt,
  int n_edge_wgt,
  int** edge_wgt);

void gedatsu_dlb_get_nodal_graph_comm_table(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph,
  MONOLIS_COM* com);

void gedatsu_dlb_get_temporary_nodal_graph(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph_org,
  GEDATSU_GRAPH* graph_tmp,
  int* recv_global_id,
  int* recv_domain_org,
  MONOLIS_COM* com);

void gedatsu_dlb_get_new_nodal_graph(
  GEDATSU_GRAPH* graph_tmp,
  GEDATSU_GRAPH* graph_new,
  MONOLIS_COM* com);

void gedatsu_dlb_get_nodal_graph_comm_table_modify(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph_new,
  int* recv_global_id,
  int* recv_domain_org,
  MONOLIS_COM* com);

void gedatsu_dlb_get_conn_graph_comm_table(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* nodal_graph,
  GEDATSU_GRAPH* conn_graph,
  MONOLIS_COM* com);

void gedatsu_dlb_get_temporary_conn_graph(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* nodal_graph_org,
  GEDATSU_GRAPH* nodal_graph_new,
  GEDATSU_GRAPH* conn_graph_org,
  GEDATSU_GRAPH* conn_graph_new,
  int* recv_global_id,
  MONOLIS_COM* com);

void gedatsu_dlb_get_conn_graph_comm_table_modify(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph_new,
  int* recv_global_id,
  MONOLIS_COM* com);

void gedatsu_dlb_get_domain_id_org(
  GEDATSU_GRAPH* graph,
  MONOLIS_COM* com,
  int** domain_id_org);

#ifdef __cplusplus
}
#endif

#endif