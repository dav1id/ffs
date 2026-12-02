cmake_minimum_required(VERSION 3.10)
project(ffs C)
set(CMAKE_C_STANDARD 99)
add_executable(fs
        def_ffs.c
        FFS.c
        FFS.h
)