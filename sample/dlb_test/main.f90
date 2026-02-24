program dlb_test
  use mod_gedatsu
  use mod_monolis_utils
  implicit none

  type solid_mesh_def
    integer(kint) :: n_node
    integer(kint) :: n_elem
    integer(kint) :: n_local_node
    real(kdouble), allocatable :: node(:,:)
    integer(kint), allocatable :: elem(:,:)
    integer(kint), allocatable :: node_gid(:)
    integer(kint), allocatable :: elem_gid(:)
  end type solid_mesh_def

  type(solid_mesh_def) :: mesh
  type(gedatsu_dlb) :: dlb_node
  type(gedatsu_dlb) :: dlb_conn
  type(gedatsu_graph) :: node_org
  !type(gedatsu_graph) :: node_new
  type(gedatsu_graph) :: conn_org
  type(gedatsu_graph) :: conn_new
  type(monolis_COM) :: COM
  character(monolis_charlen) :: fname
  integer(kint) :: no_use
  integer(kint), allocatable :: node_wgt(:,:), edge_wgt(:,:)
  integer(kint), allocatable :: var_org(:), var_new(:)

  call monolis_mpi_initialize()
  call gedatsu_dlb_initialize(dlb_node)
  call gedatsu_dlb_initialize(dlb_conn)

  !> IO section

  fname = monolis_get_local_input_file_name(MONOLIS_DEFAULT_TOP_DIR, MONOLIS_DEFAULT_PART_DIR, "node.dat", COM%comm)
  call monolis_input_node(fname, mesh%n_node, mesh%node)

  fname = monolis_get_local_input_file_name(MONOLIS_DEFAULT_TOP_DIR, MONOLIS_DEFAULT_PART_DIR, "elem.dat", COM%comm)
  call monolis_input_elem(fname, mesh%n_elem, mesh%n_local_node, mesh%elem)

  if(monolis_mpi_get_local_comm_size(COM%comm) == 1)then
    stop "monolis_input_global_id"
  else
    fname = monolis_get_local_input_file_name(MONOLIS_DEFAULT_TOP_DIR, MONOLIS_DEFAULT_PART_DIR, "node.dat.id", COM%comm)
    call monolis_input_global_id(fname, no_use, mesh%node_gid)

    fname = monolis_get_local_input_file_name(MONOLIS_DEFAULT_TOP_DIR, MONOLIS_DEFAULT_PART_DIR, "elem.dat.id", COM%comm)
    call monolis_input_global_id(fname, no_use, mesh%elem_gid)
  endif

  !# グラフ再分割による計算点の所属領域の取得
  call gedatsu_convert_simple_mesh_to_nodal_graph( &
    mesh%n_node, &
    mesh%n_elem, &
    mesh%n_local_node, &
    mesh%elem, &
    node_org%n_vertex, &
    node_org%index, &
    node_org%item)

  call monolis_alloc_I_1d(node_org%vertex_id, node_org%n_vertex)
  node_org%vertex_id = mesh%node_gid

  conn_org%n_vertex = mesh%n_elem
  call gedatsu_convert_simple_mesh_to_connectivity_graph( &
    mesh%n_elem, &
    mesh%n_local_node, &
    mesh%elem, &
    conn_org%index, &
    conn_org%item)

  call monolis_alloc_I_1d(conn_org%vertex_id, conn_org%n_vertex)
  conn_org%vertex_id = mesh%elem_gid

  call gedatsu_dlb_analysis_with_weight( &
    dlb_node, &
    node_org, &
    node_wgt, &
    edge_wgt, &
    COM)

  !# 負荷分散（データ再配置）のための通信テーブル作成
  call gedatsu_dlb_construct_nodal_graph_manager( &
    dlb_node, &
    node_org, &
    COM)

  call gedatsu_dlb_construct_connectivity_graph_manager( &
    dlb_node, &
    dlb_conn, &
    conn_org, &
    COM)

  !# データ再配置（要素コネクティビティ）
  call gedatsu_dlb_update_connectivity_graph( &
    dlb_node, &
    dlb_conn, &
    conn_org, &
    conn_new, &
    COM)

  call monolis_dealloc_I_2d(mesh%elem)

  call gedatsu_convert_connectivity_graph_to_simple_mesh( &
    conn_new%n_vertex, &
    conn_new%index, &
    conn_new%item, &
    mesh%n_node, &
    mesh%n_elem, &
    mesh%n_local_node, &
    mesh%elem)

  !# データ再配置（節点データ）
  !call mnsolid_var_dlb_update_node( &
  !  dlb_node, &
  !  mesh, &
  !  var)

  !# データ再配置（要素データ）
  !call mnsolid_var_dlb_update_elem( &
  !  dlb_conn, &
  !  mesh, &
  !  var, &

  call monolis_mpi_finalize()
end program dlb_test
