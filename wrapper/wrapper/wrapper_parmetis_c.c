#include <stdlib.h>
#include <stdio.h>
#include "wrapper_parmetis_c.h"
#include "monolis_utils.h"

/* ParMETIS ラッパー関数（グラフ重みなし） */
void gedatsu_repart_graph_parmetis(
  int n_vertex,
  int* vertex_id,
  int* vtxdist,
  int* index,
  int* item,
  int n_part,
  int* part_id,
  int comm)
{
  gedatsu_repart_graph_parmetis_with_weight(n_vertex, vertex_id, vtxdist, 
    index, item, NULL, NULL, n_part, part_id, comm);
}

/* ParMETIS ラッパー関数（グラフ重みあり） */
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
  int comm)
{
  if(n_part <= 1) {
    /* 分割数が1以下の場合、すべて領域0に設定 */
    for(int i = 0; i < n_vertex; i++) {
      part_id[i] = 0;
    }
    return;
  }

#ifdef NO_PARMETIS
  monolis_std_error_string("gedatsu_repart_graph_parmetis_with_weight: ParMETIS is NOT enabled");
  exit(1);
#else
  int* vtxdist_c = NULL;
  int* index_c = NULL;
  int* item_c = NULL;
  int* node_wgt_c = NULL;
  int* edge_wgt_c = NULL;
  int* part_id_c = NULL;
  int* vsize = NULL;
  int* edgecut = NULL;
  int* options = NULL;
  float* tpwgts = NULL;
  float* ubvec = NULL;
  float* itr = NULL;
  
  int ncon = 1;
  int nz = index[n_vertex];
  int nflag = 0;
  int wflag = 0;

  /* 0オリジンに変換 */
  for(int i = 0; i < nz; i++) {
    item[i] = item[i] - 1;
  }

  /* メモリ割り当て */
  vtxdist_c = (int*)malloc((n_part + 1) * sizeof(int));
  index_c = (int*)malloc((n_vertex + 1) * sizeof(int));
  item_c = (int*)malloc(nz * sizeof(int));
  part_id_c = (int*)malloc(n_vertex * sizeof(int));
  vsize = (int*)malloc(n_vertex * sizeof(int));
  tpwgts = (float*)malloc(ncon * n_part * sizeof(float));
  ubvec = (float*)malloc(ncon * sizeof(float));
  options = (int*)malloc(3 * sizeof(int));
  edgecut = (int*)malloc(1 * sizeof(int));
  itr = (float*)malloc(1 * sizeof(float));

  if(!vtxdist_c || !index_c || !item_c || !part_id_c || !vsize || 
     !tpwgts || !ubvec || !options || !edgecut || !itr) {
    printf("Memory allocation failed in gedatsu_repart_graph_parmetis_with_weight\n");
    exit(1);
  }

  /* データをコピー */
  for(int i = 0; i <= n_part; i++) {
    vtxdist_c[i] = vtxdist[i];
  }
  
  for(int i = 0; i <= n_vertex; i++) {
    index_c[i] = index[i];
  }
  
  for(int i = 0; i < nz; i++) {
    item_c[i] = vertex_id[item[i]] - 1; /* vertex_id経由で変換 */
  }
  
  for(int i = 0; i < n_vertex; i++) {
    part_id_c[i] = 0;
    vsize[i] = 0;
  }

  /* 重みフラグの設定 */
  wflag = 0; /* No weight */

  /* ノード重みの処理 */
  if(node_wgt != NULL) {
    wflag = 2; /* Only node weight */
    node_wgt_c = (int*)malloc(n_vertex * sizeof(int));
    if(!node_wgt_c) {
      printf("Memory allocation failed for node_wgt_c\n");
      exit(1);
    }
    for(int i = 0; i < n_vertex; i++) {
      node_wgt_c[i] = node_wgt[0][i]; /* 第1次元の重みを使用 */
    }
  }

  /* エッジ重みの処理 */
  if(edge_wgt != NULL) {
    if(wflag == 2) {
      wflag = 3; /* Both weight */
    } else {
      wflag = 1; /* Only edge weight */
    }
    edge_wgt_c = (int*)malloc(nz * sizeof(int));
    if(!edge_wgt_c) {
      printf("Memory allocation failed for edge_wgt_c\n");
      exit(1);
    }
    for(int i = 0; i < nz; i++) {
      edge_wgt_c[i] = edge_wgt[0][i]; /* 第1次元の重みを使用 */
    }
  }

  /* パラメータ設定 */
  for(int i = 0; i < n_part; i++) {
    tpwgts[i] = 1.0f / (float)n_part;
  }
  
  for(int i = 0; i < ncon; i++) {
    ubvec[i] = 1.05f;
  }
  
  for(int i = 0; i < 3; i++) {
    options[i] = 0;
  }
  
  edgecut[0] = 0;
  itr[0] = 0.1f;

  /* ParMETIS呼び出し */
  int result = ParMETIS_V3_AdaptiveRepart(vtxdist_c, index_c, item_c,
    node_wgt_c, vsize, edge_wgt_c, &wflag, &nflag, &ncon,
    &n_part, tpwgts, ubvec, itr, options, edgecut, part_id_c, &comm);

  if(result != 1) {
    printf("ParMETIS_V3_AdaptiveRepart failed with return code %d\n", result);
  }

  /* 結果をコピー */
  for(int i = 0; i < n_vertex; i++) {
    part_id[i] = part_id_c[i];
  }

  /* メモリ解放 */
  free(vtxdist_c);
  free(index_c);
  free(item_c);
  free(part_id_c);
  if(node_wgt_c) free(node_wgt_c);
  if(edge_wgt_c) free(edge_wgt_c);
  free(vsize);
  free(tpwgts);
  free(ubvec);
  free(options);
  free(edgecut);
  free(itr);

  /* 1オリジンに復元 */
  for(int i = 0; i < nz; i++) {
    item[i] = item[i] + 1;
  }
#endif
}
/* ParMETIS オプション構造体を初期化 */
void gedatsu_parmetis_option_init(
  GEDATSU_PARMETIS_OPTION* option)
{
  if (option == NULL) return;
  
  /* デフォルト値を設定 */
  option->option_type = 1;    /* Adaptive repartition */
  option->debug_level = 0;    /* デバッグなし */
  option->seed = -1;          /* ランダムシード */
  option->ufactor = 1.05f;    /* 5%の不均衡許容 */
  option->itr_ratio = 100.0f; /* 反復比率 */
}
