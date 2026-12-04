cmake_minimum_required(VERSION 3.10)
project(ffs C)
set(CMAKE_C_STANDARD 99)
add_executable(fs FFS.c fs_mount.c fs_create.c fs_delete.c fs_read.c fs_write.c fs_buff.c fs_ls.c fs_cd.c fs_defrag.c)