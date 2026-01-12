/* gedatsu_graph_repart_c.h */
#ifndef GEDATSU_GRAPH_REPART_C_H
#define GEDATSU_GRAPH_REPART_C_H

#ifdef __cplusplus
extern "C" {
#endif

#include "gedatsu_def_graph_c.h"
#include "gedatsu_def_dlb_c.h"
#include "monolis_utils.h"

/* Monolis utility function prototypes */
int monolis_mpi_get_local_comm_size(int comm);
void monolis_com_n_vertex_list(int n_internal_vertex, int comm, int* vtxdist);
void monolis_generate_global_vertex_id(int n_internal_vertex, int n_vertex, int* vertex_id, MONOLIS_COM* com);

/* ParMETIS wrapper function prototypes */
void gedatsu_repart_graph_parmetis(
  int n_vertex,
  int* vertex_id,
  int* vtxdist,
  int* index,
  int* item,
  int n_part,
  int* part_id,
  int comm);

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

/**
 * @brief DLB構造体を初期化
 * @param[in,out] dlb DLB構造体
 * @param[in] com COM構造体
 */
void gedatsu_dlb_init(
  GEDATSU_DLB* dlb,
  MONOLIS_COM* com);

/**
 * @brief DLB構造体を解放
 * @param[in,out] dlb DLB構造体
 */
void gedatsu_dlb_finalize(
  GEDATSU_DLB* dlb);

/**
 * @brief 新しいドメインIDを設定
 * @param[in,out] dlb DLB構造体
 * @param[in] n_vertex 頂点数
 * @param[in] new_domain_id 新しいドメインID配列
 */
void gedatsu_dlb_set_new_domain_id(
  GEDATSU_DLB* dlb,
  int n_vertex,
  int* new_domain_id);

#ifdef __cplusplus
}
#endif

#endif