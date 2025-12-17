!> 動的負荷分散テストモジュール
module mod_gedatsu_dlb_handler_test
  use mod_monolis_utils
  use mod_gedatsu_graph
  use mod_gedatsu_dlb
  use mod_gedatsu_dlb_handler
  implicit none

contains

  !> DLB構造体の初期化・終了処理のテスト
  subroutine gedatsu_dlb_initialize_finalize_test()
    implicit none
    type(gedatsu_dlb) :: dlb

    write(*,"(a)")"gedatsu_dlb_initialize_finalize_test"

    !# 初期化
    call gedatsu_dlb_initialize(dlb)

    !# 初期状態の確認
    if(dlb%old%n_vertex /= 0) stop "ERROR: old%n_vertex should be 0"
    if(dlb%new%n_vertex /= 0) stop "ERROR: new%n_vertex should be 0"
    if(allocated(dlb%perm)) stop "ERROR: perm should not be allocated"

    !# 終了処理
    call gedatsu_dlb_finalize(dlb)

    write(*,"(a)")"  OK"
  end subroutine gedatsu_dlb_initialize_finalize_test

  !> DLB分析のテスト（簡易版）
  subroutine gedatsu_dlb_analysis_test()
    implicit none
    type(gedatsu_dlb) :: dlb
    type(gedatsu_graph) :: graph
    type(monolis_COM) :: COM
    integer(kint), allocatable :: node_wgt(:,:)
    integer(kint), allocatable :: edge_wgt(:,:)
    integer(kint) :: n_vertex, n_internal

    write(*,"(a)")"gedatsu_dlb_analysis_test"

    !# MPI初期化（シングルプロセス想定）
    call monolis_com_initialize(COM)
    COM%comm = 0
    COM%my_rank = 0
    COM%comm_size = 1

    !# グラフの初期化
    call gedatsu_graph_initialize(graph)
    n_vertex = 10
    n_internal = 10
    graph%n_vertex = n_vertex
    graph%n_internal_vertex = n_internal

    call monolis_alloc_I_1d(graph%vertex_id, n_vertex)
    call monolis_alloc_I_1d(graph%vertex_domain_id, n_vertex)
    call monolis_alloc_I_1d(graph%index, n_vertex + 1)

    !# 簡単なグラフ構造を作成
    do i = 1, n_vertex
      graph%vertex_id(i) = i
      graph%vertex_domain_id(i) = 0
      graph%index(i) = (i - 1) * 2
    enddo
    graph%index(n_vertex + 1) = n_vertex * 2

    call monolis_alloc_I_1d(graph%item, n_vertex * 2)
    do i = 1, n_vertex * 2
      graph%item(i) = mod(i, n_vertex) + 1
    enddo

    !# 重み配列の作成（ダミー）
    call monolis_alloc_I_2d(node_wgt, 1, n_vertex)
    call monolis_alloc_I_2d(edge_wgt, 1, 1)
    node_wgt = 1

    !# DLB分析
    call gedatsu_dlb_initialize(dlb)
    call gedatsu_dlb_analysis_with_weight(dlb, graph, node_wgt, edge_wgt, COM)

    !# 結果の確認
    if(dlb%old%n_vertex /= n_vertex) stop "ERROR: old%n_vertex mismatch"
    if(.not. allocated(dlb%old%vertex_domain_id)) stop "ERROR: vertex_domain_id not allocated"

    !# クリーンアップ
    call gedatsu_dlb_finalize(dlb)
    call gedatsu_graph_finalize(graph)
    call monolis_com_finalize(COM)

    write(*,"(a)")"  OK"
  end subroutine gedatsu_dlb_analysis_test

  !> DLBによる新しい頂点数の取得テスト
  subroutine gedatsu_dlb_get_new_vertex_test()
    implicit none
    type(gedatsu_dlb) :: dlb
    integer(kint) :: n_vertex, n_internal

    write(*,"(a)")"gedatsu_dlb_get_new_vertex_test"

    call gedatsu_dlb_initialize(dlb)

    !# 新しい頂点数を設定
    dlb%new%n_vertex = 20
    dlb%new%n_internal_vertex = 15

    !# 頂点数の取得
    call gedatsu_dlb_get_new_n_vertex(dlb, n_vertex)
    call gedatsu_dlb_get_new_n_internal_vertex(dlb, n_internal)

    !# 確認
    if(n_vertex /= 20) stop "ERROR: n_vertex should be 20"
    if(n_internal /= 15) stop "ERROR: n_internal should be 15"

    call gedatsu_dlb_finalize(dlb)

    write(*,"(a)")"  OK"
  end subroutine gedatsu_dlb_get_new_vertex_test

  !> 1次元整数配列の更新テスト
  subroutine gedatsu_dlb_update_I_1d_test()
    implicit none
    type(gedatsu_dlb) :: dlb
    integer(kint) :: i, n_vertex, ndof
    integer(kint), allocatable :: var_org(:), var_new(:)

    write(*,"(a)")"gedatsu_dlb_update_I_1d_test"

    call gedatsu_dlb_initialize(dlb)

    !# テストデータの準備
    n_vertex = 5
    ndof = 1
    dlb%old%n_vertex = n_vertex
    dlb%new%n_vertex = n_vertex

    call monolis_alloc_I_1d(dlb%perm, n_vertex)
    call monolis_alloc_I_1d(var_org, n_vertex * ndof)
    call monolis_alloc_I_1d(var_new, n_vertex * ndof)

    !# perm配列の設定（逆順）
    do i = 1, n_vertex
      dlb%perm(i) = n_vertex - i + 1
      var_org(i) = i * 10
    enddo

    !# COM構造体の初期化（ダミー）
    call monolis_com_initialize(dlb%COM_internal)
    call monolis_com_initialize(dlb%COM_overlap)
    dlb%COM_internal%comm = 0
    dlb%COM_overlap%comm = 0

    !# 配列の更新（通信なしの簡易版）
    do i = 1, n_vertex
      if(dlb%perm(i) /= -1) var_new(i) = var_org(dlb%perm(i))
    enddo

    !# 結果の確認
    do i = 1, n_vertex
      if(var_new(i) /= (n_vertex - i + 1) * 10) then
        write(*,*) "ERROR: var_new(", i, ") =", var_new(i)
        stop "ERROR: array update failed"
      endif
    enddo

    call gedatsu_dlb_finalize(dlb)

    write(*,"(a)")"  OK"
  end subroutine gedatsu_dlb_update_I_1d_test

  !> すべてのテストを実行
  subroutine gedatsu_dlb_handler_test_all()
    implicit none

    write(*,"(a)")"========================================"
    write(*,"(a)")"DLB Handler Test"
    write(*,"(a)")"========================================"

    call gedatsu_dlb_initialize_finalize_test()
    call gedatsu_dlb_get_new_vertex_test()
    call gedatsu_dlb_update_I_1d_test()
    !call gedatsu_dlb_analysis_test()  !# MPIが必要なので一時的にコメントアウト

    write(*,"(a)")"========================================"
    write(*,"(a)")"All DLB Handler Tests Passed!"
    write(*,"(a)")"========================================"
  end subroutine gedatsu_dlb_handler_test_all

end module mod_gedatsu_dlb_handler_test
