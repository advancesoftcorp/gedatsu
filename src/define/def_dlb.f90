!> dlb モジュール
module mod_gedatsu_dlb
  use mod_monolis_utils
  use mod_gedatsu_graph
  implicit none

  !> dlb 構造体
  type gedatsu_dlb
    !> DLB 用通信テーブル構造体
    type(monolis_COM) :: COM_internal
    !> DLB 用通信テーブル構造体
    type(monolis_COM) :: COM_overlap
    !> 更新前の情報（ただし、domain_id だけは更新後の情報）
    type(gedatsu_graph) :: old
    !> 更新後の情報（節点数も更新されている）
    type(gedatsu_graph) :: new
    !> 更新前後の計算点の対応関係
    integer(kint), allocatable :: perm(:)
    !> グローバル計算点 id（conn が使用）
    integer(kint), allocatable :: gid(:)
  end type gedatsu_dlb

  !> dlb データベース構造体
  type gedatsu_update_db
    !> 送信計算点数
    integer(kint) :: n_send_node = 0
    !> 送信する計算点フラグ
    integer(kint), allocatable :: is_send_node(:)
  end type gedatsu_update_db

contains

  !> @ingroup graph_init
  !> dlb 構造体の初期化関数
  subroutine gedatsu_dlb_initialize(dlb)
    implicit none
    !> [out] dlb 構造体
    type(gedatsu_dlb), intent(out) :: dlb

    !# COM 構造体の初期化
    call monolis_com_finalize(dlb%COM_internal)
    call monolis_com_finalize(dlb%COM_overlap)

    !# graph 構造体の初期化
    call gedatsu_graph_initialize(dlb%old)
    call gedatsu_graph_initialize(dlb%new)

    !# perm 配列の初期化
    call monolis_dealloc_I_1d(dlb%perm)
  end subroutine gedatsu_dlb_initialize

  !> @ingroup graph_init
  !> dlb 構造体の終了関数
  subroutine gedatsu_dlb_finalize(dlb)
    implicit none
    !> [inout] dlb 構造体
    type(gedatsu_dlb), intent(inout) :: dlb

    !# COM 構造体の終了処理
    call monolis_com_finalize(dlb%COM_internal)
    call monolis_com_finalize(dlb%COM_overlap)

    !# graph 構造体の終了処理
    call gedatsu_graph_finalize(dlb%old)
    call gedatsu_graph_finalize(dlb%new)

    !# perm 配列の解放
    call monolis_dealloc_I_1d(dlb%perm)
  end subroutine gedatsu_dlb_finalize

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
  !> 負荷分散：負荷分散後の計算点数を取得
  subroutine gedatsu_dlb_get_new_n_vertex(dlb, n_vertex)
    implicit none
    !> [inout] dlb 構造体
    type(gedatsu_dlb), intent(in) :: dlb
    !> [out] 計算点数
    integer(kint), intent(out) :: n_vertex
    n_vertex = dlb%new%n_vertex
  end subroutine gedatsu_dlb_get_new_n_vertex
end module mod_gedatsu_dlb
