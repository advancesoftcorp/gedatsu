!> 動的負荷分散モジュール
module mod_gedatsu_dlb_comm_conn
  use mod_monolis_utils
  use mod_gedatsu_graph
  use mod_gedatsu_dlb
  use mod_gedatsu_dlb_comm_nodal
  use mod_gedatsu_graph_repart
  implicit none

contains

  !> @ingroup group_dlb
  !> 動的負荷分散のための通信テーブル作成（付随グラフ）
  subroutine gedatsu_dlb_get_conn_graph_comm_table(dlb_node, dlb_conn, graph, COM)
    implicit none
    !> [in] dlb 構造体
    type(gedatsu_dlb), intent(in) :: dlb_node
    !> [in] dlb 構造体
    type(gedatsu_dlb), intent(out) :: dlb_conn
    !> [in] graph 構造体
    type(gedatsu_graph), intent(in) :: graph
    !> [in] COM 構造体
    type(monolis_COM), intent(in) :: COM
    type(gedatsu_update_db), allocatable :: update_db(:)
    integer(kint) :: i, j, in, n_item, comm_size, my_rank
    !integer(kint) :: n_node
    integer(kint), allocatable :: is_send_nodal_vertex(:)
    integer(kint), allocatable :: domain_id_org(:)
    integer(kint), allocatable :: send_n_list(:)
    integer(kint), allocatable :: recv_n_list(:)
    !logical, allocatable :: internal_list(:)

    !# 送信計算点の情報取得
    my_rank = monolis_mpi_get_local_my_rank(COM%comm)
    comm_size = monolis_mpi_get_local_comm_size(COM%comm)

    allocate(update_db(comm_size))

    !n_node = maxval(graph%item)
    !call monolis_alloc_L_1d(internal_list, n_node)
    !call monolis_get_bool_list_of_internal_connetivity( &
    !  COM, n_node, graph%n_vertex, graph%index, graph%item, internal_list)

    call gedatsu_dlb_get_domain_id_org(dlb_node%old%n_vertex, COM, domain_id_org)

    call monolis_alloc_I_1d(is_send_nodal_vertex, dlb_node%old%n_vertex)

    do i = 1, comm_size
      if(my_rank == i - 1) cycle

      !# 各領域番号に送る要素数を格納
      call gedatsu_dlb_get_n_move_internal_vertex_by_dlb( &
        dlb_node, is_send_nodal_vertex, i - 1)

      call monolis_alloc_I_1d(update_db(i)%is_send_node, graph%n_vertex)
      call gedatsu_dlb_get_n_move_connectivity(graph, is_send_nodal_vertex, &
        update_db(i)%n_send_node, update_db(i)%is_send_node)
    enddo

    !# 送信計算要素の全体の送信個数取得
    call monolis_alloc_I_1d(send_n_list, comm_size)
    call monolis_alloc_I_1d(recv_n_list, comm_size)

    do i = 1, comm_size
      send_n_list(i) = update_db(i)%n_send_node
    enddo

    recv_n_list = send_n_list
    call monolis_alltoall_I1(comm_size, recv_n_list, COM%comm)

!write(*,*)"send_n_list", send_n_list
!write(*,*)"recv_n_list", recv_n_list

    !# COM_internal構造体の初期化
    call monolis_com_finalize(dlb_conn%COM_internal)

    !# send table の作成（代表要素のみ）
    n_item = 0
    do i = 1, comm_size
      if(send_n_list(i) /= 0)then
        dlb_conn%COM_internal%send_n_neib = dlb_conn%COM_internal%send_n_neib + 1
        n_item = n_item + send_n_list(i)
      endif
    enddo

    if(dlb_conn%COM_internal%send_n_neib == 0)then
      call monolis_palloc_I_1d(dlb_conn%COM_internal%send_neib_pe, 1)
      call monolis_palloc_I_1d(dlb_conn%COM_internal%send_index, 2)
      call monolis_palloc_I_1d(dlb_conn%COM_internal%send_item, 1)
    else
      call monolis_palloc_I_1d(dlb_conn%COM_internal%send_neib_pe, dlb_conn%COM_internal%send_n_neib)
      call monolis_palloc_I_1d(dlb_conn%COM_internal%send_index, dlb_conn%COM_internal%send_n_neib + 1)
      call monolis_palloc_I_1d(dlb_conn%COM_internal%send_item, n_item)
    endif

    in = 0
    do i = 1, comm_size
      if(send_n_list(i) /= 0)then
        in = in + 1
        dlb_conn%COM_internal%send_neib_pe(in) = i - 1
        dlb_conn%COM_internal%send_index(in + 1) = dlb_conn%COM_internal%send_index(in) + send_n_list(i)
      endif
    enddo

    in = 0
    do i = 1, comm_size
      if(update_db(i)%n_send_node == 0) cycle
      do j = 1, graph%n_vertex
        if(update_db(i)%is_send_node(j) == 1)then
          in = in + 1
          dlb_conn%COM_internal%send_item(in) = j
        endif
      enddo
    enddo

    call monolis_alloc_I_1d(dlb_conn%old%vertex_id, dlb_conn%old%n_vertex)

    dlb_conn%old%vertex_id = graph%vertex_id

    !# 送信側の並べ替え用の配列を作成
    call gedatsu_dlb_create_perm_array_conn(dlb_conn, graph, update_db, COM)

    !# recv table の作成(内部要素のみ)
    n_item = 0
    do i = 1, comm_size
      if(recv_n_list(i) /= 0)then
        dlb_conn%COM_internal%recv_n_neib = dlb_conn%COM_internal%recv_n_neib + 1
        n_item = n_item + recv_n_list(i)
      endif
    enddo

    if(dlb_conn%COM_internal%recv_n_neib == 0)then
      call monolis_palloc_I_1d(dlb_conn%COM_internal%recv_neib_pe, 1)
      call monolis_palloc_I_1d(dlb_conn%COM_internal%recv_index, 2)
      call monolis_palloc_I_1d(dlb_conn%COM_internal%recv_item, 1)
    else
      call monolis_palloc_I_1d(dlb_conn%COM_internal%recv_neib_pe, dlb_conn%COM_internal%recv_n_neib)
      call monolis_palloc_I_1d(dlb_conn%COM_internal%recv_index, dlb_conn%COM_internal%recv_n_neib + 1)
      call monolis_palloc_I_1d(dlb_conn%COM_internal%recv_item, n_item)
    endif

    in = 0
    do i = 1, comm_size
      if(recv_n_list(i) /= 0)then
        in = in + 1
        dlb_conn%COM_internal%recv_neib_pe(in) = i - 1
        dlb_conn%COM_internal%recv_index(in + 1) = dlb_conn%COM_internal%recv_index(in) + recv_n_list(i)
      endif
    enddo

    in = maxval(dlb_conn%perm)
    call monolis_get_sequence_array_I(dlb_conn%COM_internal%recv_item, n_item, in + 1, 1)

    dlb_conn%new%n_internal_vertex = in + n_item
    dlb_conn%new%n_vertex = in + n_item

    call monolis_alloc_I_1d(dlb_conn%new%vertex_id, dlb_conn%new%n_vertex)
  end subroutine gedatsu_dlb_get_conn_graph_comm_table

  !> @ingroup group_dlb
  !> データ送信で自領域からなくなった成分を詰めるための並べ替え配列の作成
  subroutine gedatsu_dlb_create_perm_array_conn(dlb, graph, update_db, COM)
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

!write(*,*)"is_send conn", is_send

    in_internal = 0

    !# 残る内部節点の番号を付与
    do i = 1, graph%n_vertex
      if(is_send(i) == 0)then
        in_internal = in_internal + 1
        dlb%perm(i) = in_internal
      endif
    enddo

!write(*,*)"graph%n_internal_vertex conn", graph%n_internal_vertex
!write(*,*)"in_internal conn", in_internal
!write(*,*)"dlb%perm conn", dlb%perm
  end subroutine gedatsu_dlb_create_perm_array_conn

  subroutine gedatsu_dlb_get_n_move_internal_vertex_by_dlb(dlb, is_send, rank)
    implicit none
    !> [in] dlb 構造体
    type(gedatsu_dlb), intent(in) :: dlb
    !> [inout] dlb 構造体
    integer(kint) :: is_send(:)
    integer(kint) :: rank
    integer(kint) :: i, in, j, jS, jE

    do i = 1, dlb%COM_internal%send_n_neib
      in = dlb%COM_internal%send_neib_pe(i)
      if(in /= rank) cycle
      jS = dlb%COM_internal%send_index(i) + 1
      jE = dlb%COM_internal%send_index(i + 1)
      do j = jS, jE
        in = dlb%COM_internal%send_item(j)
        is_send(in) = 1
      enddo
    enddo
  end subroutine gedatsu_dlb_get_n_move_internal_vertex_by_dlb

  !> @ingroup group_dlb
  !> 負荷分散：付随グラフ情報のアップデート（配列のメモリ再確保）
  subroutine gedatsu_dlb_update_conn_graph_main(dlb_node, dlb_conn, graph_org, graph_new, COM)
    implicit none
    !> [in] dlb 構造体
    type(gedatsu_dlb) :: dlb_node
    !> [in] dlb 構造体
    type(gedatsu_dlb) :: dlb_conn
    !> [in,out] graph 構造体
    type(gedatsu_graph) :: graph_org
    !> [in,out] graph 構造体
    type(gedatsu_graph) :: graph_new
    !> graph 構造体
    type(gedatsu_graph) :: graph_tmp
    !> [in] COM 構造体
    type(monolis_COM), intent(in) :: COM
    integer(kint) :: i, j, jS, jE, in, jn, lid, n_remain, n_recv, n_send
    integer(kint) :: n_send_edge, n_recv_edge, n_total_edge
    integer(kint), allocatable :: send_conn_gid(:)
    integer(kint), allocatable :: recv_conn_gid(:)
    integer(kint), allocatable :: send_edge_index(:)
    integer(kint), allocatable :: recv_edge_index(:)
    integer(kint), allocatable :: send_edge_item(:)
    integer(kint), allocatable :: recv_edge_item(:)
    integer(kint), allocatable :: send_item_dummy(:)
    integer(kint), allocatable :: recv_item_dummy(:)
    integer(kint), allocatable :: send_n_edge_per_elem(:)
    integer(kint), allocatable :: recv_n_edge_per_elem(:)

    !# (1) perm 配列から、自領域に残る要素を graph_org からカウント
    n_remain = 0
    do i = 1, graph_org%n_vertex
      if(dlb_conn%perm(i) /= -1) n_remain = n_remain + 1
    enddo
    
!write(*,*)"n_remain", n_remain
!write(*,*)dlb_conn%perm

    n_total_edge = 0
    do i = 1, graph_org%n_vertex
      if(dlb_conn%perm(i) /= -1)then
        n_total_edge = n_total_edge + (graph_org%index(i + 1) - graph_org%index(i))
      endif
    enddo

    !# (2) dlb_conn%COM_internal の通信テーブルで、要素を送信し、受信した要素情報を graph_tmp に格納（グローバル節点番号）
    !# 送信データの準備
    n_send = dlb_conn%COM_internal%send_index(dlb_conn%COM_internal%send_n_neib + 1)
    call monolis_alloc_I_1d(send_conn_gid, n_send)

    !# 送信する要素のグローバルIDを収集
    do i = 1, n_send
      in = dlb_conn%COM_internal%send_item(i)
      send_conn_gid(i) = graph_org%vertex_id(in)
    enddo

    !# 送信するエッジ情報の準備
    n_send_edge = 0
    do i = 1, n_send
      in = dlb_conn%COM_internal%send_item(i)
      n_send_edge = n_send_edge + (graph_org%index(in + 1) - graph_org%index(in))
    enddo
    
    call monolis_alloc_I_1d(send_edge_index, n_send + 1)
    call monolis_alloc_I_1d(send_edge_item, n_send_edge)
    
    send_edge_index(1) = 0
    jn = 0
    do i = 1, n_send
      in = dlb_conn%COM_internal%send_item(i)
      jS = graph_org%index(in) + 1
      jE = graph_org%index(in + 1)
      
      do j = jS, jE
        jn = jn + 1
        lid = graph_org%item(j)
        send_edge_item(jn) = dlb_node%gid(lid)
      enddo
      send_edge_index(i + 1) = jn
    enddo
    
    !# 受信データの準備
    n_recv = dlb_conn%COM_internal%recv_index(dlb_conn%COM_internal%recv_n_neib + 1)
    call monolis_alloc_I_1d(recv_conn_gid, n_recv)
    
    !# ダミーの send_item と recv_item を作成（1から連番）
    call monolis_alloc_I_1d(send_item_dummy, n_send)
    call monolis_alloc_I_1d(recv_item_dummy, n_recv)
    call monolis_get_sequence_array_I(send_item_dummy, n_send, 1, 1)
    call monolis_get_sequence_array_I(recv_item_dummy, n_recv, 1, 1)
        
    !# 要素のグローバルIDを受信
    call monolis_SendRecv_I(dlb_conn%COM_internal%send_n_neib, dlb_conn%COM_internal%send_neib_pe, &
      dlb_conn%COM_internal%recv_n_neib, dlb_conn%COM_internal%recv_neib_pe, &
      dlb_conn%COM_internal%send_index, send_item_dummy, &
      dlb_conn%COM_internal%recv_index, recv_item_dummy, &
      send_conn_gid, recv_conn_gid, 1, COM%comm)
    
    !# 各要素のエッジ数（節点数）を計算して配列に格納
    call monolis_alloc_I_1d(send_n_edge_per_elem, n_send)
    call monolis_alloc_I_1d(recv_n_edge_per_elem, n_recv)
    
    do i = 1, n_send
      send_n_edge_per_elem(i) = send_edge_index(i + 1) - send_edge_index(i)
    enddo
    
    !# 各要素のエッジ数情報を送信
    call monolis_SendRecv_I(dlb_conn%COM_internal%send_n_neib, dlb_conn%COM_internal%send_neib_pe, &
      dlb_conn%COM_internal%recv_n_neib, dlb_conn%COM_internal%recv_neib_pe, &
      dlb_conn%COM_internal%send_index, send_item_dummy, &
      dlb_conn%COM_internal%recv_index, recv_item_dummy, &
      send_n_edge_per_elem, recv_n_edge_per_elem, 1, COM%comm)
    
    !# 受信側のindex配列を構築
    call monolis_alloc_I_1d(recv_edge_index, n_recv + 1)
    recv_edge_index(1) = 0
    do i = 1, n_recv
      recv_edge_index(i + 1) = recv_edge_index(i) + recv_n_edge_per_elem(i)
    enddo
    
    !# 受信するエッジの総数を計算
    n_recv_edge = recv_edge_index(n_recv + 1)
    
    !# エッジの item 配列を受信（可変長）
    call monolis_alloc_I_1d(recv_edge_item, n_recv_edge)
    call monolis_SendRecv_V_I(dlb_conn%COM_internal%send_n_neib, dlb_conn%COM_internal%send_neib_pe, &
      dlb_conn%COM_internal%recv_n_neib, dlb_conn%COM_internal%recv_neib_pe, &
      dlb_conn%COM_internal%send_index, send_item_dummy, &
      dlb_conn%COM_internal%recv_index, recv_item_dummy, &
      send_edge_item, recv_edge_item, send_edge_index, recv_edge_index, COM%comm)
    
    !# graph_tmp に受信データを格納
    graph_tmp%n_vertex = n_recv
    call monolis_alloc_I_1d(graph_tmp%vertex_id, n_recv)
    call monolis_alloc_I_1d(graph_tmp%index, n_recv + 1)
    call monolis_alloc_I_1d(graph_tmp%item, n_recv_edge)

    graph_tmp%vertex_id = recv_conn_gid
    graph_tmp%index = recv_edge_index
    graph_tmp%item = recv_edge_item

    !# (3) graph_new に graph_tmp を足す（グローバル節点番号）
    graph_new%n_vertex = n_remain + n_recv
    n_total_edge = n_total_edge + n_recv_edge

!write(*,*)"graph_new%n_vertex", graph_new%n_vertex, n_remain, n_recv
!write(*,*)"n_total_edge", n_total_edge, n_recv_edge

    call monolis_alloc_I_1d(graph_new%vertex_id, graph_new%n_vertex)
    call monolis_alloc_I_1d(graph_new%index, graph_new%n_vertex + 1)
    call monolis_alloc_I_1d(graph_new%item, n_total_edge)
    
    !# 残る要素をコピー
    in = 0
    jn = 0
    graph_new%index(1) = 0
    do i = 1, graph_org%n_vertex
      if(dlb_conn%perm(i) == -1) cycle
      in = in + 1
      graph_new%vertex_id(in) = graph_org%vertex_id(i)
      
      jS = graph_org%index(i) + 1
      jE = graph_org%index(i + 1)
      do j = jS, jE
        jn = jn + 1
        lid = graph_org%item(j)
        graph_new%item(jn) = dlb_node%gid(lid)
      enddo
      graph_new%index(in + 1) = jn
    enddo
    
    !# 受信した要素を追加
    do i = 1, n_recv
      in = in + 1
      graph_new%vertex_id(in) = graph_tmp%vertex_id(i)
      
      jS = graph_tmp%index(i) + 1
      jE = graph_tmp%index(i + 1)
      do j = jS, jE
        jn = jn + 1
        graph_new%item(jn) = graph_tmp%item(j)
      enddo
      graph_new%index(in + 1) = jn
    enddo

!write(*,*)"graph_new%index", graph_new%index
!write(*,*)"graph_new%item", graph_new%item

    !# (4) graph_new の item をグローバル節点番号からローカル節点番号に変換
    call gedatsu_dlb_convert_conn_gid_to_lid(dlb_node, graph_new)
  end subroutine gedatsu_dlb_update_conn_graph_main

  !> @ingroup group_dlb
  !> 付随グラフのitem配列をグローバルIDからローカルIDに変換
  subroutine gedatsu_dlb_convert_conn_gid_to_lid(dlb_node, graph)
    implicit none
    !> [in] dlb_node 構造体
    type(gedatsu_dlb), intent(in) :: dlb_node
    !> [inout] graph 構造体
    type(gedatsu_graph), intent(inout) :: graph
    integer(kint) :: i, j, jS, jE, gid, lid
    integer(kint), allocatable :: sorted_gid(:)
    integer(kint), allocatable :: perm(:)

    !# 節点のグローバルIDをソートして検索用配列を作成
    call monolis_alloc_I_1d(sorted_gid, dlb_node%new%n_vertex)
    call monolis_alloc_I_1d(perm, dlb_node%new%n_vertex)

!write(*,*)"dlb_node%new%vertex_id", dlb_node%new%vertex_id

    sorted_gid = dlb_node%new%vertex_id
    call monolis_get_sequence_array_I(perm, dlb_node%new%n_vertex, 1, 1)
    call monolis_qsort_I_2d(sorted_gid, perm, 1, dlb_node%new%n_vertex)

!write(*,*)"graph%item", graph%item
!write(*,*)"sorted_gid", sorted_gid
!write(*,*)"perm", perm

    !# 付随グラフの各エッジについてグローバルIDをローカルIDに変換
    do i = 1, graph%n_vertex
      jS = graph%index(i) + 1
      jE = graph%index(i + 1)
      
      do j = jS, jE
        gid = graph%item(j)
        
        !# バイナリサーチでグローバルIDに対応するローカルIDを検索
        call monolis_bsearch_I(sorted_gid, 1, dlb_node%new%n_vertex, gid, lid)
        
        if(lid /= -1)then
          graph%item(j) = perm(lid)
        else
          write(*,*) "ERROR: gedatsu_dlb_convert_conn_gid_to_lid"
          write(*,*) "Global ID not found:", gid
          stop
        endif
      enddo
    enddo
  end subroutine gedatsu_dlb_convert_conn_gid_to_lid

  !> @ingroup group_dlb
  !> TBA
  subroutine gedatsu_dlb_get_n_move_connectivity(graph, is_send_nodal_vertex, &
    & n_send_conn, is_send_conn)
    implicit none
    !> [in] graph 構造体
    type(gedatsu_graph), intent(in) :: graph
    !> [in] オーバーラップ計算点を含む通信する節点のフラグ
    integer(kint) :: is_send_nodal_vertex(:)
    !> [in] 通信する要素数
    integer(kint) :: n_send_conn
    !> [in] 通信する要素のフラグ
    integer(kint) :: is_send_conn(:)
    integer(kint) :: i, j, jS, jE, jn
    logical :: is_move_tmp

    is_send_conn = 0

    do i = 1, graph%n_vertex
      jS = graph%index(i) + 1
      jE = graph%index(i + 1)
      is_move_tmp = .false.
      do j = jS, jE
        jn = graph%item(j)
        if(is_send_nodal_vertex(jn) == 1)then
          is_move_tmp = .true.
        endif
      enddo
      if(is_move_tmp) is_send_conn(i) = 1
    enddo

    n_send_conn = 0
    do i = 1, graph%n_vertex
      if(is_send_conn(i) == 1) n_send_conn = n_send_conn + 1
    enddo
  end subroutine gedatsu_dlb_get_n_move_connectivity

end module mod_gedatsu_dlb_comm_conn
