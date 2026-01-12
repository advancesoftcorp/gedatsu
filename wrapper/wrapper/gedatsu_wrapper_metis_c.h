/* wrapper_metis_c.h */
#ifndef WRAPPER_METIS_C_H
#define WRAPPER_METIS_C_H

#ifdef __cplusplus
extern "C" {
#endif

#include "monolis_utils.h"

/**
 * @brief METIS ラッパー関数（グラフ重みなし）
 * @param[in] n_vertex グラフのノード数
 * @param[in] index graph の CSR 圧縮形式の index 配列
 * @param[in,out] item graph の CSR 圧縮形式の item 配列
 * @param[in] n_part 分割数
 * @param[out] part_id 領域番号（0オリジン）
 * @ingroup wrapper
 */
void gedatsu_part_graph_metis(
  int n_vertex,
  int* index,
  int* item,
  int n_part,
  int* part_id);

/**
 * @brief METIS ラッパー関数（グラフ重みあり）
 * @param[in] n_vertex グラフのノード数
 * @param[in] index graph の CSR 圧縮形式の index 配列
 * @param[in,out] item graph の CSR 圧縮形式の item 配列
 * @param[in] node_wgt ノード重み（NULL可）
 * @param[in] edge_wgt エッジ重み（NULL可）
 * @param[in] n_part 分割数
 * @param[out] part_id 領域番号（0オリジン）
 * @ingroup wrapper
 */
void gedatsu_part_graph_metis_with_weight(
  int n_vertex,
  int* index,
  int* item,
  int* node_wgt,
  int* edge_wgt,
  int n_part,
  int* part_id);

/**
 * @brief METIS reordering ラッパー関数
 * @param[in] n_vertex グラフのノード数
 * @param[in] index graph の CSR 圧縮形式の index 配列
 * @param[in,out] item graph の CSR 圧縮形式の item 配列
 * @param[out] perm 順列配列
 * @param[out] iperm 逆順列配列
 * @ingroup wrapper
 */
void gedatsu_part_graph_metis_reordering(
  int n_vertex,
  int* index,
  int* item,
  int* perm,
  int* iperm);

#ifdef __cplusplus
}
#endif

#endif