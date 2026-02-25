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
    integer(kint) :: i, j, k, in, comm_size, my_rank, n_item, n_send
    integer(kint) :: n_internal_1, n_internal_2
    integer(kint) :: n_external_3, n_external_4, n_external
    integer(kint), allocatable :: domain_id_org(:)
    integer(kint), allocatable :: send_n_list(:)
    integer(kint), allocatable :: recv_n_list(:)
    integer(kint), allocatable :: valid_id(:)
    integer(kint), allocatable :: send_gid(:), recv_overlap_gid(:)
    integer(kint), allocatable :: send_displs(:), recv_displs(:)
    integer(kint), allocatable :: all_overlap_gid(:), gid3(:), gid4(:)
    logical, allocatable :: is_stay(:), is_first(:), is_use_ovl_id(:)

    !# MPI情報の取得
    my_rank = monolis_mpi_get_local_my_rank(COM%comm)
    comm_size = monolis_mpi_get_local_comm_size(COM%comm)

    !# update_dbの初期化
    allocate(update_db(comm_size))

    call gedatsu_dlb_get_domain_id_org(graph%n_vertex, COM, domain_id_org)

    !# 内部節点セクション
    !# 条件 (1) による内部節点の判定
    n_internal_1 = 0
    do i = 1, graph%n_vertex
      if(dlb%old%vertex_domain_id(i) == my_rank)then
        n_internal_1 = n_internal_1 + 1
      endif
    enddo

    !# 条件 (2) による送受信内部節点の判定
    !## 各領域への送信計算点の情報を取得
    do i = 1, comm_size
      if(i - 1 == my_rank) cycle
      call monolis_alloc_I_1d(update_db(i)%is_send_node, graph%n_vertex)
      call gedatsu_dlb_get_move_internal_vertex(graph, &
        update_db(i)%n_send_node, update_db(i)%is_send_node, &
        domain_id_org, my_rank, i - 1)
    enddo

    !## 内部節点のみの送信数を数える
    call monolis_alloc_I_1d(send_n_list, comm_size)
    call monolis_alloc_I_1d(recv_n_list, comm_size)

    do i = 1, comm_size
      send_n_list(i) = update_db(i)%n_send_node
    enddo

    recv_n_list = send_n_list
    call monolis_alltoall_I1(comm_size, recv_n_list, COM%comm)

    !## COM_internal構造体の初期化
    call monolis_com_finalize(dlb%COM_internal)

    !## send table の作成(内部節点のみ)
    n_item = 0
    do i = 1, comm_size
      if(send_n_list(i) /= 0)then
        dlb%COM_internal%send_n_neib = dlb%COM_internal%send_n_neib + 1
        n_item = n_item + send_n_list(i)
      endif
    enddo

    call gedatsu_dlb_alloc_comm_table(dlb%COM_internal%send_n_neib, n_item, &
      dlb%COM_internal%send_neib_pe, dlb%COM_internal%send_index, dlb%COM_internal%send_item)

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

    !## recv table の作成(内部節点のみ)
    n_internal_2 = 0
    do i = 1, comm_size
      if(recv_n_list(i) /= 0)then
        dlb%COM_internal%recv_n_neib = dlb%COM_internal%recv_n_neib + 1
        n_internal_2 = n_internal_2 + recv_n_list(i)
      endif
    enddo

    call gedatsu_dlb_alloc_comm_table(dlb%COM_internal%recv_n_neib, n_internal_2, &
      dlb%COM_internal%recv_neib_pe, dlb%COM_internal%recv_index, dlb%COM_internal%recv_item)

    in = 0
    do i = 1, comm_size
      if(recv_n_list(i) /= 0)then
        in = in + 1
        dlb%COM_internal%recv_neib_pe(in) = i - 1
        dlb%COM_internal%recv_index(in + 1) = dlb%COM_internal%recv_index(in) + recv_n_list(i)
      endif
    enddo

    call monolis_get_sequence_array_I(dlb%COM_internal%recv_item, n_internal_2, n_internal_1 + 1, 1)

    dlb%new%n_internal_vertex = n_internal_1 + n_internal_2

    !# 条件 (3) によるオーバーラップ節点の判定
    call gedatsu_dlb_get_stay_overlap_vertex(graph, n_external_3, is_stay, my_rank)

    !# 条件 (4) によるオーバーラップ節点の判定
    !# グローバル ID を通信して標準通信テーブルを構築
    do i = 1, comm_size
      if(i - 1 == my_rank) cycle
      update_db(i)%n_send_node = 0
      update_db(i)%is_send_node = 0
    enddo

    do i = 1, comm_size
      if(i - 1 == my_rank) cycle
      call gedatsu_dlb_get_move_overlap_vertex(graph, &
        update_db(i)%n_send_node, update_db(i)%is_send_node, &
        domain_id_org, my_rank, i - 1)
    enddo

    do i = 1, comm_size
      send_n_list(i) = update_db(i)%n_send_node
    enddo

    recv_n_list = send_n_list
    call monolis_alltoall_I1(comm_size, recv_n_list, COM%comm)

    call monolis_com_finalize(dlb%COM_overlap)

    !# 自領域の送信オーバーラップ節点数の合計
    n_send = sum(send_n_list)

    !# 送信するオーバーラップ節点のグローバルIDを収集
    if(n_send > 0)then
      call monolis_alloc_I_1d(send_gid, n_send)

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

    n_external_4 = sum(recv_n_list)

    call monolis_alloc_I_1d(recv_overlap_gid, n_external_4)
    call monolis_alloc_I_1d(send_displs, comm_size)
    call monolis_alloc_I_1d(recv_displs, comm_size)

    send_displs(1) = 0
    do i = 2, comm_size
      send_displs(i) = send_displs(i-1) + send_n_list(i-1)
    enddo

    recv_displs(1) = 0
    do i = 2, comm_size
      recv_displs(i) = recv_displs(i-1) + recv_n_list(i-1)
    enddo

    call monolis_alltoall_V_I(send_gid, send_n_list, send_displs, &
      recv_overlap_gid, recv_n_list, recv_displs, COM%comm)

    !# オーバーラップ部分の重複削除
    !# (3) には重複はないが、(3)-(4) 間および (4) の内部で重複が起こり得る
    call monolis_alloc_I_1d(all_overlap_gid, n_external_3 + n_external_4)
    call monolis_alloc_I_1d(gid3, n_external_3)
    call monolis_alloc_I_1d(gid4, n_external_4)

    in = 0
    do i = 1, dlb%old%n_vertex
      if(is_stay(i))then
        in = in + 1
        all_overlap_gid(in) = graph%vertex_id(i)
        gid3(in) = graph%vertex_id(i)
      endif
    enddo

    do i = 1, n_external_4
      in = in + 1
      all_overlap_gid(in) = recv_overlap_gid(i)
    enddo

    gid4 = recv_overlap_gid

    !# ソートして重複を除去・通信テーブル修正
    call monolis_qsort_I_1d(all_overlap_gid, 1, n_external_3 + n_external_4)

    call monolis_qsort_I_1d(gid3, 1, n_external_3)
    call monolis_qsort_I_1d(gid4, 1, n_external_4)
    call monolis_get_uniq_array_I(gid4, n_external_4, n_item)

    call monolis_alloc_L_1d(is_first, n_external_4)
    call monolis_alloc_L_1d(is_use_ovl_id, n_external_4)
    is_first = .true.

    n_external = n_external_3
    do i = 1, n_external_4
      in = recv_overlap_gid(i)

      call monolis_bsearch_I(gid3, 1, n_external_3, in, j)
      call monolis_bsearch_I(gid4, 1, n_item, in, k)

      if(j == -1 .and. is_first(k))then
        is_first(k) = .false.
        is_use_ovl_id(i) = .true.
        n_external = n_external + 1
        cycle
      endif
    enddo

    !# グラフをマージ
    dlb%new%n_vertex = dlb%new%n_internal_vertex + n_external

    call monolis_alloc_I_1d(dlb%old%vertex_id, dlb%old%n_vertex)
    call monolis_alloc_I_1d(dlb%new%vertex_id, dlb%new%n_vertex)
    dlb%old%vertex_id = graph%vertex_id

    call monolis_alloc_I_1d(dlb%perm, dlb%old%n_vertex)
    dlb%perm = -1

    !# 条件 (1)
    in = 0
    do i = 1, dlb%old%n_vertex
      if(dlb%old%vertex_domain_id(i) == my_rank)then
        in = in + 1
        dlb%new%vertex_id(in) = dlb%old%vertex_id(i)
        dlb%perm(i) = in
      endif
    enddo

    !# 条件 (2)
    call monolis_SendRecv_I(dlb%COM_internal%send_n_neib, dlb%COM_internal%send_neib_pe, &
       & dlb%COM_internal%recv_n_neib, dlb%COM_internal%recv_neib_pe, &
       & dlb%COM_internal%send_index, dlb%COM_internal%send_item, &
       & dlb%COM_internal%recv_index, dlb%COM_internal%recv_item, &
       & dlb%old%vertex_id, dlb%new%vertex_id, 1, dlb%COM_internal%comm)

    !# 条件 (3)
    in = dlb%new%n_internal_vertex
    do i = 1, dlb%old%n_vertex
      if(is_stay(i))then
        in = in + 1
        dlb%new%vertex_id(in) = dlb%old%vertex_id(i)
      endif
    enddo

    !# 条件 (4)
    do i = 1, n_external_4
      if(is_use_ovl_id(i))then
        in = in + 1
        dlb%new%vertex_id(in) = recv_overlap_gid(i)
      endif
    enddo

    !# halo 通信の構築
    call monolis_com_get_comm_table_parallel( &
      dlb%new%n_internal_vertex, &
      dlb%new%n_vertex, &
      dlb%new%vertex_id, &
      dlb%COM_overlap)

    !# 重複チェック（修正後は重複がない）
    call monolis_alloc_I_1d(valid_id, dlb%new%n_vertex)
    valid_id = dlb%new%vertex_id
    call monolis_qsort_I_1d(valid_id, 1, dlb%new%n_vertex)
    call monolis_get_uniq_array_I(valid_id, dlb%new%n_vertex, n_item)
    if(n_item /= dlb%new%n_vertex)then
      write(*,*) "ERROR: gedatsu_dlb_get_nodal_graph_comm_table on", monolis_mpi_get_global_my_rank()
      write(*,*) "Global ID duplication"
      stop
    endif
  end subroutine gedatsu_dlb_get_nodal_graph_comm_table

  !> @ingroup group_dlb
  !> 元の領域番号の取得
  subroutine gedatsu_dlb_get_domain_id_org(n, COM, domain_id_org)
    implicit none
    !> [in] 配列長さ
    integer(kint) :: n
    !> [in] COM 構造
    type(monolis_COM), intent(in) :: COM
    !> [out] 元の領域番号
    integer(kint), allocatable, intent(out) :: domain_id_org(:)
    integer(kint) :: my_rank
    real(kdouble) :: tcomm

    call monolis_alloc_I_1d(domain_id_org, n)

    my_rank = monolis_mpi_get_local_my_rank(COM%comm)

    domain_id_org = my_rank

    call monolis_mpi_update_I(COM, 1, domain_id_org, tcomm)
  end subroutine gedatsu_dlb_get_domain_id_org

  !> @ingroup group_dlb
  !> 内部計算点のうち、送信する計算点数の取得
  subroutine gedatsu_dlb_get_move_internal_vertex(graph, n_move_vertex, is_move, domain_id_org, my_rank, did)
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
    integer(kint) :: i, j, in, jS, jE
    logical, allocatable :: is_external_neib(:)

    !# 内部節点として送信する計算点を判定
    call monolis_alloc_L_1d(is_external_neib, graph%n_vertex)
    is_external_neib = .false.

    do i = 1, graph%n_vertex
      if(domain_id_org(i) == did)then
        jS = graph%index(i) + 1
        jE = graph%index(i + 1)
        do j = jS, jE
          in = graph%item(j)
          is_external_neib(in) = .true.
        enddo
      endif
    enddo

    do i = 1, graph%n_internal_vertex
      if(graph%vertex_domain_id(i) == did .and. .not. is_external_neib(i))then
        is_move(i) = 1
      endif
    enddo

    n_move_vertex = 0
    do i = 1, graph%n_internal_vertex
      if(is_move(i) == 1) n_move_vertex = n_move_vertex + 1
    enddo
  end subroutine gedatsu_dlb_get_move_internal_vertex

  !> @ingroup group_dlb
  !> 外部計算点のうち、送信する計算点数の取得
  subroutine gedatsu_dlb_get_move_overlap_vertex(graph, n_move_vertex, is_move, domain_id_org, my_rank, did)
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
    integer(kint) :: i, j, in, jS, jE

    is_move = 0

    do i = 1, graph%n_vertex
      if(domain_id_org(i) /= did .and. graph%vertex_domain_id(i) == did)then
        jS = graph%index(i) + 1
        jE = graph%index(i + 1)
        do j = jS, jE
          in = graph%item(j)
          is_move(in) = 1
        enddo
      endif
    enddo

    do i = 1, graph%n_vertex
      if(domain_id_org(i) == did .or. graph%vertex_domain_id(i) == did)then
          is_move(i) = 0
      endif
    enddo

    n_move_vertex = 0
    do i = 1, graph%n_internal_vertex
      if(is_move(i) == 1) n_move_vertex = n_move_vertex + 1
    enddo

    do i = graph%n_internal_vertex + 1, graph%n_vertex
      is_move(i) = 0
    enddo
  end subroutine gedatsu_dlb_get_move_overlap_vertex

  !> @ingroup group_dlb
  !> 外部計算点のうち、維持する計算点数の取得
  subroutine gedatsu_dlb_get_stay_overlap_vertex(graph, n_stay_vertex, is_stay, my_rank)
    implicit none
    !> [in] graph 構造体
    type(gedatsu_graph), intent(in) :: graph
    !> [out] 送信する計算点数
    integer(kint), intent(out) :: n_stay_vertex
    !> [out] 計算点のフラグ
    logical, allocatable :: is_stay(:)
    !> [in] 領域番号
    integer(kint), intent(in) :: my_rank
    integer(kint) :: i, j, jS, jE, jn

    call monolis_alloc_L_1d(is_stay, graph%n_vertex)
    is_stay = .false.

    do i = 1, graph%n_vertex
      if(graph%vertex_domain_id(i) /= my_rank) cycle

      jS = graph%index(i) + 1
      jE = graph%index(i + 1)
      do j = jS, jE
        jn = graph%item(j)
        if(graph%vertex_domain_id(jn) /= my_rank)then
          is_stay(jn) = .true.
        endif
      enddo
    enddo

    n_stay_vertex = 0
    do i = 1, graph%n_internal_vertex
      if(is_stay(i)) n_stay_vertex = n_stay_vertex + 1
    enddo

    do i = graph%n_internal_vertex + 1, graph%n_vertex
      is_stay(i) = .false.
    enddo
  end subroutine gedatsu_dlb_get_stay_overlap_vertex

  !> @ingroup group_dlb
  !> 通信テーブルのメモリ割り当て
  subroutine gedatsu_dlb_alloc_comm_table(n_neib, n_item, neib_pe, index, item)
    implicit none
    !> [in] 近傍プロセス数
    integer(kint), intent(in) :: n_neib
    !> [in] アイテム総数
    integer(kint), intent(in) :: n_item
    !> [out] 近傍プロセスID配列
    integer(kint), pointer :: neib_pe(:)
    !> [out] インデックス配列
    integer(kint), pointer :: index(:)
    !> [out] アイテム配列
    integer(kint), pointer :: item(:)

    if(n_neib == 0)then
      call monolis_palloc_I_1d(neib_pe, 1)
      call monolis_palloc_I_1d(index, 2)
      call monolis_palloc_I_1d(item, 1)
    else
      call monolis_palloc_I_1d(neib_pe, n_neib)
      call monolis_palloc_I_1d(index, n_neib + 1)
      call monolis_palloc_I_1d(item, n_item)
    endif
  end subroutine gedatsu_dlb_alloc_comm_table
end module mod_gedatsu_dlb_comm_nodal

