#include <stdlib.h>
#include "gedatsu_def_dlb_c.h"
#include "monolis_utils.h"

/* DLB 構造体の初期化関数 */
void gedatsu_dlb_initialize(
  GEDATSU_DLB* dlb)
{
  /* COM 構造体の初期化 */
  monolis_com_finalize(&dlb->COM_node);
  monolis_com_finalize(&dlb->COM_edge);
  
  /* 計算点数の初期化 */
  dlb->n_vertex_old = 0;
  dlb->n_vertex_new = 0;
  
  /* ポインタの初期化 */
  dlb->domain_id_old = NULL;
  dlb->domain_id_new = NULL;
  dlb->perm = NULL;
}

/* DLB 構造体の終了関数 */
void gedatsu_dlb_finalize(
  GEDATSU_DLB* dlb)
{
  /* COM 構造体の終了処理 */
  monolis_com_finalize(&dlb->COM_node);
  monolis_com_finalize(&dlb->COM_edge);
  
  /* 計算点数のリセット */
  dlb->n_vertex_old = 0;
  dlb->n_vertex_new = 0;
  
  /* メモリの解放 */
  monolis_dealloc_I_1d(&dlb->domain_id_old);
  monolis_dealloc_I_1d(&dlb->domain_id_new);
  monolis_dealloc_I_1d(&dlb->perm);
}