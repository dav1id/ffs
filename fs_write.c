#include "FFS.h"

#include <stdio.h>
#include <strings.h>
#include <stdint.h>

static int read_block(char name[5], int block_num) {
    CylinderGroup cylinder_group;
    Inode inode;

    for (int i = 0; i < NUM_CYLINDER_GROUPS; ++i) {
        int cylinder_offset = i*CYLINDER_GROUP_SIZE;

        fseek(disk_fp, cylinder_offset, SEEK_SET);
        fread(&cylinder_group, sizeof(cylinder_group), 1, disk_fp);

        for (int j = 0; j < INODES_PER_GROUP; ++j) {
            if (!file_used(&cylinder_group, j)) continue;
            inode = cylinder_group.inodes[j];

            if (strncasecmp(inode.name, name, 5) != 0) continue;
            if (inode.parent_start >> 7 != cwd) continue; // the parent isn't equal to the current working dir
            if ((uint8_t)inode.flag_size >> 7) continue; // this is a directory

            if (block_in_range(&inode, block_num) == 0) return -2;

            int starting_block = (uint16_t)(inode.parent_start << 9) >> 9;

            /*
                the starting block of a file is going to be block 0. The starting_block is going to be the bits
                from the group_statistics, and is
             */
            int starting_block_offset = cylinder_offset + (starting_block + block_num)*BLOCK_SIZE;
            fseek(disk_fp, starting_block_offset, SEEK_SET);
            fwrite(&disk_buffer, BLOCK_SIZE, 1, disk_fp);
            fflush(disk_fp); //I think the file has a buffer that it adds the messages to, while it waits for I/O burst

            return 0;
        }
    }

    return -1;
}

void fs_write(char name[5], int block_num) {
    const int res = read_block(name, block_num);

    if (res == -1) {
        fprintf(stderr, "Error: File %.5s does not exist\n", name);
    } else if (res == -2) {
        fprintf(stderr, "Error: %.5s does not have block %d\n", name, block_num);
    }
}