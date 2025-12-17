!> 動的負荷分散モジュール
module mod_gedatsu_dlb_comm_nodal
  use mod_monolis_utils
  use mod_gedatsu_graph
  use mod_gedatsu_dlb
  use mod_gedatsu_graph_repart
  !use mod_gedatsu_comm
  implicit none

contains

  !> @ingroup group_dlb
  !> 動的負荷分散のための通信テーブル作成（節点グラフ）
  subroutine gedatsu_dlb_get_nodal_graph_comm_table(dlb, graph, COM)
    implicit none
    !> [in] dlb 構造体
    type(gedatsu_dlb), intent(inout) :: dlb
    !> [in] graph 構造体
    type(gedatsu_graph), intent(in) :: graph
    !> [in] COM 構造体
    type(monolis_COM), intent(in) :: COM
    type(gedatsu_update_db), allocatable :: update_db(:)
    integer(kint) :: i, j, in, comm_size, my_rank, n_item, n_vertex
    integer(kint) :: n_recv_overlap, n_overlap_vertex, n_send_overlap
    integer(kint), allocatable :: domain_id_org(:)
    integer(kint), allocatable :: send_n_list(:)
    integer(kint), allocatable :: recv_n_list(:)
    integer(kint), allocatable :: send_gid(:), displs(:), all_overlap_gid(:)

    !# MPI情報の取得
    my_rank = monolis_mpi_get_local_my_rank(COM%comm)
    comm_size = monolis_mpi_get_local_comm_size(COM%comm)

    !# update_dbの初期化
    allocate(update_db(comm_size))

    call gedatsu_dlb_get_domain_id_org(graph, COM, domain_id_org)

    !### 内部節点の送信テーブルセクション
    !# 各領域への送信計算点の情報を取得
    do i = 1, comm_size
      if(i - 1 == my_rank) cycle

      call monolis_alloc_I_1d(update_db(i)%is_send_node, graph%n_vertex)
      call gedatsu_dlb_get_n_move_internal_vertex(graph, &
        update_db(i)%n_send_node, update_db(i)%is_send_node, &
        domain_id_org, my_rank, i - 1)
    enddo

    !# 内部節点のみの送信数を数える
    call monolis_alloc_I_1d(send_n_list, comm_size)
    call monolis_alloc_I_1d(recv_n_list, comm_size)

    do i = 1, comm_size
      if(update_db(i)%n_send_node == 0) cycle
      in = 0
      do j = 1, graph%n_internal_vertex
        if(update_db(i)%is_send_node(j) == 1) in = in + 1
      enddo
      send_n_list(i) = in
    enddo

    recv_n_list = send_n_list
    call monolis_alltoall_I1(comm_size, recv_n_list, COM%comm)

    !# COM_internal構造体の初期化
    call monolis_com_finalize(dlb%COM_internal)

    !# send table の作成(内部節点のみ)
    n_item = 0
    do i = 1, comm_size
      if(send_n_list(i) /= 0)then
        dlb%COM_internal%send_n_neib = dlb%COM_internal%send_n_neib + 1
        n_item = n_item + send_n_list(i)
      endif
    enddo

    if(dlb%COM_internal%send_n_neib == 0)then
      call monolis_palloc_I_1d(dlb%COM_internal%send_neib_pe, 1)
      call monolis_palloc_I_1d(dlb%COM_internal%send_index, 2)
      call monolis_palloc_I_1d(dlb%COM_internal%send_item, 1)
    else
      call monolis_palloc_I_1d(dlb%COM_internal%send_neib_pe, dlb%COM_internal%send_n_neib)
      call monolis_palloc_I_1d(dlb%COM_internal%send_index, dlb%COM_internal%send_n_neib + 1)
      call monolis_palloc_I_1d(dlb%COM_internal%send_item, n_item)
    endif

    in = 0
    do i = 1, comm_size
      if(send_n_list(i) /= 0)then
        in = in + 1
        dlb%COM_internal%send_neib_pe(in) = i - 1
        dlb%COM_internal%send_index(in + 1) = dlb%COM_internal%send_index(in) + send_n_list(i)
      endif
    enddo

    in = 0
    do i = 1, comm_size
      if(update_db(i)%n_send_node == 0) cycle
      do j = 1, graph%n_vertex
        if(update_db(i)%is_send_node(j) == 1)then
          in = in + 1
          dlb%COM_internal%send_item(in) = j
        endif
      enddo
    enddo

    !# 並べ替え用の配列を作成
    call gedatsu_dlb_create_perm_array(dlb, graph, update_db, COM)

    !# recv table の作成(内部節点のみ)
    n_item = 0
    do i = 1, comm_size
      if(recv_n_list(i) /= 0)then
        dlb%COM_internal%recv_n_neib = dlb%COM_internal%recv_n_neib + 1
        n_item = n_item + recv_n_list(i)
      endif
    enddo

    if(dlb%COM_internal%recv_n_neib == 0)then
      call monolis_palloc_I_1d(dlb%COM_internal%recv_neib_pe, 1)
      call monolis_palloc_I_1d(dlb%COM_internal%recv_index, 2)
      call monolis_palloc_I_1d(dlb%COM_internal%recv_item, 1)
    else
      call monolis_palloc_I_1d(dlb%COM_internal%recv_neib_pe, dlb%COM_internal%recv_n_neib)
      call monolis_palloc_I_1d(dlb%COM_internal%recv_index, dlb%COM_internal%recv_n_neib + 1)
      call monolis_palloc_I_1d(dlb%COM_internal%recv_item, n_item)
    endif

    in = 0
    do i = 1, comm_size
      if(recv_n_list(i) /= 0)then
        in = in + 1
        dlb%COM_internal%recv_neib_pe(in) = i - 1
        dlb%COM_internal%recv_index(in + 1) = dlb%COM_internal%recv_index(in) + recv_n_list(i)
      endif
    enddo

    in = maxval(dlb%perm)
    call monolis_get_sequence_array_I(dlb%COM_internal%recv_item, n_item, in + 1, 1)

    dlb%new%n_internal_vertex = in + n_item

    !### オーバーラップ節点の個数確認セクション
    do i = 1, comm_size
      if(i - 1 == my_rank) cycle

      update_db(i)%n_send_node = 0
      update_db(i)%is_send_node = 0
      call gedatsu_dlb_get_n_move_overlap_vertex(graph, &
        update_db(i)%n_send_node, update_db(i)%is_send_node, &
        domain_id_org, my_rank, i - 1)
    enddo

    do i = 1, comm_size
      if(update_db(i)%n_send_node == 0) cycle
      in = 0
      do j = 1, graph%n_internal_vertex
        if(update_db(i)%is_send_node(j) == 1) in = in + 1
      enddo
      send_n_list(i) = in
    enddo

    recv_n_list = send_n_list
    call monolis_alltoall_I1(comm_size, recv_n_list, COM%comm)

    !# 自領域の送信オーバーラップ節点数の合計
    n_send_overlap = sum(send_n_list)

    !# 送信するオーバーラップ節点のグローバルIDを収集
    if(n_send_overlap > 0)then
      call monolis_alloc_I_1d(send_gid, n_send_overlap)
      
      in = 0
      do i = 1, comm_size
        if(send_n_list(i) == 0) cycle
        
        do j = 1, graph%n_vertex
          if(update_db(i)%is_send_node(j) == 1)then
            in = in + 1
            send_gid(in) = graph%vertex_id(j)
          endif
        enddo
      enddo
    else
      call monolis_alloc_I_1d(send_gid, 1)
    endif

    n_recv_overlap = sum(recv_n_list)

    if(n_recv_overlap > 0)then
      call monolis_alloc_I_1d(all_overlap_gid, n_recv_overlap)
      call monolis_alloc_I_1d(displs, comm_size)
      
      displs(1) = 0
      do i = 2, comm_size
        displs(i) = displs(i-1) + recv_n_list(i-1)
      enddo

      call monolis_allgather_V_I(n_send_overlap, send_gid, &
        recv_n_list, displs, all_overlap_gid, COM%comm)

      !# ソートして重複を除去
      call monolis_qsort_I_1d(all_overlap_gid, 1, n_recv_overlap)
      call monolis_get_uniq_array_I(all_overlap_gid, n_recv_overlap, n_overlap_vertex)

    else
      n_overlap_vertex = 0
    endif

    dlb%new%n_vertex = dlb%new%n_internal_vertex + n_overlap_vertex

    call monolis_alloc_I_1d(dlb%new%vertex_id, dlb%new%n_vertex)

    in = 0
    do i = 1, dlb%old%n_vertex
      if(dlb%perm(i) == -1) cycle
      in = in + 1
      j = dlb%perm(i)
      dlb%new%vertex_id(in) = dlb%old%vertex_id(j)
    enddo

    do i = dlb%new%n_internal_vertex + 1, dlb%new%n_vertex
      dlb%new%vertex_id(i) = all_overlap_gid(i - dlb%new%n_internal_vertex)
    enddo

    !# halo 通信の構築
    call monolis_com_get_comm_table_parallel( &
      dlb%new%n_internal_vertex, &
      dlb%new%n_vertex, &
      dlb%new%vertex_id, &
      dlb%COM_overlap)
  end subroutine gedatsu_dlb_get_nodal_graph_comm_table

!  !> @ingroup group_dlb
!  !> 動的負荷分散のためのグラフ構造アップデート
!  subroutine gedatsu_dlb_get_temporary_nodal_graph(dlb, graph_org, graph_tmp, recv_global_id, recv_domain_org, COM)
!    implicit none
!    !> [in] dlb 構造体
!    type(gedatsu_dlb), intent(inout) :: dlb
!    !> [in] graph 構造体
!    type(gedatsu_graph), intent(inout) :: graph_org
!    !> [in] graph 構造体
!    type(gedatsu_graph), intent(inout) :: graph_tmp
!    !> [in] COM 構造体
!    type(monolis_COM), intent(in) :: COM
!    integer(kint) :: n_recv_node, n_recv_edge, n_send_edge
!    integer(kint) :: n_merge_node, n_merge_edge, n_my_edge
!    integer(kint) :: i, j, jS, jE, in, i1, i2, my_rank, id1, id2
!    integer(kint), allocatable :: domain_id_org(:)
!    integer(kint), allocatable :: recv_global_id(:)
!    integer(kint), allocatable :: recv_domain_new(:)
!    integer(kint), allocatable :: recv_domain_org(:)
!    integer(kint), allocatable :: send_edge(:)
!    integer(kint), allocatable :: recv_edge(:)
!    integer(kint), allocatable :: is_merge_node(:)
!    integer(kint), allocatable :: is_merge_edge(:)
!    integer(kint), allocatable :: global_id_tmp(:)
!    integer(kint), allocatable :: recv_global_id_tmp(:)
!    integer(kint), allocatable :: recv_global_id_used(:)
!    integer(kint), allocatable :: my_edge(:,:)
!    integer(kint), allocatable :: ids(:)
!    integer(kint), allocatable :: perm(:)
!
!    my_rank = monolis_mpi_get_local_my_rank(COM%comm)
!
!    !# 計算点の送受信
!    n_recv_node = dlb%COM%recv_index(dlb%COM%recv_n_neib + 1)
!
!    call monolis_alloc_I_1d(recv_global_id,  n_recv_node)
!    call monolis_alloc_I_1d(recv_domain_new, n_recv_node)
!    call monolis_alloc_I_1d(recv_domain_org, n_recv_node)
!
!    call monolis_SendRecv_I(dlb%COM%send_n_neib, dlb%COM%send_neib_pe, &
!       & dlb%COM%recv_n_neib, dlb%COM%recv_neib_pe, &
!       & dlb%COM%send_index, dlb%COM%send_item, &
!       & dlb%COM%recv_index, dlb%COM%recv_item, &
!       & graph_org%vertex_id, recv_global_id, 1, dlb%COM%comm)
!
!    call monolis_SendRecv_I(dlb%COM%send_n_neib, dlb%COM%send_neib_pe, &
!       & dlb%COM%recv_n_neib, dlb%COM%recv_neib_pe, &
!       & dlb%COM%send_index, dlb%COM%send_item, &
!       & dlb%COM%recv_index, dlb%COM%recv_item, &
!       & graph_org%vertex_domain_id, recv_domain_new, 1, dlb%COM%comm)
!
!    call gedatsu_dlb_get_domain_id_org(graph_org, COM, domain_id_org)
!
!    call monolis_SendRecv_I(dlb%COM%send_n_neib, dlb%COM%send_neib_pe, &
!       & dlb%COM%recv_n_neib, dlb%COM%recv_neib_pe, &
!       & dlb%COM%send_index, dlb%COM%send_item, &
!       & dlb%COM%recv_index, dlb%COM%recv_item, &
!       & domain_id_org, recv_domain_org, 1, dlb%COM%comm)
!
!    !# 検索用配列の作成
!    call monolis_alloc_I_1d(global_id_tmp, graph_org%n_vertex)
!    global_id_tmp = graph_org%vertex_id
!    call monolis_qsort_I_1d(global_id_tmp, 1, graph_org%n_vertex)
!
!    call monolis_alloc_I_1d(recv_global_id_used, n_recv_node)
!    call monolis_alloc_I_1d(recv_global_id_tmp, n_recv_node)
!    recv_global_id_tmp = recv_global_id
!    call monolis_qsort_I_1d(recv_global_id_tmp, 1, n_recv_node)
!
!    !# 計算点のマージ（自領域 + 受信領域）
!    call monolis_alloc_I_1d(is_merge_node, n_recv_node)
!    n_merge_node = 0
!    do i = 1, n_recv_node
!      in = recv_global_id(i)
!      call monolis_bsearch_I(global_id_tmp, 1, graph_org%n_vertex, in, id1)
!      call monolis_bsearch_I(recv_global_id_tmp, 1, n_recv_node, in, id2)
!      recv_global_id_used(id2) = recv_global_id_used(id2) + 1
!      if(id1 == -1 .and. recv_global_id_used(id2) == 1)then
!        is_merge_node(i) = 1
!        n_merge_node = n_merge_node + 1
!      endif
!    enddo
!
!    !# アップデートされたグラフの作成
!    call gedatsu_graph_set_n_vertex(graph_tmp, graph_org%n_vertex + n_merge_node)
!
!    do i = 1, graph_org%n_vertex
!      graph_tmp%vertex_id(i) = graph_org%vertex_id(i)
!      graph_tmp%vertex_domain_id(i) = dlb%domain_id_new(i)
!    enddo
!
!    in = graph_org%n_vertex
!    do i = 1, n_recv_node
!      if(is_merge_node(i) == 1)then
!        in = in + 1
!        graph_tmp%vertex_id(in) = recv_global_id(i)
!        graph_tmp%vertex_domain_id(in) = recv_domain_new(i)
!      endif
!    enddo
!
!    n_my_edge = n_send_edge + n_merge_edge
!    call monolis_alloc_I_2d(my_edge, 2,n_my_edge)
!
!    do i = 1, n_send_edge
!      my_edge(1,i) = send_edge(2*i-1)
!      my_edge(2,i) = send_edge(2*i  )
!    enddo
!
!    in = n_send_edge
!    do i = 1, n_recv_edge
!      if(is_merge_edge(i) == 1)then
!        in = in + 1
!        my_edge(1,in) = recv_edge(2*i-1)
!        my_edge(2,in) = recv_edge(2*i  )
!      endif
!    enddo
!
!    call monolis_alloc_I_1d(ids, graph_tmp%n_vertex)
!
!    call monolis_alloc_I_1d(perm, graph_tmp%n_vertex)
!
!    call monolis_get_sequence_array_I(perm, graph_tmp%n_vertex, 1, 1)
!
!    ids = graph_tmp%vertex_id
!
!    call monolis_qsort_I_2d(ids, perm, 1, graph_tmp%n_vertex)
!
!    do i = 1, n_my_edge
!      call monolis_bsearch_I(ids, 1, graph_tmp%n_vertex, my_edge(1,i), in)
!      my_edge(1,i) = perm(in)
!      call monolis_bsearch_I(ids, 1, graph_tmp%n_vertex, my_edge(2,i), in)
!      my_edge(2,i) = perm(in)
!    enddo
!
!    call gedatsu_graph_set_edge(graph_tmp, n_my_edge, my_edge, .true.)
!  end subroutine gedatsu_dlb_get_temporary_nodal_graph
!
!  !> @ingroup group_dlb
!  !> 更新後のグラフの取得
!  subroutine gedatsu_dlb_get_new_nodal_graph(graph_tmp, graph_new, COM)
!    implicit none
!    !> [in] graph 構造体
!    type(gedatsu_graph), intent(inout) :: graph_tmp
!    !> [in] graph 構造体
!    type(gedatsu_graph), intent(inout) :: graph_new
!    !> [in] COM 構造体
!    type(monolis_COM), intent(in) :: COM
!    integer(kint) :: my_rank, n_vertex, n_edge, i
!    integer(kint), allocatable :: perm(:), iperm(:), ids(:)
!    integer(kint), allocatable :: OVL_vertex_id(:)
!    integer(kint), allocatable :: edge(:,:)
!
!    my_rank = monolis_mpi_get_local_my_rank(COM%comm)
!
!    !> internal region
!    call gedatsu_graph_get_n_vertex_in_internal_region(graph_tmp, my_rank, n_vertex)
!
!    if(n_vertex == 0) call monolis_std_warning_string("gedatsu_get_parted_graph_main")
!    if(n_vertex == 0) call monolis_std_warning_string("n_vertex equals zero")
!
!    graph_new%n_internal_vertex = n_vertex
!
!    call gedatsu_graph_set_n_vertex(graph_new, n_vertex)
!
!    call gedatsu_graph_get_n_edge_in_internal_region(graph_tmp, my_rank, n_edge)
!
!    call gedatsu_graph_get_vertex_id_in_internal_region(graph_tmp, my_rank, graph_new%vertex_id)
!
!    if(n_edge == 0) return
!
!    call monolis_alloc_I_1d(ids, graph_new%n_vertex)
!    call monolis_alloc_I_1d(perm, graph_new%n_vertex)
!    call monolis_alloc_I_1d(iperm, graph_new%n_vertex)
!
!    call monolis_get_sequence_array_I(perm, graph_new%n_vertex, 1, 1)
!    ids = graph_new%vertex_id
!    call monolis_qsort_I_2d(ids, perm, 1, graph_new%n_internal_vertex)
!
!    do i = 1, graph_new%n_vertex
!      iperm(perm(i)) = i
!    enddo
!
!    call monolis_alloc_I_2d(edge, 2, n_edge)
!
!    call gedatsu_graph_get_edge_in_internal_region(graph_tmp, my_rank, edge)
!
!    do i = 1, n_edge
!      edge(1,i) = iperm(edge(1,i))
!      edge(2,i) = iperm(edge(2,i))
!    enddo
!
!    call gedatsu_graph_set_edge(graph_new, n_edge, edge, .true.)
!
!    !> overlap region
!    call gedatsu_graph_get_n_vertex_in_overlap_region(graph_tmp, my_rank, n_vertex)
!
!    if(n_vertex == 0) return
!
!    call gedatsu_graph_get_n_edge_in_overlap_region(graph_tmp, my_rank, n_edge)
!
!    call monolis_alloc_I_1d(OVL_vertex_id, n_vertex)
!
!    call gedatsu_graph_get_vertex_id_in_overlap_region(graph_tmp, my_rank, OVL_vertex_id)
!
!    call gedatsu_graph_add_n_vertex_with_vertex_id(graph_new, n_vertex, OVL_vertex_id)
!
!    if(n_edge == 0) return
!
!    call monolis_dealloc_I_1d(perm)
!    call monolis_dealloc_I_1d(iperm)
!    call monolis_alloc_I_1d(perm, graph_new%n_vertex)
!    call monolis_alloc_I_1d(iperm, graph_new%n_vertex)
!    call monolis_get_sequence_array_I(perm, graph_new%n_vertex, 1, 1)
!    call monolis_qsort_I_2d(graph_new%vertex_id, perm, 1, graph_new%n_internal_vertex)
!    call monolis_qsort_I_2d(graph_new%vertex_id, perm, graph_new%n_internal_vertex + 1, graph_new%n_vertex)
!
!    do i = 1, graph_new%n_vertex
!      iperm(perm(i)) = i
!    enddo
!
!    call monolis_dealloc_I_2d(edge)
!    call monolis_alloc_I_2d(edge, 2, n_edge)
!
!    call gedatsu_graph_get_edge_in_overlap_region(graph_tmp, my_rank, edge)
!
!    do i = 1, n_edge
!      edge(1,i) = iperm(edge(1,i))
!      edge(2,i) = iperm(edge(2,i))
!    enddo
!
!    call gedatsu_graph_add_edge(graph_new, n_edge, edge, .true.)
!  end subroutine gedatsu_dlb_get_new_nodal_graph
!
!  !> @ingroup group_dlb
!  !> 更新後のグラフの取得
!  subroutine gedatsu_dlb_get_nodal_graph_comm_table_modify(dlb, graph_new, recv_global_id, recv_domain_org, COM)
!    implicit none
!    !> [in] dlb 構造体
!    type(gedatsu_dlb), intent(inout) :: dlb
!    !> [in] graph 構造体
!    type(gedatsu_graph), intent(inout) :: graph_new
!    !> [in] recv 計算点のグローバル id
!    integer(kint) :: recv_global_id(:)
!    !> [in] recv 計算点の領域番号
!    integer(kint) :: recv_domain_org(:)
!    !> [in] COM 構造体
!    type(monolis_COM), intent(in) :: COM
!    integer(kint) :: i, n_recv_node, id, pos, my_rank
!    integer(kint), allocatable :: ids(:), perm(:)
!
!    my_rank = monolis_mpi_get_local_my_rank(COM%comm)
!
!    n_recv_node = dlb%COM%recv_index(dlb%COM%recv_n_neib + 1)
!
!    call monolis_alloc_I_1d(ids, graph_new%n_vertex)
!
!    call monolis_alloc_I_1d(perm, graph_new%n_vertex)
!
!    call monolis_get_sequence_array_I(perm, graph_new%n_vertex, 1, 1)
!
!    ids = graph_new%vertex_id
!
!    call monolis_qsort_I_2d(ids, perm, 1, graph_new%n_vertex)
!
!    do i = 1, n_recv_node
!      id = recv_global_id(i)
!      call monolis_bsearch_I(ids, 1, graph_new%n_vertex, id, pos)
!
!      if(pos == -1 .or. recv_domain_org(i) == my_rank)then
!        dlb%COM%recv_item(i) = -1
!      else
!        dlb%COM%recv_item(i) = perm(pos)
!      endif
!    enddo
!  end subroutine gedatsu_dlb_get_nodal_graph_comm_table_modify

!  !> @ingroup group_dlb
!  !> オーバーラップ計算点を含む、送信するエッジ数の取得
!  subroutine gedatsu_dlb_get_n_move_edge(graph, n_move_edge, is_move_node, is_move)
!    implicit none
!    !> [in] graph 構造体
!    type(gedatsu_graph), intent(in) :: graph
!    !> [in] オーバーラップ計算点を含む通信するエッジ数
!    integer(kint) :: n_move_edge
!    !> [in] オーバーラップ計算点を含む通信する節点のフラグ
!    integer(kint) :: is_move_node(:)
!    !> [in] オーバーラップ計算点を含む通信するエッジのフラグ
!    integer(kint) :: is_move(:)
!    integer(kint) :: i, j, jS, jE, jn
!
!    do i = 1, graph%n_vertex
!      jS = graph%index(i) + 1
!      jE = graph%index(i + 1)
!      do j = jS, jE
!        jn = graph%item(j)
!        if(is_move_node(i) == 1 .and. is_move_node(jn) == 1)then
!          is_move(j) = 1
!        endif
!      enddo
!    enddo
!
!    n_move_edge = 0
!    do i = 1, graph%index(graph%n_vertex + 1)
!      if(is_move(i) == 1) n_move_edge = n_move_edge + 1
!    enddo
!  end subroutine gedatsu_dlb_get_n_move_edge

  !> @ingroup group_dlb
  !> 元の領域番号の取得
  subroutine gedatsu_dlb_get_domain_id_org(graph, COM, domain_id_org)
    implicit none
    !> [in] graph 構造体
    type(gedatsu_graph), intent(in) :: graph
    !> [in] COM 構造体
    type(monolis_COM), intent(in) :: COM
    !> [out] 元の領域番号
    integer(kint), allocatable, intent(out) :: domain_id_org(:)
    integer(kint) :: my_rank
    real(kdouble) :: tcomm

    call monolis_alloc_I_1d(domain_id_org, graph%n_vertex)

    my_rank = monolis_mpi_get_local_my_rank(COM%comm)

    domain_id_org = my_rank

    call monolis_mpi_update_I(COM, 1, domain_id_org, tcomm)
  end subroutine gedatsu_dlb_get_domain_id_org

  !> @ingroup group_dlb
  !> 内部計算点のうち、送信する計算点数の取得
  subroutine gedatsu_dlb_get_n_move_internal_vertex(graph, n_move_vertex, is_move, domain_id_org, my_rank, did)
    implicit none
    !> [in] graph 構造体
    type(gedatsu_graph), intent(in) :: graph
    !> [out] 送信する計算点数
    integer(kint), intent(out) :: n_move_vertex
    !> [out] 計算点のフラグ
    integer(kint), intent(inout) :: is_move(:)
    !> [in] 元の領域番号
    integer(kint), intent(in) :: domain_id_org(:)
    !> [in] 領域番号
    integer(kint), intent(in) :: my_rank
    integer(kint), intent(in) :: did
    integer(kint) :: i, j, jS, jE, jn
    integer(kint), allocatable :: is_internal(:)

    !# 内部節点として送信する計算点を判定
    call monolis_alloc_I_1d(is_internal, graph%n_vertex)

    do i = 1, graph%n_vertex
      if(domain_id_org(i) == my_rank .and. graph%vertex_domain_id(i) == did)then
        is_internal(i) = 1
        is_move(i) = 1
      endif
    enddo

    n_move_vertex = 0
    do i = 1, graph%n_vertex
      if(is_move(i) == 1) n_move_vertex = n_move_vertex + 1
    enddo
  end subroutine gedatsu_dlb_get_n_move_internal_vertex

  !> @ingroup group_dlb
  !> 内部計算点のうち、送信する計算点数の取得
  subroutine gedatsu_dlb_get_n_move_overlap_vertex(graph, n_move_vertex, is_move, domain_id_org, my_rank, did)
    implicit none
    !> [in] graph 構造体
    type(gedatsu_graph), intent(in) :: graph
    !> [out] 送信する計算点数
    integer(kint), intent(out) :: n_move_vertex
    !> [out] 計算点のフラグ
    integer(kint), intent(inout) :: is_move(:)
    !> [in] 元の領域番号
    integer(kint), intent(in) :: domain_id_org(:)
    !> [in] 領域番号
    integer(kint), intent(in) :: my_rank
    integer(kint), intent(in) :: did
    integer(kint) :: i, j, jS, jE, jn
    integer(kint), allocatable :: is_internal(:)

    !# 内部節点として送信する計算点を判定
    call monolis_alloc_I_1d(is_internal, graph%n_vertex)

    do i = 1, graph%n_vertex
      if(domain_id_org(i) == my_rank .and. graph%vertex_domain_id(i) == did)then
        is_internal(i) = 1
      endif
    enddo

    !# オーバーラップ節点として送信する計算点を判定(ワンホップ隣接)
    do i = 1, graph%n_vertex
      if(is_internal(i) == 0) cycle

      jS = graph%index(i) + 1
      jE = graph%index(i + 1)
      do j = jS, jE
        jn = graph%item(j)
        if(domain_id_org(jn) == my_rank)then
          is_move(jn) = 1
        endif
      enddo
    enddo

    n_move_vertex = 0
    do i = 1, graph%n_vertex
      if(is_move(i) == 1) n_move_vertex = n_move_vertex + 1
    enddo
  end subroutine gedatsu_dlb_get_n_move_overlap_vertex

  !> @ingroup group_dlb
  !> データを送ることでなくなった成分を詰めるための並べ替え配列の作成
  subroutine gedatsu_dlb_create_perm_array(dlb, graph, update_db, COM)
    implicit none
    !> [inout] dlb 構造体
    type(gedatsu_dlb), intent(inout) :: dlb
    !> [in] graph 構造体
    type(gedatsu_graph), intent(in) :: graph
    !> [in] データベース 構造体
    type(gedatsu_update_db), intent(in) :: update_db(:)
    !> [in] COM 構造体
    type(monolis_COM), intent(in) :: COM
    integer(kint) :: i, j, in_internal, comm_size
    integer(kint), allocatable :: is_send(:)

    comm_size = monolis_mpi_get_local_comm_size(COM%comm)

    !# 送信する全ての計算点を判定
    call monolis_alloc_I_1d(is_send, graph%n_vertex)

    do i = 1, comm_size
      if(update_db(i)%n_send_node == 0) cycle
      do j = 1, graph%n_vertex
        if(update_db(i)%is_send_node(j) == 1)then
          is_send(j) = 1
        endif
      enddo
    enddo

    !# perm 配列の作成: 内部節点を先に、オーバーラップ節点を後に配置
    call monolis_alloc_I_1d(dlb%perm, graph%n_vertex)
    dlb%perm = -1

    in_internal = 0

    !# 残る内部節点の番号を付与
    do i = 1, graph%n_internal_vertex
      if(is_send(i) == 0)then
        in_internal = in_internal + 1
        dlb%perm(i) = in_internal
      endif
    enddo
  end subroutine gedatsu_dlb_create_perm_array
end module mod_gedatsu_dlb_comm_nodal

