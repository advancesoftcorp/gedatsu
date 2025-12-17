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
  subroutine gedatsu_dlb_analysis_with_weight(dlb, graph, node_wgt, edge_wgt, COM)
    implicit none
    !> [out] dlb 構造体
    type(gedatsu_dlb), intent(out) :: dlb
    !> [in,out] graph 構造体
    type(gedatsu_graph), intent(inout) :: graph
    !> [in] ノード重み
    integer(kint), allocatable, intent(in) :: node_wgt(:,:)
    !> [in] エッジ重み
    integer(kint), allocatable, intent(in) :: edge_wgt(:,:)
    !> [in] COM 構造体
    type(monolis_COM), intent(in) :: COM

    dlb%old%n_vertex = graph%n_vertex

    call monolis_com_get_n_internal_vertex(COM, graph%n_internal_vertex)

    call gedatsu_graph_repartition_with_weight(graph, COM, node_wgt, edge_wgt)

    call monolis_alloc_I_1d(dlb%old%vertex_domain_id, graph%n_vertex)

    dlb%old%vertex_domain_id = graph%vertex_domain_id
  end subroutine gedatsu_dlb_analysis_with_weight

  !> @ingroup group_dlb
  !> 負荷分散：ノードグラフ情報のマネジメント構造体の確保
  subroutine gedatsu_dlb_construct_nodal_graph_manager(dlb, graph, COM)
    implicit none
    !> [in] dlb 構造体
    type(gedatsu_dlb) :: dlb
    !> [in,out] graph 構造体
    type(gedatsu_graph), intent(in) :: graph
    !> [in] COM 構造体
    type(monolis_COM), intent(in) :: COM

    call gedatsu_dlb_get_nodal_graph_comm_table(dlb, graph, COM)
  end subroutine gedatsu_dlb_construct_nodal_graph_manager

  !> @ingroup group_dlb
  !> 負荷分散：付随グラフ情報のマネジメント構造体の確保
  subroutine gedatsu_dlb_construct_connectivity_graph_manager(dlb_node, dlb_conn, graph, COM)
    implicit none
    !> [in] dlb 構造体
    type(gedatsu_dlb), intent(in) :: dlb_node
    !> [in] dlb 構造体
    type(gedatsu_dlb) :: dlb_conn
    !> [in] graph 構造体
    type(gedatsu_graph), intent(in) :: graph
    !> [in] COM 構造体
    type(monolis_COM), intent(in) :: COM

    call gedatsu_dlb_get_conn_graph_comm_table(dlb_node, dlb_conn, graph, COM)
  end subroutine gedatsu_dlb_construct_connectivity_graph_manager

  subroutine gedatsu_dlb_get_new_n_vertex(dlb, n_vertex)
    implicit none
    !> [in] dlb 構造体
    type(gedatsu_dlb) :: dlb
    !> [out] 更新後のノード数
    integer(kint), intent(out) :: n_vertex
    n_vertex = dlb%new%n_vertex
  end subroutine gedatsu_dlb_get_new_n_vertex

  subroutine gedatsu_dlb_get_new_n_internal_vertex(dlb, n_internal_vertex)
    implicit none
    !> [in] dlb 構造体
    type(gedatsu_dlb) :: dlb
    !> [out] 更新後のノード数
    integer(kint), intent(out) :: n_internal_vertex
    n_internal_vertex = dlb%new%n_internal_vertex
  end subroutine gedatsu_dlb_get_new_n_internal_vertex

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
!    !> [in,out] graph 構造体
!    type(gedatsu_graph) :: graph_tmp
!    !> [in] COM 構造体
!    type(monolis_COM), intent(in) :: COM
!!    integer(kint), allocatable :: recv_global_id(:)
!!    integer(kint), allocatable :: recv_domain_org(:)
!!
!!    call gedatsu_dlb_get_temporary_nodal_graph(dlb, graph_org, graph_tmp, &
!!      & recv_global_id, recv_domain_org, COM)
!!
!!    call gedatsu_dlb_get_new_nodal_graph(graph_tmp, graph_new, COM)
!!
!!    call gedatsu_dlb_get_nodal_graph_comm_table_modify(dlb, graph_new, &
!!      & recv_global_id, recv_domain_org, COM)
!!
!!    call gedatsu_dlb_get_perm_array(dlb, graph_org, graph_new)
!  end subroutine gedatsu_dlb_update_nodal_graph

  !> @ingroup group_dlb
  !> 負荷分散：付随グラフ情報のアップデート（配列のメモリ再確保）
  subroutine gedatsu_dlb_update_connectivity_graph(dlb, graph_org, graph_new, COM)
    implicit none
    !> [in] dlb 構造体
    type(gedatsu_dlb) :: dlb
    !> [in,out] graph 構造体
    type(gedatsu_graph) :: graph_org
    !> [in,out] graph 構造体
    type(gedatsu_graph) :: graph_new
    !> [in,out] graph 構造体
    type(gedatsu_graph) :: graph_tmp
    !> [in] COM 構造体
    type(monolis_COM), intent(in) :: COM
!    integer(kint), allocatable :: recv_global_id(:)
!
!    call gedatsu_dlb_get_temporary_conn_graph(dlb, nodal_graph_org, nodal_graph_new, &
!      & conn_graph_org, conn_graph_new, recv_global_id, COM)
!
!    call gedatsi_dlb_get_local_conn(nodal_graph_new, conn_graph_new)
!
!    call gedatsu_dlb_get_conn_graph_comm_table_modify(dlb, conn_graph_new, recv_global_id, COM)
!
!    call gedatsu_dlb_get_perm_array(dlb, conn_graph_org, conn_graph_new)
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
        var_new(ndof*(i-1) + j) = var_org(ndof*(in-1) + j)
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
        var_new(ndof*(i-1) + j) = var_org(ndof*(in-1) + j)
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
        var_new(ndof*(i-1) + j) = var_org(ndof*(in-1) + j)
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

!  !> @ingroup group_dlb
!  !> TBA
!  subroutine gedatsi_dlb_get_local_conn(nodal_graph_new, conn_graph_new)
!    implicit none
!    !> [in] graph 構造体
!    type(gedatsu_graph) :: nodal_graph_new
!    !> [in,out] graph 構造体
!    type(gedatsu_graph) :: conn_graph_new
!    integer(kint) :: i, id, idx
!    integer(kint), allocatable :: perm(:)
!    integer(kint), allocatable :: ids(:)
!
!    call monolis_alloc_I_1d(perm, nodal_graph_new%n_vertex)
!
!    call monolis_get_sequence_array_I(perm, nodal_graph_new%n_vertex, 1, 1)
!
!    call monolis_alloc_I_1d(ids, nodal_graph_new%n_vertex)
!
!    ids = nodal_graph_new%vertex_id
!
!    call monolis_qsort_I_2d(ids, perm, 1, nodal_graph_new%n_vertex)
!
!    do i = 1, conn_graph_new%index(conn_graph_new%n_vertex + 1)
!      id = conn_graph_new%item(i)
!      call monolis_bsearch_I(ids, 1, nodal_graph_new%n_vertex, id, idx)
!      if(idx == -1) stop "gedatsi_dlb_get_local_conn 1"
!      conn_graph_new%item(i) = perm(idx)
!    enddo
!  end subroutine gedatsi_dlb_get_local_conn
!
!  !> @ingroup dev_graph_dlb
!  !> var_org から var_new にコピーする際の permtation 配列（-1 は送信してなくなる計算点であり、スキップする）
!  subroutine gedatsu_dlb_get_perm_array(dlb, graph_org, graph_new)
!    implicit none
!    !> [in,out] dlb 構造体
!    type(gedatsu_dlb) :: dlb
!    !> [in] graph 構造体
!    type(gedatsu_graph) :: graph_org
!    !> [in] graph 構造体
!    type(gedatsu_graph) :: graph_new
!    integer(kint) :: i, val, pos
!    integer(kint), allocatable :: gid(:), idx(:)
!
!    dlb%n_vertex_old = graph_org%n_vertex
!    dlb%n_vertex_new = graph_new%n_vertex
!
!    call monolis_alloc_I_1d(dlb%perm, graph_new%n_vertex)
!
!    call monolis_alloc_I_1d(gid, graph_org%n_vertex)
!    call monolis_alloc_I_1d(idx, graph_org%n_vertex)
!
!    gid = graph_org%vertex_id
!    call monolis_get_sequence_array_I(idx, graph_org%n_vertex, 1, 1)
!    call monolis_qsort_I_2d(gid, idx, 1, graph_org%n_vertex)
!
!    do i = 1, graph_new%n_vertex
!      val = graph_new%vertex_id(i)
!      call monolis_bsearch_I(gid, 1, graph_org%n_vertex, val, pos)
!      if(pos == -1)then
!        dlb%perm(i) = -1
!      else
!        dlb%perm(i) = idx(pos)
!      endif
!    enddo
!  end subroutine gedatsu_dlb_get_perm_array

end module mod_gedatsu_dlb_handler
