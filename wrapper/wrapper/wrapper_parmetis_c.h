/* wrapper_parmetis_c.h */
#ifndef WRAPPER_PARMETIS_C_H
#define WRAPPER_PARMETIS_C_H

#ifdef __cplusplus
extern "C" {
#endif

#include "monolis_utils.h"

/* ParMETIS option structure for testing */
typedef struct {
  int option_type;      /* 再分割方法 */
  int debug_level;      /* デバッグレベル */
  int seed;            /* 乱数シード */
  float ufactor;       /* 不均衡許容度 */
  float itr_ratio;     /* 反復比率 */
} GEDATSU_PARMETIS_OPTION;

/* ParMETIS external function prototype */
int ParMETIS_V3_AdaptiveRepart(
  int* vtxdist,
  int* xadj,
  int* adjncy,
  int* vwgt,
  int* vsize,
  int* adjwgt,
  int* wgtflag,
  int* numflag,
  int* ncon,
  int* nparts,
  float* tpwgts,
  float* ubvec,
  float* itr,
  int* options,
  int* edgecut,
  int* part,
  int* comm);

/**
 * @brief ParMETIS ラッパー関数（グラフ重みなし）
 * @param[in] n_vertex グラフのノード数
 * @param[in] vertex_id グラフのノードID
 * @param[in] vtxdist 領域ごとのノード数を示す配列
 * @param[in] index graph の CSR 圧縮形式の index 配列
 * @param[in,out] item graph の CSR 圧縮形式の item 配列
 * @param[in] n_part 分割数
 * @param[out] part_id 領域番号（0オリジン）
 * @param[in] comm MPI コミュニケータ
 * @ingroup wrapper
 */
void gedatsu_repart_graph_parmetis(
  int n_vertex,
  int* vertex_id,
  int* vtxdist,
  int* index,
  int* item,
  int n_part,
  int* part_id,
  int comm);

/**
 * @brief ParMETIS ラッパー関数（グラフ重みあり）
 * @param[in] n_vertex グラフのノード数
 * @param[in] vertex_id グラフのノードID
 * @param[in] vtxdist 領域ごとのノード数を示す配列
 * @param[in] index graph の CSR 圧縮形式の index 配列
 * @param[in,out] item graph の CSR 圧縮形式の item 配列
 * @param[in] node_wgt ノード重み（NULL可）
 * @param[in] edge_wgt エッジ重み（NULL可）
 * @param[in] n_part 分割数
 * @param[out] part_id 領域番号（0オリジン）
 * @param[in] comm MPI コミュニケータ
 * @ingroup wrapper
 */
void gedatsu_repart_graph_parmetis_with_weight(
  int n_vertex,
  int* vertex_id,
  int* vtxdist,
  int* index,
  int* item,
  int** node_wgt,
  int** edge_wgt,
  int n_part,
  int* part_id,
  int comm);

/**
 * @brief ParMETIS オプション構造体を初期化
 * @param[out] option ParMETISオプション構造体
 * @ingroup wrapper
 */
void gedatsu_parmetis_option_init(
  GEDATSU_PARMETIS_OPTION* option);

#ifdef __cplusplus
}
#endif

#endif