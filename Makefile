#> gedatsu Makefile

##> compiler setting
FC     = mpif90
FFLAGS = -fPIC -O2 -mtune=native -std=legacy -Wno-missing-include-dirs
CC     = mpicc
CFLAGS = -fPIC -O2
LINK   = $(FC)

##> directory setting
INC_DIR = ./include
MOD_DIR = -J $(INC_DIR)
INCLUDE_1 = -I $(INC_DIR)
INCLUDE_2 = -I ./submodule/monolis_utils/include
USE_LIB = -L./lib -lgedatsu -L./submodule/monolis_utils/lib -lmonolis_utils -lparmetis -lmetis
BIN_DIR = ./bin
SRC_DIR = ./src
TST_DIR = ./src_test
OBJ_DIR = ./obj
LIB_DIR = ./lib
WRAP_DIR= ./wrapper
TST_WRAP_DIR = ./wrapper_test
DRV_DIR = ./driver
LIBRARY = libgedatsu.a

##> option setting
ifdef FLAGS
	comma:= ,
	empty:=
	space:= $(empty) $(empty)
	DFLAGS = $(subst $(comma), $(space), $(FLAGS))

	ifeq ($(findstring DEBUG, $(DFLAGS)), DEBUG)
		FFLAGS  = -fPIC -O2 -std=legacy -fbounds-check -fbacktrace -Wuninitialized -ffpe-trap=invalid,zero,overflow -Wno-missing-include-dirs -Wall
		CFLAGS  = -fPIC -O2 -g -ggdb
	endif

	ifeq ($(findstring INTEL, $(DFLAGS)), INTEL)
		FC      = mpiifx
		FFLAGS  = -fPIC -O2 -align array64byte  -nofor-main
		CC      = mpiicx
		CFLAGS  = -fPIC -O2
		MOD_DIR = -module $(INC_DIR)
		LINK   = $(FC)
	endif

	ifeq ($(findstring A64FX, $(DFLAGS)), A64FX)
		FC      = mpifrtpx
		FFLAGS  = -Nalloc_assign -Kfast -SCALAPACK -SSL2
		CC      = mpifccpx -Nclang 
		CFLAGS  = -Kfast
		MOD_DIR = -M $(INC_DIR)
		LINK    = mpiFCCpx --linkfortran -SSL2
		INCLUDE_1 = -I $(INC_DIR)
	endif

	ifeq ($(findstring METIS_INT64, $(DFLAGS)), METIS_INT64)
		PPFLAGS = -DMETIS_INT64
	endif

	ifeq ($(findstring NO_PARMETIS, $(DFLAGS)), NO_PARMETIS)
		PPFLAGS = -DNO_PARMETIS
	endif

	ifeq ($(findstring SUBMODULE, $(DFLAGS)), SUBMODULE)
		INCLUDE_2 = -I ../monolis_utils/include -I ../../include
		USE_LIB = -L./lib -lgedatsu -L../monolis_utils/lib -lmonolis_utils -L../../lib -lparmetis -lmetis
	endif
endif

INCLUDE = $(INCLUDE_1) $(INCLUDE_2)

##> other commands
MAKE = make
CD   = cd
CP   = cp
RM   = rm -rf
AR   = - ar ruv
CPP  = -cpp $(PPFLAGS)

##> **********
##> target (1)
LIB_TARGET = $(LIB_DIR)/$(LIBRARY)

##> source file define
SRC_DEF = \
  def_graph.f90 \
  def_dlb.f90

SRC_WRAP = \
  wrapper_metis.f90 \
  wrapper_parmetis.f90

SRC_GRAPH = \
  graph_handler.f90 \
  graph_convert.f90 \
  graph_part.f90 \
  graph_repart.f90 \
  graph_merge.f90

SRC_DLB = \
  dlb_comm_nodal.f90 \
  dlb_comm_conn.f90 \
  dlb_handler.f90

##> C wrapper section
SRC_DEF_C = \
  gedatsu_def_graph_c.c \
  gedatsu_def_dlb_c.c

SRC_WRAP_C = \
  gedatsu_wrapper_metis_c.c \
  gedatsu_wrapper_parmetis_c.c

SRC_GRAPH_C = \
  gedatsu_graph_convert_c.c \
  gedatsu_graph_handler_c.c \
  gedatsu_graph_merge_c.c \
  gedatsu_graph_repart_c.c

SRC_DLB_C = \
  gedatsu_dlb_comm_nodal_c.c \
  gedatsu_dlb_comm_conn_c.c \
  gedatsu_dlb_handler_c.c

SRC_ALL_C = \
$(addprefix define/, $(SRC_DEF_C)) \
$(addprefix wrapper/, $(SRC_WRAP_C)) \
$(addprefix graph/, $(SRC_GRAPH_C)) \
$(addprefix dlb/, $(SRC_DLB_C))

##> all targes
SRC_ALL = \
$(addprefix define/, $(SRC_DEF)) \
$(addprefix wrapper/, $(SRC_WRAP)) \
$(addprefix graph/, $(SRC_GRAPH)) \
$(addprefix dlb/, $(SRC_DLB))

##> lib objs
LIB_SOURCES = \
$(addprefix $(SRC_DIR)/,  $(SRC_ALL)) \
$(addprefix $(WRAP_DIR)/, $(SRC_ALL_C)) \
./src/gedatsu.f90
LIB_OBJSt   = $(subst $(SRC_DIR), $(OBJ_DIR), $(LIB_SOURCES:.f90=.o))
LIB_OBJS    = $(subst $(WRAP_DIR), $(OBJ_DIR), $(LIB_OBJSt:.c=.o))
C_HEADER    = $(subst define/, $(INC_DIR)/, $(SRC_DEF_C:.c=.h)) $(subst graph/, $(INC_DIR)/, $(SRC_GRAPH_C:.c=.h))

##> **********
##> target (2) test for fotran
TEST_TARGET = $(TST_DIR)/gedatsu_test

##> lib objs
TST_SRC_ALL = $(SRC_ALL) driver/driver.f90 driver/driver_c.f90 gedatsu.f90
TST_SOURCES = $(addprefix $(TST_DIR)/, $(TST_SRC_ALL))
TST_OBJSt   = $(subst $(TST_DIR), $(OBJ_DIR), $(TST_SOURCES:.f90=_test.o))
TST_OBJS    = $(TST_OBJSt:.c=_test.o)

##> **********
##> target (3) test for fotran
TEST_C_TARGET = $(TST_WRAP_DIR)/gedatsu_c_test

##> lib objs
SRC_DEF_C_TEST = \
gedatsu_def_graph_c_test.c

SRC_GRAPH_C_TEST = \
gedatsu_graph_convert_c_test.c \
gedatsu_graph_handler_c_test.c \
gedatsu_graph_merge_c_test.c

SRC_ALL_C_TEST = \
$(addprefix define/, $(SRC_DEF_C_TEST)) \
$(addprefix graph/, $(SRC_GRAPH_C_TEST))

TST_SRC_C_ALL = $(SRC_ALL_C_TEST) gedatsu_c_test.c
TST_C_SOURCES = $(addprefix $(TST_WRAP_DIR)/, $(TST_SRC_C_ALL))
TST_C_OBJS    = $(subst $(TST_WRAP_DIR), $(OBJ_DIR), $(TST_C_SOURCES:.c=.o))

##> **********
##> target (4) driver - auto detect driver/*.f90
DRV_SOURCES = $(wildcard $(DRV_DIR)/*.f90)
DRV_BASENAMES = $(notdir $(basename $(DRV_SOURCES)))
DRV_TARGETS = $(addprefix $(BIN_DIR)/, $(DRV_BASENAMES))
DRV_OBJS = $(addprefix $(OBJ_DIR)/, $(addsuffix .o, $(DRV_BASENAMES)))

##> target
all: \
	cp_header \
	$(LIB_TARGET) \
	$(TEST_TARGET) \
	$(TEST_C_TARGET) \
	$(DRV_TARGETS)

lib: \
	cp_header \
	$(LIB_TARGET)

$(LIB_TARGET): $(LIB_OBJS)
	$(AR) $@ $(LIB_OBJS)

$(TEST_TARGET): $(TST_OBJS)
	$(LINK) $(FFLAGS) $(INCLUDE) -o $@ $(TST_OBJS) $(USE_LIB)

$(TEST_C_TARGET): $(TST_C_OBJS)
	$(LINK) $(FFLAGS) $(INCLUDE) -o $@ $(TST_C_OBJS) $(USE_LIB)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.f90
	$(FC) $(FFLAGS) $(CPP) $(INCLUDE) $(MOD_DIR) -o $@ -c $<

$(OBJ_DIR)/%.o: $(TST_DIR)/%.f90
	$(FC) $(FFLAGS) $(CPP) $(INCLUDE) $(MOD_DIR) -o $@ -c $<

$(OBJ_DIR)/%.o: $(DRV_DIR)/%.f90
	$(FC) $(FFLAGS) $(CPP) $(INCLUDE) $(MOD_DIR) -o $@ -c $<

$(OBJ_DIR)/%.o: $(WRAP_DIR)/%.f90
	$(FC) $(FFLAGS) $(CPP) $(INCLUDE) $(MOD_DIR) -o $@ -c $<

$(OBJ_DIR)/%.o: $(WRAP_DIR)/%.c
	$(CC) $(CFLAGS) $(INCLUDE) $(PPFLAGS) -o $@ -c $<

$(OBJ_DIR)/%.o: $(TST_WRAP_DIR)/%.c
	$(CC) $(CFLAGS) $(INCLUDE) $(PPFLAGS) -o $@ -c $<

##> driver auto build rule
$(BIN_DIR)/%: $(OBJ_DIR)/%.o $(LIB_TARGET)
	$(LINK) $(FFLAGS) -o $@ $< $(USE_LIB)

cp_header:
	@find $(WRAP_DIR) -name "*.h" -exec $(CP) {} $(INC_DIR)/ \;

clean:
	$(RM) \
	$(LIB_OBJS) \
	$(TST_OBJS) \
	$(TST_C_OBJS) \
	$(DRV_OBJS) \
	$(LIB_TARGET) \
	$(TEST_TARGET) \
	$(TEST_C_TARGET) \
	$(DRV_TARGETS) \
	$(C_HEADER) \
	./include/*.mod \
	./bin/*

.PHONY: clean
