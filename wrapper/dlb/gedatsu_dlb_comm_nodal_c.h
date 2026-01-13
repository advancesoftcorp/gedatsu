/* dlb_comm_nodal_c.h */
#ifndef DLB_COMM_NODAL_C_H
#define DLB_COMM_NODAL_C_H

#ifdef __cplusplus
extern "C" {
#endif

#include "gedatsu_def_graph_c.h"
#include "gedatsu_def_dlb_c.h"
#include "monolis_utils.h"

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

/**
 * @brief 内部計算点のうち、送信する計算点数の取得
 * @param[in] graph グラフ構造体
 * @param[out] n_move_vertex 送信する計算点数
 * @param[out] is_move 計算点のフラグ
 * @param[in] domain_id_org 元の領域番号
 * @param[in] my_rank 領域番号
 * @param[in] did 送信先領域番号
 * @ingroup dlb
 */
void gedatsu_dlb_get_move_internal_vertex(
  GEDATSU_GRAPH* graph,
  int* n_move_vertex,
  int* is_move,
  int* domain_id_org,
  int my_rank,
  int did);

/**
 * @brief 外部計算点のうち、送信する計算点数の取得
 * @param[in] graph グラフ構造体
 * @param[out] n_move_vertex 送信する計算点数
 * @param[out] is_move 計算点のフラグ
 * @param[in] domain_id_org 元の領域番号
 * @param[in] my_rank 領域番号
 * @param[in] did 送信先領域番号
 * @ingroup dlb
 */
void gedatsu_dlb_get_move_overlap_vertex(
  GEDATSU_GRAPH* graph,
  int* n_move_vertex,
  int* is_move,
  int* domain_id_org,
  int my_rank,
  int did);

/**
 * @brief 外部計算点のうち、維持する計算点数の取得
 * @param[in] graph グラフ構造体
 * @param[out] n_stay_vertex 送信する計算点数
 * @param[out] is_stay 計算点のフラグ
 * @param[in] my_rank 領域番号
 * @ingroup dlb
 */
void gedatsu_dlb_get_stay_overlap_vertex(
  GEDATSU_GRAPH* graph,
  int* n_stay_vertex,
  int** is_stay,
  int my_rank);

/**
 * @brief 通信テーブルのメモリ割り当て
 * @param[in] n_neib 近傍プロセス数
 * @param[in] n_item アイテム総数
 * @param[out] neib_pe 近傍プロセスID配列
 * @param[out] index インデックス配列
 * @param[out] item アイテム配列
 * @ingroup dlb
 */
void gedatsu_dlb_alloc_comm_table(
  int n_neib,
  int n_item,
  int** neib_pe,
  int** index,
  int** item);

#ifdef __cplusplus
}
#endif

#endif