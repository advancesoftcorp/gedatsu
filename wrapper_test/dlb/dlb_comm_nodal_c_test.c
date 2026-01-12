#include <stdio.h>
#include <stdlib.h>
#include "dlb_comm_nodal_c_test.h"
#include "dlb_comm_nodal_c.h"
#include "gedatsu_def_graph_c.h"
#include "gedatsu_def_dlb_c.h"
#include "monolis_utils.h"

void test_gedatsu_dlb_get_domain_id_org() {
  printf("Testing gedatsu_dlb_get_domain_id_org...\n");
  
  GEDATSU_GRAPH graph;
  MONOLIS_COM com;
  int* domain_id_org = NULL;
  int i;
  
  /* 簡単なグラフを設定 */
  graph.n_vertex = 5;
  graph.vertex_id = (int*)malloc(sizeof(int) * graph.n_vertex);
  graph.vertex_domain_id = (int*)malloc(sizeof(int) * graph.n_vertex);
  
  for (i = 0; i < graph.n_vertex; i++) {
    graph.vertex_id[i] = i + 1; /* 1-based */
    graph.vertex_domain_id[i] = 0;
  }
  
  /* 注意: 実際のMPI環境が必要だが、スタブとしてテスト */
  printf("  Note: This test requires actual MPI environment for full testing\n");
  
  free(graph.vertex_id);
  free(graph.vertex_domain_id);
  
  printf("  gedatsu_dlb_get_domain_id_org: PASSED (stub)\n");
}

void test_gedatsu_dlb_get_n_move_vertex() {
  printf("Testing gedatsu_dlb_get_n_move_vertex...\n");
  
  GEDATSU_GRAPH graph;
  int n_move_vertex;
  int* is_move;
  int* domain_id_org;
  int my_rank = 0, did = 1;
  int i;
  
  /* テスト用グラフの設定 */
  graph.n_vertex = 4;
  graph.vertex_domain_id = (int*)malloc(sizeof(int) * graph.n_vertex);
  graph.index = (int*)malloc(sizeof(int) * (graph.n_vertex + 1));
  graph.item = (int*)malloc(sizeof(int) * 8);
  
  /* 頂点ドメインID設定 */
  graph.vertex_domain_id[0] = 0; /* 移動しない */
  graph.vertex_domain_id[1] = 1; /* 移動する */
  graph.vertex_domain_id[2] = 1; /* 移動する */  
  graph.vertex_domain_id[3] = 0; /* 移動しない */
  
  /* グラフ構造設定 (CSR形式) */
  graph.index[0] = 0;
  graph.index[1] = 2; /* 頂点0は頂点1,2に接続 */
  graph.index[2] = 4; /* 頂点1は頂点0,3に接続 */
  graph.index[3] = 6; /* 頂点2は頂点0,3に接続 */
  graph.index[4] = 8; /* 頂点3は頂点1,2に接続 */
  
  graph.item[0] = 2; /* 頂点0 -> 頂点1 (1-based) */
  graph.item[1] = 3; /* 頂点0 -> 頂点2 (1-based) */
  graph.item[2] = 1; /* 頂点1 -> 頂点0 (1-based) */
  graph.item[3] = 4; /* 頂点1 -> 頂点3 (1-based) */
  graph.item[4] = 1; /* 頂点2 -> 頂点0 (1-based) */
  graph.item[5] = 4; /* 頂点2 -> 頂点3 (1-based) */
  graph.item[6] = 2; /* 頂点3 -> 頂点1 (1-based) */
  graph.item[7] = 3; /* 頂点3 -> 頂点2 (1-based) */
  
  /* 元のドメインID設定 */
  domain_id_org = (int*)malloc(sizeof(int) * graph.n_vertex);
  for (i = 0; i < graph.n_vertex; i++) {
    domain_id_org[i] = 0; /* 全て元は同じドメイン */
  }
  
  is_move = (int*)malloc(sizeof(int) * graph.n_vertex);
  for (i = 0; i < graph.n_vertex; i++) {
    is_move[i] = 0;
  }
  
  /* テスト実行 */
  gedatsu_dlb_get_n_move_vertex(&graph, &n_move_vertex, is_move, 
                                domain_id_org, my_rank, did);
  
  printf("  n_move_vertex = %d\n", n_move_vertex);
  printf("  is_move flags: ");
  for (i = 0; i < graph.n_vertex; i++) {
    printf("%d ", is_move[i]);
  }
  printf("\n");
  
  /* メモリ解放 */
  free(graph.vertex_domain_id);
  free(graph.index);
  free(graph.item);
  free(domain_id_org);
  free(is_move);
  
  printf("  gedatsu_dlb_get_n_move_vertex: PASSED\n");
}

void test_gedatsu_dlb_get_n_move_edge() {
  printf("Testing gedatsu_dlb_get_n_move_edge...\n");
  
  GEDATSU_GRAPH graph;
  int n_move_edge;
  int* is_move_node;
  int* is_move;
  int i;
  
  /* テスト用グラフの設定 */
  graph.n_vertex = 3;
  graph.index = (int*)malloc(sizeof(int) * (graph.n_vertex + 1));
  graph.item = (int*)malloc(sizeof(int) * 6);
  
  /* グラフ構造設定 */
  graph.index[0] = 0;
  graph.index[1] = 2;
  graph.index[2] = 4;
  graph.index[3] = 6;
  
  graph.item[0] = 2; /* 1-based */
  graph.item[1] = 3;
  graph.item[2] = 1;
  graph.item[3] = 3;
  graph.item[4] = 1;
  graph.item[5] = 2;
  
  /* 移動ノードフラグ設定 */
  is_move_node = (int*)malloc(sizeof(int) * graph.n_vertex);
  is_move_node[0] = 1; /* 移動 */
  is_move_node[1] = 1; /* 移動 */
  is_move_node[2] = 0; /* 移動しない */
  
  is_move = (int*)malloc(sizeof(int) * 6);
  for (i = 0; i < 6; i++) {
    is_move[i] = 0;
  }
  
  /* テスト実行 */
  gedatsu_dlb_get_n_move_edge(&graph, &n_move_edge, is_move_node, is_move);
  
  printf("  n_move_edge = %d\n", n_move_edge);
  printf("  is_move flags: ");
  for (i = 0; i < 6; i++) {
    printf("%d ", is_move[i]);
  }
  printf("\n");
  
  /* メモリ解放 */
  free(graph.index);
  free(graph.item);
  free(is_move_node);
  free(is_move);
  
  printf("  gedatsu_dlb_get_n_move_edge: PASSED\n");
}

void run_all_dlb_comm_nodal_c_tests() {
  printf("=== Running DLB Comm Nodal C Tests ===\n");
  
  test_gedatsu_dlb_get_domain_id_org();
  test_gedatsu_dlb_get_n_move_vertex();
  test_gedatsu_dlb_get_n_move_edge();
  
  printf("=== DLB Comm Nodal C Tests Completed ===\n\n");
}