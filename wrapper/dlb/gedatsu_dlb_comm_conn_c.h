/* dlb_comm_conn_c.h */
#ifndef DLB_COMM_CONN_C_H
#define DLB_COMM_CONN_C_H

#ifdef __cplusplus
extern "C" {
#endif

#include "gedatsu_def_graph_c.h"
#include "gedatsu_def_dlb_c.h"
#include "monolis_utils.h"

/**
 * @brief 動的負荷分散のための通信テーブル作成（付随グラフ）
 * @param[in] dlb_node ノードDLB 構造体
 * @param[out] dlb_conn 付随グラフDLB 構造体
 * @param[in] graph グラフ構造体
 * @param[in] com COM 構造体
 * @ingroup dlb
 */
void gedatsu_dlb_get_conn_graph_comm_table(
  GEDATSU_DLB* dlb_node,
  GEDATSU_DLB* dlb_conn,
  GEDATSU_GRAPH* graph,
  MONOLIS_COM* com);

/**
 * @brief データ送信で自領域からなくなった成分を詰めるための並べ替え配列の作成
 * @param[inout] dlb_conn 付随グラフDLB 構造体
 * @param[in] graph グラフ構造体
 * @param[in] is_stay_conn 残留フラグ配列
 * @ingroup dlb
 */
void gedatsu_dlb_create_perm_array_conn(
  GEDATSU_DLB* dlb_conn,
  GEDATSU_GRAPH* graph,
  bool* is_stay_conn);

/**
 * @brief 負荷分散：付随グラフ情報のアップデート（配列のメモリ再確保）
 * @param[in] dlb_node ノードDLB 構造体
 * @param[in] dlb_conn 付随グラフDLB 構造体
 * @param[in] graph_org 元のグラフ構造体
 * @param[out] graph_new 新しいグラフ構造体
 * @param[in] com COM 構造体
 * @ingroup dlb
 */
void gedatsu_dlb_update_conn_graph_main(
  GEDATSU_DLB* dlb_node,
  GEDATSU_DLB* dlb_conn,
  GEDATSU_GRAPH* graph_org,
  GEDATSU_GRAPH* graph_new,
  MONOLIS_COM* com);

/**
 * @brief 付随グラフのitem配列をグローバルIDからローカルIDに変換
 * @param[in] dlb_node ノードDLB 構造体
 * @param[inout] graph グラフ構造体
 * @ingroup dlb
 */
void gedatsu_dlb_convert_conn_gid_to_lid(
  GEDATSU_DLB* dlb_node,
  GEDATSU_GRAPH* graph);

/**
 * @brief 送信する付随グラフ要素の判定
 * @param[in] graph グラフ構造体
 * @param[out] n_send_conn 送信する要素数
 * @param[out] is_send_conn 送信する要素フラグ
 * @param[in] domain_id_org 元の領域番号
 * @param[in] domain_id_new 新しい領域番号
 * @param[in] my_rank 自プロセスランク
 * @param[in] did 送信先領域番号
 * @ingroup dlb
 */
void gedatsu_dlb_get_move_connectivity(
  GEDATSU_GRAPH* graph,
  int* n_send_conn,
  int* is_send_conn,
  int* domain_id_org,
  int* domain_id_new,
  int my_rank,
  int did);

#ifdef __cplusplus
}
#endif

#endif
