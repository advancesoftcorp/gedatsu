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
  end type gedatsu_dlb

  !> dlb データベース構造体
  type gedatsu_update_db
    !> 送信計算点数
    integer(kint) :: n_send_node = 0
    !> 送信エッジ数
    integer(kint) :: n_send_edge = 0
    !> 送信する計算点フラグ
    integer(kint), allocatable :: is_send_node(:)
    !> 送信するエッジフラグ
    integer(kint), allocatable :: is_send_edge(:)
  end type gedatsu_update_db

contains

  !> @ingroup graph_init
  !> dlb 構造体の初期化関数
  subroutine gedatsu_dlb_initialize(dlb)
    implicit none
    !> [out] dlb 構造体
    type(gedatsu_dlb), intent(out) :: dlb
!    dlb%n_vertex_old = 0
!    dlb%n_vertex_new = 0
!    call monolis_dealloc_I_1d(dlb%domain_id_old)
!    call monolis_dealloc_I_1d(dlb%domain_id_new)
!    call monolis_dealloc_I_1d(dlb%perm)
  end subroutine gedatsu_dlb_initialize

  !> @ingroup graph_init
  !> dlb 構造体の初期化関数
  subroutine gedatsu_dlb_finalize(dlb)
    implicit none
    !> [out] dlb 構造体
    type(gedatsu_dlb), intent(out) :: dlb
  end subroutine gedatsu_dlb_finalize
end module mod_gedatsu_dlb
