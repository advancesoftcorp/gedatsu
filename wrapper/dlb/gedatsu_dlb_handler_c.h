/* dlb_handler_c.h */
#ifndef DLB_HANDLER_C_H
#define DLB_HANDLER_C_H

#ifdef __cplusplus
extern "C" {
#endif

#include "gedatsu_def_graph_c.h"
#include "gedatsu_def_dlb_c.h"
#include "monolis_utils.h"


/**
 * @brief 動的負荷分散のための事前分析
 * @param[out] dlb DLB 構造体
 * @param[in,out] graph_node グラフ構造体
 * @param[in] node_wgt ノード重み
 * @param[in] edge_wgt エッジ重み
 * @param[in] com COM 構造体
 * @ingroup dlb
 */
void gedatsu_dlb_analysis_with_weight(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph_node,
  int* node_wgt,
  int* edge_wgt,
  MONOLIS_COM* com);

/**
 * @brief 負荷分散：ノードグラフ情報のマネジメント構造体の確保
 * @param[in] dlb DLB 構造体
 * @param[in] graph_node グラフ構造体
 * @param[in] com COM 構造体
 * @ingroup dlb
 */
void gedatsu_dlb_construct_nodal_graph_manager(
  GEDATSU_DLB* dlb,
  GEDATSU_GRAPH* graph_node,
  MONOLIS_COM* com);

/**
 * @brief 負荷分散：付随グラフ情報のマネジメント構造体の確保
 * @param[in] dlb_node DLB 構造体
 * @param[in] dlb_conn DLB 構造体
 * @param[in] graph_conn グラフ構造体
 * @param[in] com COM 構造体
 * @ingroup dlb
 */
void gedatsu_dlb_construct_connectivity_graph_manager(
  GEDATSU_DLB* dlb_node,
  GEDATSU_DLB* dlb_conn,
  GEDATSU_GRAPH* graph_conn,
  MONOLIS_COM* com);

/**
 * @brief 負荷分散：負荷分散前の計算点数を取得
 * @param[in] dlb DLB 構造体
 * @param[out] n_vertex 計算点数
 * @ingroup dlb
 */
void gedatsu_dlb_get_old_n_vertex(
  GEDATSU_DLB* dlb,
  int* n_vertex);

/**
 * @brief 負荷分散：更新後のグラフの全ノード数を取得
 * @param[in] dlb DLB 構造体
 * @param[out] n_vertex 更新後の計算点数
 * @ingroup dlb
 */
void gedatsu_dlb_get_new_n_vertex(
  GEDATSU_DLB* dlb,
  int* n_vertex);

/**
 * @brief 負荷分散：更新後のグラフの内部ノード数を取得
 * @param[in] dlb DLB 構造体
 * @param[out] n_internal_vertex 更新後のノード数
 * @ingroup dlb
 */
void gedatsu_dlb_get_new_n_internal_vertex(
  GEDATSU_DLB* dlb,
  int* n_internal_vertex);

/**
 * @brief 負荷分散：ノードグラフ情報の通信テーブル更新
 * @param[in] dlb DLB 構造体
 * @param[in] com COM 構造体
 * @ingroup dlb
 */
void gedatsu_dlb_update_communicator(
  GEDATSU_DLB* dlb,
  MONOLIS_COM* com);

/**
 * @brief 負荷分散：付随グラフ情報のアップデート（配列のメモリ再確保）
 * @param[in] dlb_node DLB 構造体
 * @param[in] dlb_conn DLB 構造体
 * @param[in,out] graph_conn_org 元のグラフ構造体
 * @param[in,out] graph_conn_new 新しいグラフ構造体
 * @param[in] com COM 構造体
 * @ingroup dlb
 */
void gedatsu_dlb_update_connectivity_graph(
  GEDATSU_DLB* dlb_node,
  GEDATSU_DLB* dlb_conn,
  GEDATSU_GRAPH* graph_conn_org,
  GEDATSU_GRAPH* graph_conn_new,
  MONOLIS_COM* com);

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
 * @brief 負荷分散：1次元整数配列のアップデート（配列のメモリ再確保、可変ブロックサイズ）
 * @param[in] dlb DLB 構造体
 * @param[in] n_dof_list_in 1節点あたりの自由度リスト（入力側）
 * @param[in] n_dof_list_out 1節点あたりの自由度リスト（出力側）
 * @param[in,out] var_org アップデート前の配列
 * @param[in,out] var_new アップデート後の配列
 * @ingroup dlb
 */
void gedatsu_dlb_update_V_I_1d(
  GEDATSU_DLB* dlb,
  int* n_dof_list_in,
  int* n_dof_list_out,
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
 * @brief 負荷分散：1次元実数配列のアップデート（配列のメモリ再確保、可変ブロックサイズ）
 * @param[in] dlb DLB 構造体
 * @param[in] n_dof_list_in 1節点あたりの自由度リスト（入力側）
 * @param[in] n_dof_list_out 1節点あたりの自由度リスト（出力側）
 * @param[in,out] var_org アップデート前の配列
 * @param[in,out] var_new アップデート後の配列
 * @ingroup dlb
 */
void gedatsu_dlb_update_V_R_1d(
  GEDATSU_DLB* dlb,
  int* n_dof_list_in,
  int* n_dof_list_out,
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
  double _Complex* var_org,
  double _Complex* var_new);

/**
 * @brief 負荷分散：1次元複素数配列のアップデート（配列のメモリ再確保、可変ブロックサイズ）
 * @param[in] dlb DLB 構造体
 * @param[in] n_dof_list_in 1節点あたりの自由度リスト（入力側）
 * @param[in] n_dof_list_out 1節点あたりの自由度リスト（出力側）
 * @param[in,out] var_org アップデート前の配列
 * @param[in,out] var_new アップデート後の配列
 * @ingroup dlb
 */
void gedatsu_dlb_update_V_C_1d(
  GEDATSU_DLB* dlb,
  int* n_dof_list_in,
  int* n_dof_list_out,
  double _Complex* var_org,
  double _Complex* var_new);

#ifdef __cplusplus
}
#endif

#endif