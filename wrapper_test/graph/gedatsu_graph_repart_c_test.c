#include <stdio.h>
#include <stdlib.h>
#include "gedatsu_graph_repart_c_test.h"
#include "gedatsu_graph_repart_c.h"
#include "gedatsu_def_dlb_c.h"
#include "monolis_utils.h"

void test_gedatsu_dlb_init() {
  printf("Testing gedatsu_dlb_init...\n");
  
  GEDATSU_DLB dlb;
  MONOLIS_COM com;
  
  /* 初期化テスト */
  gedatsu_dlb_init(&dlb, &com);
  
  /* 基本的な初期値チェック */
  if (dlb.domain_id_new != NULL) {
    printf("  ERROR: domain_id_new should be NULL after init\n");
    return;
  }
  
  printf("  gedatsu_dlb_init: PASSED\n");
}

void test_gedatsu_dlb_finalize() {
  printf("Testing gedatsu_dlb_finalize...\n");
  
  GEDATSU_DLB dlb;
  MONOLIS_COM com;
  
  /* 初期化してからファイナライズ */
  gedatsu_dlb_init(&dlb, &com);
  gedatsu_dlb_finalize(&dlb);
  
  printf("  gedatsu_dlb_finalize: PASSED\n");
}

void test_gedatsu_dlb_set_new_domain_id() {
  printf("Testing gedatsu_dlb_set_new_domain_id...\n");
  
  GEDATSU_DLB dlb;
  MONOLIS_COM com;
  int n_vertex = 10;
  int* new_domain_id;
  int i;
  
  /* テスト用の新しいドメインID配列を作成 */
  new_domain_id = (int*)malloc(sizeof(int) * n_vertex);
  for (i = 0; i < n_vertex; i++) {
    new_domain_id[i] = i % 2; /* 交互に0と1を設定 */
  }
  
  gedatsu_dlb_init(&dlb, &com);
  gedatsu_dlb_set_new_domain_id(&dlb, n_vertex, new_domain_id);
  
  /* 設定値の確認 */
  if (dlb.domain_id_new == NULL) {
    printf("  ERROR: domain_id_new is NULL\n");
    free(new_domain_id);
    return;
  }
  
  for (i = 0; i < n_vertex; i++) {
    if (dlb.domain_id_new[i] != new_domain_id[i]) {
      printf("  ERROR: domain_id_new[%d] = %d, expected %d\n", 
             i, dlb.domain_id_new[i], new_domain_id[i]);
      free(new_domain_id);
      return;
    }
  }
  
  gedatsu_dlb_finalize(&dlb);
  free(new_domain_id);
  
  printf("  gedatsu_dlb_set_new_domain_id: PASSED\n");
}

void run_all_gedatsu_graph_repart_c_tests() {
  printf("=== Running GEDATSU Graph Repartition C Tests ===\n");
  
  test_gedatsu_dlb_init();
  test_gedatsu_dlb_finalize();
  test_gedatsu_dlb_set_new_domain_id();
  
  printf("=== GEDATSU Graph Repartition C Tests Completed ===\n\n");
}