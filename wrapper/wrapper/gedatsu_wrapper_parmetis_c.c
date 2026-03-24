#include <stdlib.h>
#include <stdio.h>
#include <mpi.h>
#include "gedatsu_wrapper_parmetis_c.h"
#include "monolis_utils.h"

#ifndef NO_PARMETIS
#include "parmetis.h"
#endif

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
  int* node_wgt,
  int* edge_wgt,
  int n_part,
  int* part_id,
  int comm)
{
  if(n_part > 1) {
#ifdef NO_PARMETIS
    printf("gedatsu_repart_graph_parmetis_with_weight: ParMETIS is NOT enabled\n");
    exit(1);
#else
    int ncon = 1;
    int nz = index[n_vertex];
    int nflag = 0;
    int wflag = 0;
    int* item_g = NULL;
    int* vsize = NULL;
    int* edgecut = NULL;
    int* options = NULL;
    float* tpwgts = NULL;
    float* ubvec = NULL;
    float itr_val = 0.1f;

    /* メモリ割り当て */
    vsize = (int*)calloc(n_vertex, sizeof(int));
    tpwgts = (float*)malloc(ncon * n_part * sizeof(float));
    ubvec = (float*)malloc(ncon * sizeof(float));
    options = (int*)calloc(3, sizeof(int));
    edgecut = (int*)calloc(1, sizeof(int));

    if(!vsize || !tpwgts || !ubvec || !options || !edgecut) {
      printf("Memory allocation failed in gedatsu_repart_graph_parmetis_with_weight\n");
      exit(1);
    }

    /* item配列をvertex_id経由で変換 */
    item_g = monolis_alloc_I_1d(item_g, nz);
    for(int i = 0; i < nz; i++) {
      item_g[i] = vertex_id[item[i]];
    }

    /* 重みフラグの設定 */
    wflag = 0; /* No weight */

    /* ノード重みの処理 */
    int* node_wgt_ptr = NULL;
    if(node_wgt != NULL) {
      wflag = 2; /* Only node weight */
      node_wgt_ptr = &node_wgt[0]; /* 第1次元の重みを使用 */
    }

    /* エッジ重みの処理 */
    int* edge_wgt_ptr = NULL;
    if(edge_wgt != NULL) {
      if(wflag == 2) {
        wflag = 3; /* Both weight */
      } else {
        wflag = 1; /* Only edge weight */
      }
      edge_wgt_ptr = &edge_wgt[0]; /* 第1次元の重みを使用 */
    }

    /* パラメータ設定 */
    for(int i = 0; i < n_part; i++) {
      tpwgts[i] = 1.0f / (float)n_part;
    }
    
    for(int i = 0; i < ncon; i++) {
      ubvec[i] = 1.05f;
    }

    /* ParMETIS呼び出し */
    MPI_Comm c_comm = MPI_Comm_f2c(comm);
    int result = ParMETIS_V3_AdaptiveRepart(vtxdist, index, item_g,
      node_wgt_ptr, vsize, edge_wgt_ptr, &wflag, &nflag, &ncon,
      &n_part, tpwgts, ubvec, &itr_val, options, edgecut, part_id, &c_comm);

    if(result != 1) {
      printf("ParMETIS_V3_AdaptiveRepart failed with return code %d\n", result);
    }

    /* メモリ解放 */
    monolis_dealloc_I_1d(&item_g);
    free(vsize);
    free(tpwgts);
    free(ubvec);
    free(options);
    free(edgecut);
#endif
  }
}
