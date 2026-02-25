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
    integer(kint) :: i, j, in, jn, jS, jE, n_item, comm_size, my_rank
    integer(kint) :: n_stay, n_item_valid, idx
    logical :: is_stay
    integer(kint), allocatable :: domain_id_org(:)
    integer(kint), allocatable :: send_n_list(:)
    integer(kint), allocatable :: recv_n_list(:)
    integer(kint), allocatable :: vertex_id_tmp(:)
    integer(kint), allocatable :: valid_id(:)
    logical, allocatable :: is_stay_conn(:)
    logical, allocatable :: is_internal_conn(:)
    logical, allocatable :: is_used(:)

    !# MPI情報の取得
    my_rank = monolis_mpi_get_local_my_rank(COM%comm)
    comm_size = monolis_mpi_get_local_comm_size(COM%comm)

    !# update_dbの初期化
    allocate(update_db(comm_size))

    dlb_conn%old%n_vertex = graph%n_vertex
    call monolis_alloc_I_1d(dlb_conn%old%vertex_id, dlb_conn%old%n_vertex)
    dlb_conn%old%vertex_id = graph%vertex_id

    call monolis_alloc_L_1d(is_stay_conn, dlb_conn%old%n_vertex)
    call gedatsu_dlb_get_domain_id_org(dlb_node%old%n_vertex, COM, domain_id_org)

    !# 条件 (1) による要素の判定
    n_stay = 0
    do i = 1, graph%n_vertex
      jS = graph%index(i) + 1
      jE = graph%index(i + 1)
      is_stay = .false.
      aa:do j = jS, jE
        in = graph%item(j)
        jn = dlb_node%old%vertex_domain_id(in)
        if(jn == my_rank)then
          is_stay = .true.
          cycle aa
        endif
      enddo aa
      if(is_stay)then
        is_stay_conn(i) = .true.
        n_stay = n_stay + 1
      endif
    enddo

write(100+my_rank, *)"n_stay", n_stay
write(100+my_rank, *)"is_stay_conn"
write(100+my_rank, *)is_stay_conn

    !# 条件 (2) による要素の判定
    call monolis_alloc_L_1d(is_internal_conn, dlb_conn%old%n_vertex)

    call monolis_get_bool_list_of_internal_connetivity( &
      COM, &
      dlb_node%old%n_vertex, &
      graph%n_vertex, &
      graph%index, &
      graph%item, &
      is_internal_conn)

write(100+my_rank, *)"is_internal_conn"
write(100+my_rank, *)is_internal_conn

    do i = 1, comm_size
      if(my_rank == i - 1) cycle

      !# 各領域番号に送る要素数を格納
      call monolis_alloc_I_1d(update_db(i)%is_send_node, graph%n_vertex)
      call gedatsu_dlb_get_move_connectivity(graph, &
        update_db(i)%n_send_node, update_db(i)%is_send_node, &
        is_internal_conn, dlb_node%old%vertex_domain_id, i - 1)
write(100+my_rank, *)"update_db(i)%is_send_node", update_db(i)%is_send_node
    enddo

call flush()

    !# 送信計算要素の全体の送信個数取得
    call monolis_alloc_I_1d(send_n_list, comm_size)
    call monolis_alloc_I_1d(recv_n_list, comm_size)

    do i = 1, comm_size
      send_n_list(i) = update_db(i)%n_send_node
    enddo

    recv_n_list = send_n_list
    call monolis_alltoall_I1(comm_size, recv_n_list, COM%comm)

    !# COM_internal構造体の初期化
    call monolis_com_finalize(dlb_conn%COM_internal)

    !# send table の作成
    n_item = 0
    do i = 1, comm_size
      if(send_n_list(i) /= 0)then
        dlb_conn%COM_internal%send_n_neib = dlb_conn%COM_internal%send_n_neib + 1
        n_item = n_item + send_n_list(i)
      endif
    enddo

    call gedatsu_dlb_alloc_comm_table(dlb_conn%COM_internal%send_n_neib, n_item, &
      dlb_conn%COM_internal%send_neib_pe, dlb_conn%COM_internal%send_index, dlb_conn%COM_internal%send_item)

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

    !# recv table の作成
    n_item = 0
    do i = 1, comm_size
      if(recv_n_list(i) /= 0)then
        dlb_conn%COM_internal%recv_n_neib = dlb_conn%COM_internal%recv_n_neib + 1
        n_item = n_item + recv_n_list(i)
      endif
    enddo

    call gedatsu_dlb_alloc_comm_table(dlb_conn%COM_internal%recv_n_neib, n_item, &
      dlb_conn%COM_internal%recv_neib_pe, dlb_conn%COM_internal%recv_index, dlb_conn%COM_internal%recv_item)

    in = 0
    do i = 1, comm_size
      if(recv_n_list(i) /= 0)then
        in = in + 1
        dlb_conn%COM_internal%recv_neib_pe(in) = i - 1
        dlb_conn%COM_internal%recv_index(in + 1) = dlb_conn%COM_internal%recv_index(in) + recv_n_list(i)
      endif
    enddo

    !# データ送信側で自領域からなくなった成分を詰めるための並べ替え配列
    call gedatsu_dlb_create_perm_array_conn(dlb_conn, graph, is_stay_conn)

    call monolis_get_sequence_array_I(dlb_conn%COM_internal%recv_item, n_item, n_stay + 1, 1)

    dlb_conn%new%n_internal_vertex = n_stay + n_item
    dlb_conn%new%n_vertex = n_stay + n_item

write(100+my_rank, *)"dlb_conn%new%n_vertex", n_stay, n_item
write(100+my_rank, *)dlb_conn%new%n_vertex
call flush()

    !# conn グローバル id アップデート
    call monolis_alloc_I_1d(vertex_id_tmp, dlb_conn%new%n_vertex)

    in = 0
    do i = 1, graph%n_vertex
      if(is_stay_conn(i))then
        in = in + 1
        vertex_id_tmp(in) = dlb_conn%old%vertex_id(i)
      endif
    enddo

    call monolis_SendRecv_I(dlb_conn%COM_internal%send_n_neib, dlb_conn%COM_internal%send_neib_pe, &
       & dlb_conn%COM_internal%recv_n_neib, dlb_conn%COM_internal%recv_neib_pe, &
       & dlb_conn%COM_internal%send_index, dlb_conn%COM_internal%send_item, &
       & dlb_conn%COM_internal%recv_index, dlb_conn%COM_internal%recv_item, &
       & dlb_conn%old%vertex_id, vertex_id_tmp, 1, dlb_conn%COM_internal%comm)

write(100+my_rank, *)"dlb_conn%COM_internal%recv_item"
write(100+my_rank, *)dlb_conn%COM_internal%recv_item

write(100+my_rank, *)"vertex_id_tmp"
write(100+my_rank, *)vertex_id_tmp
call flush()

    !# 重複削除・通信テーブル更新
    call monolis_alloc_L_1d(is_used, dlb_conn%new%n_vertex)

    call monolis_alloc_I_1d(valid_id, dlb_conn%new%n_vertex)
    valid_id = vertex_id_tmp
    call monolis_qsort_I_1d(valid_id, 1, dlb_conn%new%n_vertex)
    n_item_valid = n_item
    call monolis_get_uniq_array_I(valid_id, dlb_conn%new%n_vertex, n_item_valid)

    do i = 1, graph%n_vertex
      if(is_stay_conn(i))then
        in = dlb_conn%old%vertex_id(i)
        call monolis_bsearch_I(valid_id, 1, n_item_valid, in, idx)
        if(is_used(idx)) stop "ERROR in gedatsu_dlb_get_conn_graph_comm_table"
        is_used(idx) = .true.
      endif
    enddo

    do i = 1, dlb_conn%COM_internal%recv_index(dlb_conn%COM_internal%recv_n_neib + 1)
      j = dlb_conn%COM_internal%recv_item(i)
      jn = vertex_id_tmp(j)
      call monolis_bsearch_I(valid_id, 1, n_item_valid, jn, idx)

      if(is_used(idx))then
        dlb_conn%COM_internal%recv_item(i) = -1
      else
        is_used(idx) = .true.
      endif
    enddo

    in = n_stay
    do i = 1, dlb_conn%COM_internal%recv_index(dlb_conn%COM_internal%recv_n_neib + 1)
      if(dlb_conn%COM_internal%recv_item(i) == -1) cycle
      in = in + 1
      dlb_conn%COM_internal%recv_item(i) = in
    enddo

    !# 重複を除去した要素の構成
    dlb_conn%new%n_internal_vertex = n_item_valid
    dlb_conn%new%n_vertex = n_item_valid

write(100+my_rank, *)"n_item_valid", n_item_valid

    call monolis_alloc_I_1d(dlb_conn%new%vertex_id, dlb_conn%new%n_vertex)

    in = 0
    do i = 1, graph%n_vertex
      if(is_stay_conn(i))then
        in = in + 1
        dlb_conn%new%vertex_id(in) = dlb_conn%old%vertex_id(i)
      endif
    enddo

    call monolis_SendRecv_I(dlb_conn%COM_internal%send_n_neib, dlb_conn%COM_internal%send_neib_pe, &
       & dlb_conn%COM_internal%recv_n_neib, dlb_conn%COM_internal%recv_neib_pe, &
       & dlb_conn%COM_internal%send_index, dlb_conn%COM_internal%send_item, &
       & dlb_conn%COM_internal%recv_index, dlb_conn%COM_internal%recv_item, &
       & dlb_conn%old%vertex_id, dlb_conn%new%vertex_id, 1, dlb_conn%COM_internal%comm)

write(100+my_rank, *)"dlb_conn%COM_internal%recv_item"
write(100+my_rank, *)dlb_conn%COM_internal%recv_item

write(100+my_rank, *)"dlb_conn%new%vertex_id"
write(100+my_rank, *)dlb_conn%new%vertex_id
call flush()
  end subroutine gedatsu_dlb_get_conn_graph_comm_table

  !> @ingroup group_dlb
  !> データ送信で自領域からなくなった成分を詰めるための並べ替え配列の作成
  subroutine gedatsu_dlb_create_perm_array_conn(dlb_conn, graph, is_stay_conn)
    implicit none
    !> [inout] dlb 構造体
    type(gedatsu_dlb), intent(inout) :: dlb_conn
    !> [in] graph 構造体
    type(gedatsu_graph), intent(in) :: graph
    !>
    logical :: is_stay_conn(:)
    integer(kint) :: i, in

    call monolis_alloc_I_1d(dlb_conn%perm, graph%n_vertex)
    dlb_conn%perm = -1

    in = 0

    do i = 1, graph%n_vertex
      if(is_stay_conn(i))then
        in = in + 1
        dlb_conn%perm(i) = in
      endif
    enddo
  end subroutine gedatsu_dlb_create_perm_array_conn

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

    sorted_gid = dlb_node%new%vertex_id
    call monolis_get_sequence_array_I(perm, dlb_node%new%n_vertex, 1, 1)
    call monolis_qsort_I_2d(sorted_gid, perm, 1, dlb_node%new%n_vertex)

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
  subroutine gedatsu_dlb_get_move_connectivity(graph, &
    & n_send_conn, is_send_conn, is_internal, domain_id_new, did)
    implicit none
    !> [in] graph 構造体
    type(gedatsu_graph), intent(in) :: graph
    !> [in] 通信する要素数
    integer(kint) :: n_send_conn
    !> [in] 通信する要素のフラグ
    integer(kint) :: is_send_conn(:)
    !>
    logical :: is_internal(:)
    !>
    integer(kint) :: domain_id_new(:)
    !> [in] 通信する要素のフラグ
    integer(kint) :: did
    integer(kint) :: i, j, jS, jE, jn
    logical :: is_move

    is_send_conn = 0

    do i = 1, graph%n_vertex
      if(.not. is_internal(i)) cycle
      jS = graph%index(i) + 1
      jE = graph%index(i + 1)
      is_move = .false.
      aa:do j = jS, jE
        jn = graph%item(j)
        if(domain_id_new(jn) == did)then
          is_move = .true.
          exit aa
        endif
      enddo aa
      if(is_move) is_send_conn(i) = 1
    enddo

    n_send_conn = 0
    do i = 1, graph%n_vertex
      if(is_send_conn(i) == 1) n_send_conn = n_send_conn + 1
    enddo
  end subroutine gedatsu_dlb_get_move_connectivity

end module mod_gedatsu_dlb_comm_conn
