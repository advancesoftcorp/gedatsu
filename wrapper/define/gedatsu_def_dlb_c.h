/* gedatsu_def_dlb_c.h */
#ifndef GEDATSU_DEF_DLB_C_H
#define GEDATSU_DEF_DLB_C_H

#ifdef __cplusplus
extern "C" {
#endif

#include "monolis_utils.h"

/** DLB 構造体 */
typedef struct {
  /** DLB 用通信テーブル構造体（ノード） */
  MONOLIS_COM COM_node;
  /** DLB 用通信テーブル構造体（エッジ） */
  MONOLIS_COM COM_edge;
  /** 更新前の計算点数 */
  int n_vertex_old;
  /** 更新後の計算点数 */
  int n_vertex_new;
  /** 更新前の計算点の領域番号 */
  int* domain_id_old;
  /** 更新後の計算点の領域番号 */
  int* domain_id_new;
  /** 更新前後の計算点の対応関係 */
  int* perm;
} GEDATSU_DLB;

/** DLB データベース構造体 */
typedef struct {
  /** 送信計算点数 */
  int n_send_node;
  /** 送信エッジ数 */
  int n_send_edge;
  /** 送信する計算点フラグ */
  int* is_send_node;
  /** 送信するエッジフラグ */
  int* is_send_edge;
} GEDATSU_UPDATE_DB;

/**
 * @brief DLB 構造体の初期化関数
 * @param[out] dlb DLB 構造体
 * @ingroup dlb
 */
void gedatsu_dlb_initialize(
  GEDATSU_DLB* dlb);

/**
 * @brief DLB 構造体の終了関数
 * @param[out] dlb DLB 構造体
 * @ingroup dlb
 */
void gedatsu_dlb_finalize(
  GEDATSU_DLB* dlb);

#ifdef __cplusplus
}
#endif

#endif