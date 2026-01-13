!> 動的負荷分散モジュール
module mod_gedatsu_dlb_handler
  use mod_gedatsu_graph
  use mod_gedatsu_graph_repart
  use mod_gedatsu_dlb
  use mod_gedatsu_dlb_comm_nodal
  use mod_gedatsu_dlb_comm_conn
  implicit none

contains

  !> @ingroup group_dlb
  !> 動的負荷分散のための事前分析
  subroutine gedatsu_dlb_analysis_with_weight(dlb, graph_node, node_wgt, edge_wgt, COM)
    implicit none
    !> [out] dlb 構造体
    type(gedatsu_dlb), intent(out) :: dlb
    !> [in,out] graph 構造体
    type(gedatsu_graph), intent(inout) :: graph_node
    !> [in] ノード重み
    integer(kint), allocatable, intent(in) :: node_wgt(:,:)
    !> [in] エッジ重み
    integer(kint), allocatable, intent(in) :: edge_wgt(:,:)
    !> [in] COM 構造体
    type(monolis_COM), intent(in) :: COM

    dlb%old%n_vertex = graph_node%n_vertex

    call monolis_com_get_n_internal_vertex(COM, graph_node%n_internal_vertex)

    if(monolis_mpi_get_local_comm_size(COM%comm) == 1) graph_node%n_internal_vertex = graph_node%n_vertex

    call gedatsu_graph_repartition_with_weight(graph_node, COM, node_wgt, edge_wgt)

    call monolis_alloc_I_1d(dlb%old%vertex_domain_id, graph_node%n_vertex)

    dlb%old%vertex_domain_id = graph_node%vertex_domain_id
  end subroutine gedatsu_dlb_analysis_with_weight

  !> @ingroup group_dlb
  !> 負荷分散：ノードグラフ情報のマネジメント構造体の確保
  subroutine gedatsu_dlb_construct_nodal_graph_manager(dlb, graph_node, COM)
    implicit none
    !> [in] dlb 構造体
    type(gedatsu_dlb) :: dlb
    !> [in,out] graph 構造体
    type(gedatsu_graph), intent(in) :: graph_node
    !> [in] COM 構造体
    type(monolis_COM), intent(in) :: COM

    call monolis_alloc_I_1d(dlb%gid, graph_node%n_vertex)
    dlb%gid = graph_node%vertex_id

    call gedatsu_dlb_get_nodal_graph_comm_table(dlb, graph_node, COM)
  end subroutine gedatsu_dlb_construct_nodal_graph_manager

  !> @ingroup group_dlb
  !> 負荷分散：付随グラフ情報のマネジメント構造体の確保
  subroutine gedatsu_dlb_construct_connectivity_graph_manager(dlb_node, dlb_conn, graph_conn, COM)
    implicit none
    !> [in] dlb 構造体
    type(gedatsu_dlb), intent(in) :: dlb_node
    !> [in] dlb 構造体
    type(gedatsu_dlb) :: dlb_conn
    !> [in] graph 構造体
    type(gedatsu_graph) :: graph_conn
    !> [in] COM 構造体
    type(monolis_COM), intent(in) :: COM

    if(monolis_mpi_get_local_comm_size(COM%comm) == 1)then
      graph_conn%n_internal_vertex = graph_conn%n_vertex
    endif

    call gedatsu_dlb_get_conn_graph_comm_table(dlb_node, dlb_conn, graph_conn, COM)
  end subroutine gedatsu_dlb_construct_connectivity_graph_manager

  !> @ingroup group_dlb
  !> 負荷分散：負荷分散前の計算点数を取得
  subroutine gedatsu_dlb_get_old_n_vertex(dlb, n_vertex)
    implicit none
    !> [in] dlb 構造体
    type(gedatsu_dlb), intent(in) :: dlb
    !> [out] 計算点数
    integer(kint), intent(out) :: n_vertex
    n_vertex = dlb%old%n_vertex
  end subroutine gedatsu_dlb_get_old_n_vertex

  !> @ingroup group_dlb
  !> 負荷分散：更新後のグラフの全ノード数を取得
  subroutine gedatsu_dlb_get_new_n_vertex(dlb, n_vertex)
    implicit none
    !> [in] dlb 構造体
    type(gedatsu_dlb) :: dlb
    !> [out] 更新後の計算点数
    integer(kint), intent(out) :: n_vertex
    n_vertex = dlb%new%n_vertex
  end subroutine gedatsu_dlb_get_new_n_vertex

  !> @ingroup group_dlb
  !> 負荷分散：更新後のグラフの内部ノード数を取得
  subroutine gedatsu_dlb_get_new_n_internal_vertex(dlb, n_internal_vertex)
    implicit none
    !> [in] dlb 構造体
    type(gedatsu_dlb) :: dlb
    !> [out] 更新後のノード数
    integer(kint), intent(out) :: n_internal_vertex
    n_internal_vertex = dlb%new%n_internal_vertex
  end subroutine gedatsu_dlb_get_new_n_internal_vertex

  !> @ingroup group_dlb
  !> 負荷分散：ノードグラフ情報の通信テーブル更新
  subroutine gedatsu_dlb_update_communicator(dlb, COM)
    implicit none
    !> [in] dlb 構造体
    type(gedatsu_dlb) :: dlb
    !> [in] COM 構造体
    type(monolis_COM) :: COM

    call monolis_com_finalize(COM)
    call monolis_com_copy(dlb%COM_overlap, COM)
  end subroutine gedatsu_dlb_update_communicator

!  !> @ingroup group_dlb
!  !> 負荷分散：ノードグラフ情報のアップデート（配列のメモリ再確保）
!  subroutine gedatsu_dlb_update_nodal_graph(dlb, graph_org, graph_new, COM)
!    implicit none
!    !> [in] dlb 構造体
!    type(gedatsu_dlb) :: dlb
!    !> [in,out] graph 構造体
!    type(gedatsu_graph) :: graph_org
!    !> [in,out] graph 構造体
!    type(gedatsu_graph) :: graph_new
!    !> [in] COM 構造体
!    type(monolis_COM), intent(in) :: COM
!  end subroutine gedatsu_dlb_update_nodal_graph

  !> @ingroup group_dlb
  !> 負荷分散：付随グラフ情報のアップデート（配列のメモリ再確保）
  subroutine gedatsu_dlb_update_connectivity_graph(dlb_node, dlb_conn, graph_org, graph_new, COM)
    implicit none
    !> [in] dlb 構造体
    type(gedatsu_dlb) :: dlb_node
    !> [in] dlb 構造体
    type(gedatsu_dlb) :: dlb_conn
    !> [in,out] graph 構造体
    type(gedatsu_graph) :: graph_org
    !> [in,out] graph 構造体
    type(gedatsu_graph) :: graph_new
    !> [in] COM 構造体
    type(monolis_COM), intent(in) :: COM

    call gedatsu_dlb_update_conn_graph_main(dlb_node, dlb_conn, graph_org, graph_new, COM)
  end subroutine gedatsu_dlb_update_connectivity_graph

  !> @ingroup group_dlb
  !> 負荷分散：1 次元整数配列のアップデート（配列のメモリ再確保）
  subroutine gedatsu_dlb_update_I_1d(dlb, ndof, var_org, var_new)
    implicit none
    !> [in] dlb 構造体
    type(gedatsu_dlb) :: dlb
    !> [in] 1 節点あたりの自由度
    integer(kint) :: ndof
    !> [in,out] アップデート前の配列
    integer(kint) :: var_org(:)
    !> [in,out] アップデート後の配列
    integer(kint) :: var_new(:)
    integer(kint) :: i, in, j
    real(kdouble) :: tcomm

    do i = 1, dlb%old%n_vertex
      in = dlb%perm(i)
      if(in == -1) cycle
      do j = 1, ndof
        var_new(ndof*(in-1) + j) = var_org(ndof*(i-1) + j)
      enddo
    enddo

    call monolis_SendRecv_I( &
      dlb%COM_internal%send_n_neib, &
      dlb%COM_internal%send_neib_pe, &
      dlb%COM_internal%recv_n_neib, &
      dlb%COM_internal%recv_neib_pe, &
      dlb%COM_internal%send_index, &
      dlb%COM_internal%send_item, &
      dlb%COM_internal%recv_index, &
      dlb%COM_internal%recv_item, &
      var_org, var_new, ndof, &
      dlb%COM_internal%comm)

    call monolis_mpi_update_I( &
      dlb%COM_overlap, ndof, var_new, tcomm)
  end subroutine gedatsu_dlb_update_I_1d

  !> @ingroup group_dlb
  !> 負荷分散：1 次元整数配列のアップデート（配列のメモリ再確保、可変ブロックサイズ）
  subroutine gedatsu_dlb_update_V_I_1d(dlb, &
    n_dof_list_in, n_dof_list_out, var_org, var_new)
    implicit none
    !> [in] dlb 構造体
    type(gedatsu_dlb) :: dlb
    !> [in] 1 節点あたりの自由度リスト
    integer(kint) :: n_dof_list_in(:)
    !> [in] 1 節点あたりの自由度リスト
    integer(kint) :: n_dof_list_out(:)
    !> [in,out] アップデート前の配列
    integer(kint) :: var_org(:)
    !> [in,out] アップデート後の配列
    integer(kint) :: var_new(:)
    integer(kint) :: i, in, j
    real(kdouble) :: tcomm
    integer(kint), allocatable :: temp_1(:)
    integer(kint), allocatable :: temp_2(:)

    call monolis_alloc_I_1d(temp_1, dlb%old%n_vertex + 1)
    call monolis_alloc_I_1d(temp_2, dlb%new%n_vertex + 1)
    call monolis_get_ndof_index_from_ndof_list(dlb%old%n_vertex, n_dof_list_in, temp_1)
    call monolis_get_ndof_index_from_ndof_list(dlb%new%n_vertex, n_dof_list_out, temp_2)

    do i = 1, dlb%old%n_vertex
      in = dlb%perm(i)
      if(in == -1) cycle
      do j = 1, n_dof_list_in(i)
        var_new(temp_1(in) + j) = var_org(temp_2(i) + j)
      enddo
    enddo

    call monolis_SendRecv_V_I( &
      dlb%COM_internal%send_n_neib, &
      dlb%COM_internal%send_neib_pe, &
      dlb%COM_internal%recv_n_neib, &
      dlb%COM_internal%recv_neib_pe, &
      dlb%COM_internal%send_index, &
      dlb%COM_internal%send_item, &
      dlb%COM_internal%recv_index, &
      dlb%COM_internal%recv_item, &
      var_org, var_new, temp_1, temp_2, &
      dlb%COM_internal%comm)

    call monolis_mpi_update_V_I( &
      dlb%COM_overlap, dlb%new%n_vertex, temp_2, var_new, tcomm)
  end subroutine gedatsu_dlb_update_V_I_1d

  !> @ingroup group_dlb
  !> 負荷分散：1 次元実数配列のアップデート（配列のメモリ再確保）
  subroutine gedatsu_dlb_update_R_1d(dlb, ndof, var_org, var_new)
    implicit none
    !> [in] dlb 構造体
    type(gedatsu_dlb) :: dlb
    !> [in] 1 節点あたりの自由度
    integer(kint) :: ndof
    !> [in,out] アップデート前の配列
    real(kdouble) :: var_org(:)
    !> [in,out] アップデート後の配列
    real(kdouble) :: var_new(:)
    integer(kint) :: i, in, j
    real(kdouble) :: tcomm

    do i = 1, dlb%old%n_vertex
      in = dlb%perm(i)
      if(in == -1) cycle
      do j = 1, ndof
        var_new(ndof*(in-1) + j) = var_org(ndof*(i-1) + j)
      enddo
    enddo

    call monolis_SendRecv_R( &
      dlb%COM_internal%send_n_neib, &
      dlb%COM_internal%send_neib_pe, &
      dlb%COM_internal%recv_n_neib, &
      dlb%COM_internal%recv_neib_pe, &
      dlb%COM_internal%send_index, &
      dlb%COM_internal%send_item, &
      dlb%COM_internal%recv_index, &
      dlb%COM_internal%recv_item, &
      var_org, var_new, ndof, &
      dlb%COM_internal%comm)

    call monolis_mpi_update_R( &
      dlb%COM_overlap, ndof, var_new, tcomm)
  end subroutine gedatsu_dlb_update_R_1d

  !> @ingroup group_dlb
  !> 負荷分散：1 次元実数配列のアップデート（配列のメモリ再確保、可変ブロックサイズ）
  subroutine gedatsu_dlb_update_V_R_1d(dlb, &
    n_dof_list_in, n_dof_list_out, var_org, var_new)
    implicit none
    !> [in] dlb 構造体
    type(gedatsu_dlb) :: dlb
    !> [in] 1 節点あたりの自由度リスト
    integer(kint) :: n_dof_list_in(:)
    !> [in] 1 節点あたりの自由度リスト
    integer(kint) :: n_dof_list_out(:)
    !> [in,out] アップデート前の配列
    real(kdouble) :: var_org(:)
    !> [in,out] アップデート後の配列
    real(kdouble) :: var_new(:)
    integer(kint) :: i, in, j
    real(kdouble) :: tcomm
    integer(kint), allocatable :: temp_1(:)
    integer(kint), allocatable :: temp_2(:)

    call monolis_alloc_I_1d(temp_1, dlb%old%n_vertex + 1)
    call monolis_alloc_I_1d(temp_2, dlb%new%n_vertex + 1)
    call monolis_get_ndof_index_from_ndof_list(dlb%old%n_vertex, n_dof_list_in, temp_1)
    call monolis_get_ndof_index_from_ndof_list(dlb%new%n_vertex, n_dof_list_out, temp_2)

    do i = 1, dlb%old%n_vertex
      in = dlb%perm(i)
      if(in == -1) cycle
      do j = 1, n_dof_list_in(i)
        var_new(temp_1(in) + j) = var_org(temp_2(i) + j)
      enddo
    enddo

    call monolis_SendRecv_V_R( &
      dlb%COM_internal%send_n_neib, &
      dlb%COM_internal%send_neib_pe, &
      dlb%COM_internal%recv_n_neib, &
      dlb%COM_internal%recv_neib_pe, &
      dlb%COM_internal%send_index, &
      dlb%COM_internal%send_item, &
      dlb%COM_internal%recv_index, &
      dlb%COM_internal%recv_item, &
      var_org, var_new, temp_1, temp_2, &
      dlb%COM_internal%comm)

    call monolis_mpi_update_V_R( &
      dlb%COM_overlap, dlb%new%n_vertex, temp_2, var_new, tcomm)
  end subroutine gedatsu_dlb_update_V_R_1d

  !> @ingroup group_dlb
  !> 負荷分散：1 次元複素数配列のアップデート（配列のメモリ再確保）
  subroutine gedatsu_dlb_update_C_1d(dlb, ndof, var_org, var_new)
    implicit none
    !> [in] dlb 構造体
    type(gedatsu_dlb) :: dlb
    !> [in] 1 節点あたりの自由度
    integer(kint) :: ndof
    !> [in,out] アップデート前の配列
    complex(kdouble) :: var_org(:)
    !> [in,out] アップデート後の配列
    complex(kdouble) :: var_new(:)
    integer(kint) :: i, in, j
    real(kdouble) :: tcomm

    do i = 1, dlb%old%n_vertex
      in = dlb%perm(i)
      if(in == -1) cycle
      do j = 1, ndof
        var_new(ndof*(in-1) + j) = var_org(ndof*(i-1) + j)
      enddo
    enddo

    call monolis_SendRecv_C( &
      dlb%COM_internal%send_n_neib, &
      dlb%COM_internal%send_neib_pe, &
      dlb%COM_internal%recv_n_neib, &
      dlb%COM_internal%recv_neib_pe, &
      dlb%COM_internal%send_index, &
      dlb%COM_internal%send_item, &
      dlb%COM_internal%recv_index, &
      dlb%COM_internal%recv_item, &
      var_org, var_new, ndof, &
      dlb%COM_internal%comm)

    call monolis_mpi_update_C( &
      dlb%COM_overlap, ndof, var_new, tcomm)
  end subroutine gedatsu_dlb_update_C_1d

  !> @ingroup group_dlb
  !> 負荷分散：1 次元複素数配列のアップデート（配列のメモリ再確保、可変ブロックサイズ）
  subroutine gedatsu_dlb_update_V_C_1d(dlb, &
    n_dof_list_in, n_dof_list_out, var_org, var_new)
    implicit none
    !> [in] dlb 構造体
    type(gedatsu_dlb) :: dlb
    !> [in] 1 節点あたりの自由度リスト
    integer(kint) :: n_dof_list_in(:)
    !> [in] 1 節点あたりの自由度リスト
    integer(kint) :: n_dof_list_out(:)
    !> [in,out] アップデート前の配列
    complex(kdouble) :: var_org(:)
    !> [in,out] アップデート後の配列
    complex(kdouble) :: var_new(:)
    integer(kint) :: i, in, j
    real(kdouble) :: tcomm
    integer(kint), allocatable :: temp_1(:)
    integer(kint), allocatable :: temp_2(:)

    call monolis_alloc_I_1d(temp_1, dlb%old%n_vertex + 1)
    call monolis_alloc_I_1d(temp_2, dlb%new%n_vertex + 1)
    call monolis_get_ndof_index_from_ndof_list(dlb%old%n_vertex, n_dof_list_in, temp_1)
    call monolis_get_ndof_index_from_ndof_list(dlb%new%n_vertex, n_dof_list_out, temp_2)

    do i = 1, dlb%old%n_vertex
      in = dlb%perm(i)
      if(in == -1) cycle
      do j = 1, n_dof_list_in(i)
        var_new(temp_1(in) + j) = var_org(temp_2(i) + j)
      enddo
    enddo

    call monolis_SendRecv_V_C( &
      dlb%COM_internal%send_n_neib, &
      dlb%COM_internal%send_neib_pe, &
      dlb%COM_internal%recv_n_neib, &
      dlb%COM_internal%recv_neib_pe, &
      dlb%COM_internal%send_index, &
      dlb%COM_internal%send_item, &
      dlb%COM_internal%recv_index, &
      dlb%COM_internal%recv_item, &
      var_org, var_new, temp_1, temp_2, &
      dlb%COM_internal%comm)

    call monolis_mpi_update_V_C( &
      dlb%COM_overlap, dlb%new%n_vertex, temp_2, var_new, tcomm)
  end subroutine gedatsu_dlb_update_V_C_1d

end module mod_gedatsu_dlb_handler
