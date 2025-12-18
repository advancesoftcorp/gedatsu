program gedatsu_test
  use mod_monolis_utils
  use mod_gedatsu_def_dlb_test
  use mod_gedatsu_def_graph_test
  use mod_gedatsu_graph_handler_test
  use mod_gedatsu_graph_convert_test
  use mod_gedatsu_graph_merge_test
  use mod_gedatsu_graph_part_test
  use mod_gedatsu_graph_repart_test
  use mod_gedatsu_driver_test
  use mod_gedatsu_driver_test_c
  use mod_gedatsu_dlb_handler_test
  use mod_gedatsu_dlb_comm_nodal_test
  use mod_gedatsu_dlb_comm_conn_test
  implicit none

  call monolis_mpi_initialize()

!  call gedatsu_def_dlb_test()
!  call gedatsu_def_graph_test()
!
!  call gedatsu_graph_convert_test()
!  call gedatsu_graph_handler_test()
!  call gedatsu_graph_merge_test()
!  call gedatsu_graph_part_test()
!
!  call gedatsu_graph_repart_test()
!
!  call gedatsu_driver_test()
!  call gedatsu_driver_c_test()

  call gedatsu_dlb_handler_test_all()
  call gedatsu_dlb_comm_nodal_test_all()
  call gedatsu_dlb_comm_conn_test_all()

  call monolis_mpi_finalize()
end program gedatsu_test
