/* gedatsu_graph_repart_c.h */
#ifndef GEDATSU_GRAPH_REPART_C_H
#define GEDATSU_GRAPH_REPART_C_H

#ifdef __cplusplus
extern "C" {
#endif

#include "gedatsu_def_graph_c.h"
#include "gedatsu_def_dlb_c.h"

/**
 * @brief グラフを再分割して再分割後に属する領域番号を取得（節点重みなし）
 * @param[in,out] graph graph 構造体
 * @param[in] com COM 構造体
 * @ingroup dlb
 */
void gedatsu_graph_repartition(
  GEDATSU_GRAPH* graph,
  MONOLIS_COM* com);

/**
 * @brief グラフを再分割して再分割後に属する領域番号を取得（節点重みあり）
 * @param[in,out] graph graph 構造体
 * @param[in] com COM 構造体
 * @param[in] n_node_wgt ノード重みの次元数
 * @param[in] node_wgt ノード重み
 * @param[in] n_edge_wgt エッジ重みの次元数
 * @param[in] edge_wgt エッジ重み
 * @ingroup dlb
 */
void gedatsu_graph_repartition_with_weight(
  GEDATSU_GRAPH* graph,
  MONOLIS_COM* com,
  int n_node_wgt,
  int** node_wgt,
  int n_edge_wgt,
  int** edge_wgt);

#ifdef __cplusplus
}
#endif

#endif