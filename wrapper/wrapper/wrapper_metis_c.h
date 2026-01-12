/* wrapper_metis_c.h */
#ifndef WRAPPER_METIS_C_H
#define WRAPPER_METIS_C_H

#ifdef __cplusplus
extern "C" {
#endif

#include "monolis_utils.h"

/* METIS option structure for testing */
typedef struct {
  int option_type;    /* パーティショニング方法 */
  int debug_level;    /* デバッグレベル */
  int seed;          /* 乱数シード */
  float ufactor;     /* 不均衡許容度 */
} GEDATSU_METIS_OPTION;

/* METIS external function prototypes */
int METIS_PartGraphRecursive(
  int* nvtxs,
  int* ncon,
  int* xadj,
  int* adjncy,
  int* vwgt,
  int* vsize,
  int* adjwgt,
  int* nparts,
  float* tpwgts,
  float* ubvec,
  int* options,
  int* objval,
  int* part);

int METIS_NodeND(
  int* nvtxs,
  int* xadj,
  int* adjncy,
  int* vwgt,
  int* options,
  int* perm,
  int* iperm);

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

/**
 * @brief METIS オプション構造体を初期化
 * @param[out] option METISオプション構造体
 * @ingroup wrapper
 */
void gedatsu_metis_option_init(
  GEDATSU_METIS_OPTION* option);

#ifdef __cplusplus
}
#endif

#endif