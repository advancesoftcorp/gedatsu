!> 動的負荷分散テストモジュール
module mod_gedatsu_dlb_comm_nodal_test
  use mod_monolis_utils
  use mod_gedatsu_graph
  use mod_gedatsu_dlb
  use mod_gedatsu_dlb_comm_nodal
  implicit none

contains

  !> 元の領域番号取得のテスト
  subroutine gedatsu_dlb_get_domain_id_org_test()
    implicit none
    type(monolis_COM) :: COM
    integer(kint), allocatable :: domain_id_org(:)
    integer(kint) :: n_vertex

    write(*,"(a)")"gedatsu_dlb_get_domain_id_org_test"

    !# MPI初期化（シングルプロセス想定）
    call monolis_com_initialize(COM)
    COM%comm = 0
    COM%my_rank = 0
    COM%comm_size = 1

    n_vertex = 10

    !# 元の領域番号を取得
    call gedatsu_dlb_get_domain_id_org(n_vertex, COM, domain_id_org)

    !# 確認
    if(.not. allocated(domain_id_org)) stop "ERROR: domain_id_org not allocated"
    if(size(domain_id_org) /= n_vertex) stop "ERROR: domain_id_org size mismatch"
    if(any(domain_id_org /= 0)) stop "ERROR: domain_id_org should be all 0"

    !# クリーンアップ
    call monolis_dealloc_I_1d(domain_id_org)
    call monolis_com_finalize(COM)

    write(*,"(a)")"  OK"
  end subroutine gedatsu_dlb_get_domain_id_org_test

  !> 内部節点の移動判定テスト
  subroutine gedatsu_dlb_get_n_move_internal_vertex_test()
    implicit none
    type(gedatsu_graph) :: graph
    integer(kint) :: n_move_vertex
    integer(kint), allocatable :: is_move(:)
    integer(kint), allocatable :: domain_id_org(:)
    integer(kint) :: i, n_vertex

    write(*,"(a)")"gedatsu_dlb_get_n_move_internal_vertex_test"

    !# グラフの初期化
    call gedatsu_graph_initialize(graph)
    n_vertex = 10
    graph%n_vertex = n_vertex
    graph%n_internal_vertex = 8

    call monolis_alloc_I_1d(graph%vertex_domain_id, n_vertex)
    call monolis_alloc_I_1d(domain_id_org, n_vertex)
    call monolis_alloc_I_1d(is_move, n_vertex)

    !# テストデータの設定
    do i = 1, n_vertex
      domain_id_org(i) = 0
      graph%vertex_domain_id(i) = 0
      is_move(i) = 0
    enddo

    !# 一部の節点を別の領域に移動
    graph%vertex_domain_id(3) = 1
    graph%vertex_domain_id(5) = 1

    !# 移動する内部節点の判定
    call gedatsu_dlb_get_n_move_internal_vertex(graph, n_move_vertex, is_move, &
      domain_id_org, 0, 1)

    !# 確認
    if(n_move_vertex /= 2) then
      write(*,*) "ERROR: n_move_vertex should be 2, got", n_move_vertex
      stop
    endif
    if(is_move(3) /= 1) stop "ERROR: is_move(3) should be 1"
    if(is_move(5) /= 1) stop "ERROR: is_move(5) should be 1"

    !# クリーンアップ
    call gedatsu_graph_finalize(graph)
    call monolis_dealloc_I_1d(domain_id_org)
    call monolis_dealloc_I_1d(is_move)

    write(*,"(a)")"  OK"
  end subroutine gedatsu_dlb_get_n_move_internal_vertex_test

  !> オーバーラップ節点の移動判定テスト
  subroutine gedatsu_dlb_get_n_move_overlap_vertex_test()
    implicit none
    type(gedatsu_graph) :: graph
    integer(kint) :: n_move_vertex
    integer(kint), allocatable :: is_move(:)
    integer(kint), allocatable :: domain_id_org(:)
    integer(kint) :: i, n_vertex

    write(*,"(a)")"gedatsu_dlb_get_n_move_overlap_vertex_test"

    !# グラフの初期化
    call gedatsu_graph_initialize(graph)
    n_vertex = 10
    graph%n_vertex = n_vertex
    graph%n_internal_vertex = 8

    call monolis_alloc_I_1d(graph%vertex_domain_id, n_vertex)
    call monolis_alloc_I_1d(domain_id_org, n_vertex)
    call monolis_alloc_I_1d(is_move, n_vertex)
    call monolis_alloc_I_1d(graph%index, n_vertex + 1)
    call monolis_alloc_I_1d(graph%item, 20)

    !# テストデータの設定
    do i = 1, n_vertex
      domain_id_org(i) = 0
      graph%vertex_domain_id(i) = 0
      is_move(i) = 0
      graph%index(i) = (i - 1) * 2
    enddo
    graph%index(n_vertex + 1) = n_vertex * 2

    !# 隣接関係の設定
    do i = 1, n_vertex * 2
      graph%item(i) = mod(i, n_vertex) + 1
    enddo

    !# 一部の節点を別の領域に移動
    graph%vertex_domain_id(3) = 1

    !# オーバーラップ節点を含む移動判定
    call gedatsu_dlb_get_n_move_overlap_vertex(graph, n_move_vertex, is_move, &
      domain_id_org, 0, 1)

    !# 確認（内部節点とその隣接節点が移動対象）
    if(n_move_vertex == 0) stop "ERROR: n_move_vertex should not be 0"
    if(is_move(3) /= 1) stop "ERROR: is_move(3) should be 1"

    !# クリーンアップ
    call gedatsu_graph_finalize(graph)
    call monolis_dealloc_I_1d(domain_id_org)
    call monolis_dealloc_I_1d(is_move)

    write(*,"(a)")"  OK"
  end subroutine gedatsu_dlb_get_n_move_overlap_vertex_test

  !> perm配列作成のテスト
  subroutine gedatsu_dlb_create_perm_array_test()
    implicit none
    type(gedatsu_dlb) :: dlb
    type(gedatsu_graph) :: graph
    type(gedatsu_update_db), allocatable :: update_db(:)
    type(monolis_COM) :: COM
    integer(kint) :: i, n_vertex, comm_size

    write(*,"(a)")"gedatsu_dlb_create_perm_array_test"

    !# 初期化
    call gedatsu_dlb_initialize(dlb)
    call gedatsu_graph_initialize(graph)
    call monolis_com_initialize(COM)

    n_vertex = 10
    comm_size = 1
    graph%n_vertex = n_vertex
    graph%n_internal_vertex = 8

    COM%comm = 0
    COM%my_rank = 0
    COM%comm_size = comm_size

    !# update_dbの準備
    allocate(update_db(comm_size))
    call monolis_alloc_I_1d(update_db(1)%is_send_node, n_vertex)
    update_db(1)%n_send_node = 2
    update_db(1)%is_send_node = 0
    update_db(1)%is_send_node(3) = 1
    update_db(1)%is_send_node(5) = 1

    !# perm配列の作成
    call gedatsu_dlb_create_perm_array(dlb, graph, update_db, COM)

    !# 確認
    if(.not. allocated(dlb%perm)) stop "ERROR: perm not allocated"
    if(size(dlb%perm) /= n_vertex) stop "ERROR: perm size mismatch"
    if(dlb%perm(3) /= -1) stop "ERROR: perm(3) should be -1"
    if(dlb%perm(5) /= -1) stop "ERROR: perm(5) should be -1"

    !# 送信されない節点のpermは連番
    if(dlb%perm(1) <= 0) stop "ERROR: perm(1) should be positive"

    !# クリーンアップ
    call gedatsu_dlb_finalize(dlb)
    call gedatsu_graph_finalize(graph)
    call monolis_com_finalize(COM)
    deallocate(update_db)

    write(*,"(a)")"  OK"
  end subroutine gedatsu_dlb_create_perm_array_test

  !> すべてのテストを実行
  subroutine gedatsu_dlb_comm_nodal_test_all()
    implicit none

    write(*,"(a)")"========================================"
    write(*,"(a)")"DLB Comm Nodal Test"
    write(*,"(a)")"========================================"

    call gedatsu_dlb_get_domain_id_org_test()
    call gedatsu_dlb_get_n_move_internal_vertex_test()
    call gedatsu_dlb_get_n_move_overlap_vertex_test()
    call gedatsu_dlb_create_perm_array_test()

    write(*,"(a)")"========================================"
    write(*,"(a)")"All DLB Comm Nodal Tests Passed!"
    write(*,"(a)")"========================================"
  end subroutine gedatsu_dlb_comm_nodal_test_all

end module mod_gedatsu_dlb_comm_nodal_test