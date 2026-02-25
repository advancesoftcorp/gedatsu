#!/bin/bash

make clean

make

mpirun -np 1 ../../bin/gedatsu_simple_mesh_partitioner -n 4 --given_subdomain subdomain.dat

mpirun -np 4 ./a.out
