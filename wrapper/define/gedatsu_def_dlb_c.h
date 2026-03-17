/* gedatsu_def_dlb_c.h */
#ifndef GEDATSU_DEF_DLB_C_H
#define GEDATSU_DEF_DLB_C_H

#ifdef __cplusplus
extern "C" {
#endif

#include "monolis_utils.h"
#include "gedatsu_def_graph_c.h"

/** DLB 構造体 */
typedef struct {
  /** DLB 用通信テーブル構造体 */
  MONOLIS_COM COM_internal;
  /** DLB 用通信テーブル構造体 */
  MONOLIS_COM COM_overlap;
  /** 更新前の情報（ただし、domain_id だけは更新後の情報） */
  GEDATSU_GRAPH old;
  /** 更新後の情報（節点数も更新されている） */
  GEDATSU_GRAPH new_graph;
  /** 更新前後の計算点の対応関係 */
  int* perm;
  /** グローバル計算点 id（conn が使用） */
  int* gid;
} GEDATSU_DLB;

/** DLB データベース構造体 */
typedef struct {
  /** 送信計算点数 */
  int n_send_node;
  /** 送信する計算点フラグ */
  int* is_send_node;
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