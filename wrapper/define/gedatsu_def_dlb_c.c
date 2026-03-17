#include <stdlib.h>
#include "gedatsu_def_dlb_c.h"
#include "gedatsu_def_graph_c.h"
#include "monolis_utils.h"

/* DLB 構造体の初期化関数 */
void gedatsu_dlb_initialize(
  GEDATSU_DLB* dlb)
{
  /* COM 構造体の初期化 */
  monolis_com_finalize(&dlb->COM_internal);
  monolis_com_finalize(&dlb->COM_overlap);
  
  /* graph 構造体の初期化 */
  gedatsu_graph_initialize(&dlb->old);
  gedatsu_graph_initialize(&dlb->new_graph);
  
  /* perm 配列の初期化 */
  monolis_dealloc_I_1d(&dlb->perm);
  
  /* gid 配列の初期化 */
  monolis_dealloc_I_1d(&dlb->gid);
}

/* DLB 構造体の終了関数 */
void gedatsu_dlb_finalize(
  GEDATSU_DLB* dlb)
{
  /* COM 構造体の終了処理 */
  monolis_com_finalize(&dlb->COM_internal);
  monolis_com_finalize(&dlb->COM_overlap);
  
  /* graph 構造体の終了処理 */
  gedatsu_graph_finalize(&dlb->old);
  gedatsu_graph_finalize(&dlb->new_graph);
  
  /* perm 配列の解放 */
  monolis_dealloc_I_1d(&dlb->perm);
  
  /* gid 配列の解放 */
  monolis_dealloc_I_1d(&dlb->gid);
}