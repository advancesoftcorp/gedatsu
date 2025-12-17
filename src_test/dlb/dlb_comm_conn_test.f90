!> 動的負荷分散テストモジュール
module mod_gedatsu_dlb_comm_conn_test
  use mod_monolis_utils
  use mod_gedatsu_graph
  use mod_gedatsu_dlb
  use mod_gedatsu_dlb_comm_conn
  implicit none

contains

  !> 送信する要素の判定テスト
  subroutine gedatsu_dlb_get_n_move_connectivity_test()
    implicit none
    type(gedatsu_graph) :: graph
    integer(kint), allocatable :: is_send_nodal_vertex(:)
    integer(kint) :: n_send_conn
    integer(kint), allocatable :: is_send_conn(:)
    integer(kint) :: i, n_vertex, n_elem

    write(*,"(a)")"gedatsu_dlb_get_n_move_connectivity_test"

    !# グラフの初期化（要素グラフ）
    call gedatsu_graph_initialize(graph)
    n_elem = 5
    n_vertex = 10
    graph%n_vertex = n_elem

    call monolis_alloc_I_1d(graph%index, n_elem + 1)
    call monolis_alloc_I_1d(graph%item, 20)
    call monolis_alloc_I_1d(is_send_nodal_vertex, n_vertex)
    call monolis_alloc_I_1d(is_send_conn, n_elem)

    !# 要素の接続情報を設定（各要素が4節点）
    do i = 1, n_elem
      graph%index(i) = (i - 1) * 4
    enddo
    graph%index(n_elem + 1) = n_elem * 4

    !# 要素を構成する節点を設定
    do i = 1, n_elem * 4
      graph%item(i) = mod(i - 1, n_vertex) + 1
    enddo

    !# 送信する節点を設定
    is_send_nodal_vertex = 0
    is_send_nodal_vertex(3) = 1
    is_send_nodal_vertex(5) = 1

    !# 送信する要素の判定
    call gedatsu_dlb_get_n_move_connectivity(graph, is_send_nodal_vertex, &
      n_send_conn, is_send_conn)

    !# 確認（送信節点を含む要素が判定される）
    if(n_send_conn == 0) stop "ERROR: n_send_conn should not be 0"

    !# クリーンアップ
    call gedatsu_graph_finalize(graph)
    call monolis_dealloc_I_1d(is_send_nodal_vertex)
    call monolis_dealloc_I_1d(is_send_conn)

    write(*,"(a)")"  OK"
  end subroutine gedatsu_dlb_get_n_move_connectivity_test

  !> DLBによる内部節点判定テスト
  subroutine gedatsu_dlb_get_n_move_internal_vertex_by_dlb_test()
    implicit none
    type(gedatsu_dlb) :: dlb
    integer(kint), allocatable :: is_send(:)
    integer(kint) :: n_vertex, rank

    write(*,"(a)")"gedatsu_dlb_get_n_move_internal_vertex_by_dlb_test"

    !# DLBの初期化
    call gedatsu_dlb_initialize(dlb)
    n_vertex = 10

    !# COM_internal構造体の設定
    dlb%COM_internal%send_n_neib = 1
    call monolis_palloc_I_1d(dlb%COM_internal%send_neib_pe, 1)
    call monolis_palloc_I_1d(dlb%COM_internal%send_index, 2)
    call monolis_palloc_I_1d(dlb%COM_internal%send_item, 3)

    dlb%COM_internal%send_neib_pe(1) = 1
    dlb%COM_internal%send_index(1) = 0
    dlb%COM_internal%send_index(2) = 3
    dlb%COM_internal%send_item(1) = 2
    dlb%COM_internal%send_item(2) = 4
    dlb%COM_internal%send_item(3) = 6

    call monolis_alloc_I_1d(is_send, n_vertex)
    is_send = 0

    !# ランク1に送信する節点を判定
    rank = 1
    call gedatsu_dlb_get_n_move_internal_vertex_by_dlb(dlb, is_send, rank)

    !# 確認
    if(is_send(2) /= 1) stop "ERROR: is_send(2) should be 1"
    if(is_send(4) /= 1) stop "ERROR: is_send(4) should be 1"
    if(is_send(6) /= 1) stop "ERROR: is_send(6) should be 1"
    if(is_send(1) /= 0) stop "ERROR: is_send(1) should be 0"

    !# クリーンアップ
    call gedatsu_dlb_finalize(dlb)
    call monolis_dealloc_I_1d(is_send)

    write(*,"(a)")"  OK"
  end subroutine gedatsu_dlb_get_n_move_internal_vertex_by_dlb_test

  !> グローバルIDからローカルIDへの変換テスト
  subroutine gedatsu_dlb_convert_conn_gid_to_lid_test()
    implicit none
    type(gedatsu_dlb) :: dlb_node
    type(gedatsu_graph) :: graph
    integer(kint) :: i, n_vertex, n_elem

    write(*,"(a)")"gedatsu_dlb_convert_conn_gid_to_lid_test"

    !# 初期化
    call gedatsu_dlb_initialize(dlb_node)
    call gedatsu_graph_initialize(graph)

    !# 節点のグローバルIDを設定
    n_vertex = 10
    dlb_node%new%n_vertex = n_vertex
    call monolis_alloc_I_1d(dlb_node%new%vertex_id, n_vertex)
    do i = 1, n_vertex
      dlb_node%new%vertex_id(i) = i * 10  !# 10, 20, 30, ...
    enddo

    !# 要素グラフを作成
    n_elem = 3
    graph%n_vertex = n_elem
    call monolis_alloc_I_1d(graph%index, n_elem + 1)
    call monolis_alloc_I_1d(graph%item, 9)

    graph%index(1) = 0
    graph%index(2) = 3
    graph%index(3) = 6
    graph%index(4) = 9

    !# グローバルIDで設定
    graph%item(1) = 10  !# グローバルID
    graph%item(2) = 20
    graph%item(3) = 30
    graph%item(4) = 40
    graph%item(5) = 50
    graph%item(6) = 60
    graph%item(7) = 70
    graph%item(8) = 80
    graph%item(9) = 90

    !# グローバルIDをローカルIDに変換
    call gedatsu_dlb_convert_conn_gid_to_lid(dlb_node, graph)

    !# 確認（グローバルID 10 -> ローカルID 1）
    if(graph%item(1) /= 1) stop "ERROR: item(1) should be 1"
    if(graph%item(2) /= 2) stop "ERROR: item(2) should be 2"
    if(graph%item(3) /= 3) stop "ERROR: item(3) should be 3"

    !# クリーンアップ
    call gedatsu_dlb_finalize(dlb_node)
    call gedatsu_graph_finalize(graph)

    write(*,"(a)")"  OK"
  end subroutine gedatsu_dlb_convert_conn_gid_to_lid_test

  !> すべてのテストを実行
  subroutine gedatsu_dlb_comm_conn_test_all()
    implicit none

    write(*,"(a)")"========================================"
    write(*,"(a)")"DLB Comm Connectivity Test"
    write(*,"(a)")"========================================"

    call gedatsu_dlb_get_n_move_connectivity_test()
    call gedatsu_dlb_get_n_move_internal_vertex_by_dlb_test()
    call gedatsu_dlb_convert_conn_gid_to_lid_test()

    write(*,"(a)")"========================================"
    write(*,"(a)")"All DLB Comm Connectivity Tests Passed!"
    write(*,"(a)")"========================================"
  end subroutine gedatsu_dlb_comm_conn_test_all

end module mod_gedatsu_dlb_comm_conn_test