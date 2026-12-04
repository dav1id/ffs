CC = gcc
CFLAGS = -Wall -Werror

OBJS = FFS.o fs_mount.o fs_create.o fs_delete.o fs_read.o fs_write.o fs_buff.o fs_ls.o fs_cd.o fs_defrag.o

fs: $(OBJS)
	$(CC) $(CFLAGS) -o fs $(OBJS)

compile: $(OBJS)

FFS.o: FFS.c FFS.h
	$(CC) $(CFLAGS) -Wno-unused-function -Wno-unused-variable -c FFS.c

%.o: %.c FFS.h
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f *.o fs
