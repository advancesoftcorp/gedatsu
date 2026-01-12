#include <stdlib.h>
#include <stdio.h>
#include "wrapper_metis_c.h"
#include "monolis_utils.h"

/* METIS ラッパー関数（グラフ重みなし） */
void gedatsu_part_graph_metis(
  int n_vertex,
  int* index,
  int* item,
  int n_part,
  int* part_id)
{
  gedatsu_part_graph_metis_with_weight(n_vertex, index, item, NULL, NULL, n_part, part_id);
}

/* METIS ラッパー関数（グラフ重みあり） */
void gedatsu_part_graph_metis_with_weight(
  int n_vertex,
  int* index,
  int* item,
  int* node_wgt,
  int* edge_wgt,
  int n_part,
  int* part_id)
{
  if(n_part == 1) {
    /* 分割数が1の場合、すべて領域0に設定 */
    for(int i = 0; i < n_vertex; i++) {
      part_id[i] = 0;
    }
    return;
  }

#ifdef NO_METIS
  monolis_std_error_string("gedatsu_part_graph_metis_with_weight");
  monolis_std_error_string("METIS is NOT enabled");
  monolis_std_error_stop();
#else
  int* index_c = NULL;
  int* item_c = NULL;
  int* node_wgt_c = NULL;
  int* edge_wgt_c = NULL;
  int* part_id_c = NULL;
  int* vsize = NULL;
  int* options = NULL;
  float* tpwgts = NULL;
  float* ubvec = NULL;
  int ncon = 1;
  int objval = 0;
  int nz = index[n_vertex];

  /* 0オリジンに変換 */
  for(int i = 0; i < nz; i++) {
    item[i] = item[i] - 1;
  }

  /* メモリ割り当て */
  index_c = (int*)malloc((n_vertex + 1) * sizeof(int));
  item_c = (int*)malloc(nz * sizeof(int));
  part_id_c = (int*)malloc(n_vertex * sizeof(int));

  if(!index_c || !item_c || !part_id_c) {
    printf("Memory allocation failed in gedatsu_part_graph_metis_with_weight\n");
    exit(1);
  }

  /* データをコピー */
  for(int i = 0; i <= n_vertex; i++) {
    index_c[i] = index[i];
  }
  for(int i = 0; i < nz; i++) {
    item_c[i] = item[i];
  }
  for(int i = 0; i < n_vertex; i++) {
    part_id_c[i] = 0;
  }

  /* ノード重みの処理 */
  if(node_wgt != NULL) {
    node_wgt_c = (int*)malloc(n_vertex * sizeof(int));
    if(!node_wgt_c) {
      printf("Memory allocation failed for node_wgt_c\n");
      exit(1);
    }
    for(int i = 0; i < n_vertex; i++) {
      node_wgt_c[i] = node_wgt[i];
    }
  }

  /* エッジ重みの処理 */
  if(edge_wgt != NULL) {
    edge_wgt_c = (int*)malloc(nz * sizeof(int));
    if(!edge_wgt_c) {
      printf("Memory allocation failed for edge_wgt_c\n");
      exit(1);
    }
    for(int i = 0; i < nz; i++) {
      edge_wgt_c[i] = edge_wgt[i];
    }
  }

  /* METIS呼び出し */
  int result = METIS_PartGraphRecursive(&n_vertex, &ncon, index_c, item_c,
    node_wgt_c, vsize, edge_wgt_c, &n_part, tpwgts, ubvec, options, &objval, part_id_c);

  if(result != 1) {
    printf("METIS_PartGraphRecursive failed with return code %d\n", result);
  }

  /* 結果をコピー */
  for(int i = 0; i < n_vertex; i++) {
    part_id[i] = part_id_c[i];
  }

  /* メモリ解放 */
  free(index_c);
  free(item_c);
  free(part_id_c);
  if(node_wgt_c) free(node_wgt_c);
  if(edge_wgt_c) free(edge_wgt_c);

  /* 1オリジンに復元 */
  for(int i = 0; i < nz; i++) {
    item[i] = item[i] + 1;
  }
#endif
}

/* METIS reordering ラッパー関数 */
void gedatsu_part_graph_metis_reordering(
  int n_vertex,
  int* index,
  int* item,
  int* perm,
  int* iperm)
{
#ifdef NO_METIS
  monolis_std_error_string("gedatsu_part_graph_metis_reordering");
  monolis_std_error_string("METIS is NOT enabled");
  monolis_std_error_stop();
#else
  int* index_c = NULL;
  int* item_c = NULL;
  int* node_wgt_c = NULL;
  int* perm_c = NULL;
  int* iperm_c = NULL;
  int* options = NULL;
  int nz = index[n_vertex];

  /* 0オリジンに変換 */
  for(int i = 0; i < nz; i++) {
    item[i] = item[i] - 1;
  }

  /* メモリ割り当て */
  index_c = (int*)malloc((n_vertex + 1) * sizeof(int));
  item_c = (int*)malloc(nz * sizeof(int));
  perm_c = (int*)malloc(n_vertex * sizeof(int));
  iperm_c = (int*)malloc(n_vertex * sizeof(int));

  if(!index_c || !item_c || !perm_c || !iperm_c) {
    printf("Memory allocation failed in gedatsu_part_graph_metis_reordering\n");
    exit(1);
  }

  /* データをコピー */
  for(int i = 0; i <= n_vertex; i++) {
    index_c[i] = index[i];
  }
  for(int i = 0; i < nz; i++) {
    item_c[i] = item[i];
  }
  for(int i = 0; i < n_vertex; i++) {
    perm_c[i] = 0;
    iperm_c[i] = 0;
  }

  /* METIS呼び出し */
  int result = METIS_NodeND(&n_vertex, index_c, item_c, node_wgt_c, options, perm_c, iperm_c);

  if(result != 1) {
    printf("METIS_NodeND failed with return code %d\n", result);
  }

  /* 結果をコピー（1オリジンに変換） */
  for(int i = 0; i < n_vertex; i++) {
    perm[i] = perm_c[i] + 1;
    iperm[i] = iperm_c[i] + 1;
  }

  /* メモリ解放 */
  free(index_c);
  free(item_c);
  free(perm_c);
  free(iperm_c);

  /* 1オリジンに復元 */
  for(int i = 0; i < nz; i++) {
    item[i] = item[i] + 1;
  }
#endif
}
/* METIS オプション構造体を初期化 */
void gedatsu_metis_option_init(
  GEDATSU_METIS_OPTION* option)
{
  if (option == NULL) return;
  
  /* デフォルト値を設定 */
  option->option_type = 0;  /* Recursive bisection */
  option->debug_level = 0;  /* デバッグなし */
  option->seed = -1;        /* ランダムシード */
  option->ufactor = 1.03f;  /* 3%の不均衡許容 */
}
